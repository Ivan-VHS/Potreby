#!/usr/bin/env python3
"""Prepare Suno WAV exports for the Potreby native audio runtime.

Stage the 49 WAV exports in a directory using the Suno clip ID as the filename,
for example: <clip-id>.wav. This tool never downloads files and never overwrites
an existing generated asset without an explicit --overwrite switch.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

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


def rms_dbfs(raw: bytes, sample_width: int, channels: int) -> float:
    """Compute channel-agnostic RMS for uncompressed PCM without an FFmpeg dependency."""
    if not raw or sample_width not in (1, 2, 3, 4) or channels < 1:
        return -120.0
    if sample_width == 1:
        samples = [value - 128 for value in raw]
        scale = 128.0
    elif sample_width == 2:
        count = len(raw) // 2
        samples = struct.unpack("<" + "h" * count, raw[:count * 2])
        scale = 32768.0
    elif sample_width == 3:
        samples = []
        for offset in range(0, len(raw) - 2, 3):
            value = raw[offset] | (raw[offset + 1] << 8) | (raw[offset + 2] << 16)
            if value & 0x800000:
                value -= 1 << 24
            samples.append(value)
        scale = 8388608.0
    else:
        count = len(raw) // 4
        samples = struct.unpack("<" + "i" * count, raw[:count * 4])
        scale = 2147483648.0
    if not samples:
        return -120.0
    mean_square = sum(sample * sample for sample in samples) / len(samples)
    if mean_square <= 0:
        return -120.0
    return 20.0 * math.log10(math.sqrt(mean_square) / scale)


def speech_segments(path: Path, min_gap_ms: int = MIN_GAP_MS) -> list[tuple[float, float]]:
    """Detect separated audio regions directly from PCM WAV frames."""
    try:
        with wave.open(str(path), "rb") as wav:
            if wav.getcomptype() != "NONE":
                raise AudioPrepError(f"compressed WAV is not supported for silence detection: {path}")
            rate = wav.getframerate()
            sample_width = wav.getsampwidth()
            channels = wav.getnchannels()
            if rate <= 0 or sample_width not in (1, 2, 3, 4) or channels < 1:
                raise AudioPrepError(f"unsupported WAV PCM format for silence detection: {path}")
            frames_per_window = max(1, rate * FRAME_MS // 1000)
            total_frames = wav.getnframes()
            windows: list[bool] = []
            while True:
                data = wav.readframes(frames_per_window)
                if not data:
                    break
                windows.append(rms_dbfs(data, sample_width, channels) > SILENCE_DBFS)
    except wave.Error as exc:
        raise AudioPrepError(f"invalid or unsupported WAV source {path}: {exc}") from exc

    active = [i for i, is_voice in enumerate(windows) if is_voice]
        if not active:
            return []
        groups: list[tuple[int, int]] = []
        start = previous = active[0]
        max_gap_windows = max(1, min_gap_ms // FRAME_MS)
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


def split_timed(source: Path, target_dir: Path,
               timings: list[dict], expected_names: list[str],
               lufs: int = -18) -> list[Path]:
    """Split a scripted announcer pack using Suno word-alignment phrase bounds."""
    if len(timings) != len(expected_names):
        raise AudioPrepError(
            f"{source.name}: alignment contains {len(timings)} phrase bounds; "
            f"{len(expected_names)} are required"
        )
    outputs = []
    target_dir.mkdir(parents=True, exist_ok=True)
    for item, expected in zip(timings, expected_names):
        key = item.get("key")
        try:
            begin = float(item["start_s"])
            end = float(item["end_s"])
        except (KeyError, TypeError, ValueError) as exc:
            raise AudioPrepError(f"{source.name}: invalid aligned timing for {expected}") from exc
        if key != expected or not math.isfinite(begin) or not math.isfinite(end) or begin < 0 or end <= begin:
            raise AudioPrepError(f"{source.name}: invalid or out-of-order phrase timing for {expected}")
        # Keep a little leading/trailing room so plosives and final consonants survive trimming.
        padded_begin = max(0.0, begin - 0.06)
        padded_end = end + 0.18
        target = target_dir / f"{expected}.wav"
        render(source, target, padded_begin, padded_end, channels=1, lufs=lufs)
        outputs.append(target)
    return outputs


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
                lufs: int = -18, min_gap_ms: int = MIN_GAP_MS) -> list[Path]:
    segments = speech_segments(source, min_gap_ms=min_gap_ms)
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
    output_root = args.output_dir.resolve()

    if output_root.is_symlink():
        raise AudioPrepError(f"refusing to write through an audio output symlink: {output_root}")
    if output_root.exists() and not args.overwrite:
        raise AudioPrepError(
            f"audio output already exists; pass --overwrite to replace it: {output_root}"
        )
    output_root.parent.mkdir(parents=True, exist_ok=True)
    work_dir = Path(tempfile.mkdtemp(
        prefix=f".{output_root.name}.stage-", dir=str(output_root.parent)
    ))
    backup_dir: Path | None = None
    written: list[str] = []
    review: list[str] = []

    try:
        for item in manifest["music"]:
            source = require_source(source_dir, item["suno_id"])
            target = work_dir / item["runtime_file"]
            render(source, target, channels=2, lufs=-16)
            written.append(str(target.relative_to(work_dir)))

        for item in manifest["fighter_voices"]:
            source = require_source(source_dir, item["suno_id"])
            if item.get("manual_review_required"):
                review.append(item["fighter"])
                continue
            target = work_dir / item["runtime_file"]
            timing = item.get("timing")
            if timing:
                try:
                    begin = float(timing["start_s"])
                    end = float(timing["end_s"])
                except (KeyError, TypeError, ValueError) as exc:
                    raise AudioPrepError(
                        f"{item['fighter']}: invalid Suno-aligned bark timing"
                    ) from exc
                if not math.isfinite(begin) or not math.isfinite(end) or begin < 0 or end <= begin or end - begin > 3.2:
                    review.append(item["fighter"])
                    continue
                render(source, target, max(0.0, begin - 0.06), end + 0.18,
                       channels=1, lufs=-18)
            else:
                segments = speech_segments(source)
                usable = [(a, b) for a, b in segments if 0.20 <= b - a <= 3.2]
                if not usable:
                    review.append(item["fighter"])
                    continue
                begin, end = usable[0]
                render(source, target, begin, end, channels=1, lufs=-18)
            written.append(str(target.relative_to(work_dir)))

        announcer_root = work_dir / "announcer"
        for language, item in manifest["announcer"].items():
            source = require_source(source_dir, item["suno_id"])
            if item.get("timings"):
                split_timed(source, announcer_root / language,
                            item["timings"], item["callouts"], lufs=-18)
            else:
                split_named(source, announcer_root / language, item["callouts"], lufs=-18)
            written.extend(
                str((announcer_root / language / f"{name}.wav").relative_to(work_dir))
                for name in item["callouts"]
            )

        crowd = manifest["crowd"]
        crowd_source = require_source(source_dir, crowd["suno_id"])
        crowd_target = work_dir / crowd["runtime_file"]
        render(crowd_source, crowd_target, channels=1, lufs=-19)
        written.append(str(crowd_target.relative_to(work_dir)))

        for pack in manifest["sound_effects"].values():
            source = require_source(source_dir, pack["suno_id"])
            split_named(source, work_dir / "sfx", pack["segments"],
                        lufs=-18, min_gap_ms=100)
            written.extend(
                str((work_dir / "sfx" / f"{name}.wav").relative_to(work_dir))
                for name in pack["segments"]
            )

        if review:
            raise AudioPrepError(
                "fighter voices require manual phrase review; refusing to publish "
                "an incomplete runtime bank: " + ", ".join(sorted(review))
            )

        inventory = []
        for path in sorted(work_dir.rglob("*.wav")):
            digest = hashlib.sha256()
            with path.open("rb") as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                    digest.update(chunk)
            inventory.append({
                "path": str(path.relative_to(work_dir)),
                "size_bytes": path.stat().st_size,
                "sha256": digest.hexdigest(),
            })

        report = {
            "schema": "potreby.audio-preparation-report.v1",
            "source_count": len(list(source_dir.glob("*.wav"))),
            "written_count": len(inventory),
            "written_assets": written,
            "assets": inventory,
            "fighter_voice_review_required": review,
            "sample_rate_hz": SAMPLE_RATE,
            "encoding": "pcm_s16le",
            "asset_root": str(output_root),
        }
        (work_dir / "audio-preparation-report.v1.json").write_text(
            json.dumps(report, indent=2, ensure_ascii=False) + "\\n", "utf-8"
        )

        if output_root.exists():
            backup_dir = Path(tempfile.mkdtemp(
                prefix=f".{output_root.name}.backup-", dir=str(output_root.parent)
            ))
            backup_dir.rmdir()
            os.replace(output_root, backup_dir)
        try:
            os.replace(work_dir, output_root)
            work_dir = None
        except Exception:
            if backup_dir is not None and backup_dir.exists() and not output_root.exists():
                os.replace(backup_dir, output_root)
                backup_dir = None
            raise
        if backup_dir is not None and backup_dir.exists():
            shutil.rmtree(backup_dir)
            backup_dir = None
        return report
    finally:
        if work_dir is not None and work_dir.exists():
            shutil.rmtree(work_dir, ignore_errors=True)
        if backup_dir is not None and backup_dir.exists() and output_root.exists():
            shutil.rmtree(backup_dir, ignore_errors=True)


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
