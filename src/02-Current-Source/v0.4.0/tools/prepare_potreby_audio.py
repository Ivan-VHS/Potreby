#!/usr/bin/env python3
"""Prepare Suno WAV exports for the Potreby native audio runtime.

Stage the 49 WAV exports in a directory using the Suno clip ID as the filename,
for example: <clip-id>.wav. This tool never downloads files and never overwrites
an existing generated asset without an explicit --overwrite switch.
"""
from __future__ import annotations

import argparse
import json
import math
import shutil
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path
from typing import Iterable

SAMPLE_RATE = 48_000
FRAME_MS = 10
SILENCE_DBFS = -42.0
MIN_GAP_MS = 380
SEGMENT_PADDING_MS = 70


class AudioPrepError(RuntimeError):
    pass


def run(command: list[str]) -> subprocess.CompletedProcess[str]:
    try:
        return subprocess.run(command, check=True, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    except FileNotFoundError as exc:
        raise AudioPrepError(f"required executable not found: {command[0]}") from exc
    except subprocess.CalledProcessError as exc:
        raise AudioPrepError(
            f"command failed ({exc.returncode}): {' '.join(command)}\n{exc.stderr[-2500:]}"
        ) from exc


def require_source(source_dir: Path, clip_id: str) -> Path:
    path = source_dir / f"{clip_id}.wav"
    if not path.is_file() or path.is_symlink():
        raise AudioPrepError(
            f"missing safe WAV source for Suno clip {clip_id}: {path}"
        )
    return path


def rms_dbfs(raw: bytes) -> float:
    if not raw:
        return -120.0
    count = len(raw) // 2
    if count == 0:
        return -120.0
    samples = struct.unpack("<" + "h" * count, raw[:count * 2])
    mean_square = sum(sample * sample for sample in samples) / count
    if mean_square <= 0:
        return -120.0
    return 20.0 * math.log10(math.sqrt(mean_square) / 32768.0)


def speech_segments(path: Path) -> list[tuple[float, float]]:
    """Detect spoken/non-silent regions after a temporary mono conversion."""
    with tempfile.TemporaryDirectory(prefix="potreby-audio-") as temp:
        mono = Path(temp) / "mono.wav"
        run([
            "ffmpeg", "-y", "-v", "error", "-i", str(path),
            "-ac", "1", "-ar", str(SAMPLE_RATE), "-c:a", "pcm_s16le", str(mono)
        ])
        with wave.open(str(mono), "rb") as wav:
            if wav.getsampwidth() != 2 or wav.getnchannels() != 1:
                raise AudioPrepError(f"unable to prepare mono PCM for silence detection: {path}")
            rate = wav.getframerate()
            frames_per_window = max(1, rate * FRAME_MS // 1000)
            total_frames = wav.getnframes()
            windows: list[bool] = []
            while True:
                data = wav.readframes(frames_per_window)
                if not data:
                    break
                windows.append(rms_dbfs(data) > SILENCE_DBFS)

        active = [i for i, is_voice in enumerate(windows) if is_voice]
        if not active:
            return []
        groups: list[tuple[int, int]] = []
        start = previous = active[0]
        max_gap_windows = max(1, MIN_GAP_MS // FRAME_MS)
        for index in active[1:]:
            if index - previous > max_gap_windows:
                groups.append((start, previous + 1))
                start = index
            previous = index
        groups.append((start, previous + 1))

        padding = SEGMENT_PADDING_MS / 1000.0
        duration = total_frames / rate
        result = []
        for first, last in groups:
            begin = max(0.0, first * FRAME_MS / 1000.0 - padding)
            end = min(duration, last * FRAME_MS / 1000.0 + padding)
            if end - begin >= 0.12:
                result.append((begin, end))
        return result


def render(source: Path, target: Path, start: float | None = None,
           end: float | None = None, channels: int = 1, lufs: int = -18) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    command = ["ffmpeg", "-y", "-v", "error"]
    if start is not None:
        command += ["-ss", f"{start:.3f}"]
    command += ["-i", str(source)]
    if end is not None and start is not None:
        command += ["-t", f"{max(0.05, end - start):.3f}"]
    command += [
        "-af", f"loudnorm=I={lufs}:TP=-1.5:LRA=10",
        "-ar", str(SAMPLE_RATE), "-ac", str(channels),
        "-c:a", "pcm_s16le", str(target)
    ]
    run(command)
    with wave.open(str(target), "rb") as wav:
        if wav.getframerate() != SAMPLE_RATE or wav.getsampwidth() != 2:
            raise AudioPrepError(f"post-render format verification failed: {target}")
        if wav.getnchannels() != channels:
            raise AudioPrepError(f"post-render channel verification failed: {target}")


def split_named(source: Path, target_dir: Path, names: list[str],
                lufs: int = -18) -> list[Path]:
    segments = speech_segments(source)
    if len(segments) < len(names):
        raise AudioPrepError(
            f"{source.name}: found {len(segments)} separated audio regions; "
            f"{len(names)} are required ({', '.join(names)}). "
            "Keep the source in staging and review it; no incomplete bank was published."
        )
    outputs = []
    for name, (begin, end) in zip(names, segments):
        target = target_dir / f"{name}.wav"
        render(source, target, begin, end, channels=1, lufs=lufs)
        outputs.append(target)
    return outputs


def prepare(args: argparse.Namespace) -> dict:
    repo_root = args.repo_root.resolve()
    manifest_path = repo_root / "src/02-Current-Source/v0.4.0/data/audio-runtime.v1.json"
    if not manifest_path.is_file():
        raise AudioPrepError(f"runtime audio manifest not found: {manifest_path}")
    manifest = json.loads(manifest_path.read_text("utf-8"))
    source_dir = args.source_dir.resolve()
    output_dir = args.output_dir.resolve()
    written: list[str] = []
    review: list[str] = []

    for item in manifest["music"]:
        source = require_source(source_dir, item["suno_id"])
        target = output_dir / item["runtime_file"]
        if target.exists() and not args.overwrite:
            raise AudioPrepError(f"refusing to overwrite existing asset: {target}")
        render(source, target, channels=2, lufs=-16)
        written.append(str(target.relative_to(output_dir)))

    for item in manifest["fighter_voices"]:
        source = require_source(source_dir, item["suno_id"])
        segments = speech_segments(source)
        usable = [(a, b) for a, b in segments if 0.20 <= b - a <= 3.2]
        if not usable:
            review.append(item["fighter"])
            continue
        target = output_dir / item["runtime_file"]
        if target.exists() and not args.overwrite:
            raise AudioPrepError(f"refusing to overwrite existing asset: {target}")
        begin, end = usable[0]
        render(source, target, begin, end, channels=1, lufs=-18)
        written.append(str(target.relative_to(output_dir)))

    announcer_root = output_dir / "announcer"
    for language, item in manifest["announcer"].items():
        source = require_source(source_dir, item["suno_id"])
        split_named(source, announcer_root / language, item["callouts"], lufs=-18)
        written.extend(
            str((announcer_root / language / f"{name}.wav").relative_to(output_dir))
            for name in item["callouts"]
        )

    crowd = manifest["crowd"]
    crowd_source = require_source(source_dir, crowd["suno_id"])
    crowd_target = output_dir / crowd["runtime_file"]
    if crowd_target.exists() and not args.overwrite:
        raise AudioPrepError(f"refusing to overwrite existing asset: {crowd_target}")
    render(crowd_source, crowd_target, channels=1, lufs=-19)
    written.append(str(crowd_target.relative_to(output_dir)))

    for pack in manifest["sound_effects"].values():
        source = require_source(source_dir, pack["suno_id"])
        split_named(source, output_dir / "sfx", pack["segments"], lufs=-18)
        written.extend(str((output_dir / "sfx" / f"{name}.wav").relative_to(output_dir))
                       for name in pack["segments"])

    report = {
        "schema": "potreby.audio-preparation-report.v1",
        "source_count": len(list(source_dir.glob("*.wav"))),
        "written_count": len(written),
        "written_assets": written,
        "fighter_voice_review_required": review,
        "sample_rate_hz": SAMPLE_RATE,
        "encoding": "pcm_s16le",
        "asset_root": str(output_dir),
    }
    (output_dir / "audio-preparation-report.v1.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False) + "\n", "utf-8"
    )
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo-root", type=Path, default=Path(__file__).resolve().parents[4])
    parser.add_argument("--source-dir", type=Path, required=True,
                        help="directory with <Suno clip id>.wav files")
    parser.add_argument("--output-dir", type=Path, default=None,
                        help="defaults to active source assets/audio")
    parser.add_argument("--overwrite", action="store_true")
    args = parser.parse_args()
    if args.output_dir is None:
        args.output_dir = (args.repo_root / "src/02-Current-Source/v0.4.0/assets/audio")
    try:
        report = prepare(args)
    except (AudioPrepError, OSError, ValueError, KeyError) as exc:
        print(f"Potreby audio preparation failed: {exc}", file=sys.stderr)
        return 2
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
