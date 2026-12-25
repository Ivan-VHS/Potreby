#!/usr/bin/env python3
"""Import and verify the six selected Potreby runtime music assets.

This tool is local-only: it never downloads or transcodes audio, and it never
overwrites a destination whose bytes differ from the source manifest.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any

MANIFEST_RELATIVE = Path("Manifests/audio-source-library.v1.json")
PROJECT_RELATIVE = Path("02-Current-Source/v0.4.0/project.json")
TRACK_ROLE = "runtime-game-music-source"
EXPECTED_TRACK_COUNT = 6
MAX_TRACK_BYTES = 64 * 1024 * 1024
SHA256_RE = re.compile(r"^[0-9a-f]{64}$")


class ImportErrorDetail(RuntimeError):
    """A safe asset import contract failed."""


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise ImportErrorDetail(f"cannot read {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise ImportErrorDetail(f"expected a JSON object: {path}")
    return value


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def safe_runtime_path(value: Any) -> PurePosixPath:
    if not isinstance(value, str) or "\\" in value or "\x00" in value or ":" in value:
        raise ImportErrorDetail(f"unsafe runtime music path: {value!r}")
    relative = PurePosixPath(value)
    if (relative.is_absolute() or relative.parts[:2] != ("Audio", "MP3")
            or len(relative.parts) != 3 or ".." in relative.parts
            or "." in relative.parts or relative.suffix.lower() != ".mp3"):
        raise ImportErrorDetail(f"unsafe runtime music path: {value!r}")
    return relative


def runtime_records(manifest: dict[str, Any]) -> list[dict[str, Any]]:
    if manifest.get("schema") != "potreby.audio-source-library.v1":
        raise ImportErrorDetail("unexpected audio-source manifest schema")
    records = manifest.get("records")
    if not isinstance(records, list):
        raise ImportErrorDetail("audio-source manifest records must be an array")

    selected = [
        item for item in records
        if isinstance(item, dict) and item.get("role") == TRACK_ROLE
    ]
    if len(selected) != EXPECTED_TRACK_COUNT:
        raise ImportErrorDetail(
            f"expected {EXPECTED_TRACK_COUNT} runtime music records, found {len(selected)}"
        )

    seen: set[str] = set()
    for index, record in enumerate(selected):
        relative = safe_runtime_path(record.get("path"))
        relative_text = relative.as_posix()
        if relative_text in seen:
            raise ImportErrorDetail(f"duplicate runtime music path: {relative_text}")
        seen.add(relative_text)

        digest = record.get("sha256")
        size = record.get("size_bytes")
        if not isinstance(digest, str) or not SHA256_RE.fullmatch(digest):
            raise ImportErrorDetail(f"invalid SHA-256 for runtime music record {index}")
        if (not isinstance(size, int) or isinstance(size, bool)
                or size <= 0 or size > MAX_TRACK_BYTES):
            raise ImportErrorDetail(f"invalid or excessive size for runtime music record {index}")
    return selected


def ensure_safe_parent(repo_root: Path, parent: Path) -> None:
    try:
        relative = parent.relative_to(repo_root)
    except ValueError as exc:
        raise ImportErrorDetail(f"destination escapes repository root: {parent}") from exc
    current = repo_root
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            raise ImportErrorDetail(f"destination parent is a symlink; refusing to write: {current}")


def import_assets(repo_root: Path, source_dir: Path) -> tuple[int, int]:
    repo_root = repo_root.resolve()
    source_dir = source_dir.resolve()
    manifest_path = repo_root / MANIFEST_RELATIVE
    project_path = repo_root / PROJECT_RELATIVE
    for path in (manifest_path, project_path):
        if not path.is_file() or path.is_symlink():
            raise ImportErrorDetail(f"required Potreby metadata is missing or unsafe: {path}")

    manifest = read_json(manifest_path)
    project = read_json(project_path)
    if project.get("id") != "potreby":
        raise ImportErrorDetail("repository project id is not 'potreby'")
    if project.get("source_of_truth", {}).get("music_playback") != "source/music_player.cpp":
        raise ImportErrorDetail("checkout does not contain the integrated Potreby music runtime")
    if project.get("content_policy", {}).get("runtime_audio_claimed") is not True:
        raise ImportErrorDetail("project metadata does not enable runtime music playback")
    if project.get("runtime_music", {}).get("asset_root") != "Audio/MP3":
        raise ImportErrorDetail("project music asset root is not Audio/MP3")

    records = runtime_records(manifest)
    pending: list[tuple[Path, Path, str, int]] = []
    unchanged = 0
    errors: list[str] = []

    for record in records:
        relative = safe_runtime_path(record.get("path"))
        source = source_dir / relative.name
        destination = repo_root.joinpath(*relative.parts)
        expected_hash = record["sha256"]
        expected_size = record["size_bytes"]

        if not source.is_file() or source.is_symlink():
            errors.append(f"source file is missing or unsafe: {source}")
            continue
        if source.stat().st_size != expected_size or sha256_file(source) != expected_hash:
            errors.append(f"source size/SHA-256 mismatch: {relative.name}")
            continue

        ensure_safe_parent(repo_root, destination.parent)
        if destination.exists() or destination.is_symlink():
            if (destination.is_symlink() or not destination.is_file()
                    or destination.stat().st_size != expected_size
                    or sha256_file(destination) != expected_hash):
                errors.append(f"destination differs; refusing to overwrite: {destination}")
                continue
            unchanged += 1
        else:
            pending.append((source, destination, expected_hash, expected_size))

    if errors:
        raise ImportErrorDetail("\n".join(errors))

    copied = 0
    for source, destination, expected_hash, expected_size in pending:
        destination.parent.mkdir(parents=True, exist_ok=True)
        ensure_safe_parent(repo_root, destination.parent)

        temporary_name: str | None = None
        try:
            # Staging beside the target makes replacement atomic on the same volume.
            with tempfile.NamedTemporaryFile(
                mode="wb", prefix=f".{destination.name}.", suffix=".tmp",
                dir=destination.parent, delete=False
            ) as temporary:
                temporary_name = temporary.name
                with source.open("rb") as stream:
                    shutil.copyfileobj(stream, temporary)
                temporary.flush()
                os.fsync(temporary.fileno())

            temporary_path = Path(temporary_name)
            if (temporary_path.stat().st_size != expected_size
                    or sha256_file(temporary_path) != expected_hash):
                raise ImportErrorDetail(f"staged file verification failed: {destination.name}")
            if destination.exists() or destination.is_symlink():
                if (destination.is_symlink() or not destination.is_file()
                        or destination.stat().st_size != expected_size
                        or sha256_file(destination) != expected_hash):
                    raise ImportErrorDetail(
                        f"destination changed during import; refusing to overwrite: {destination}"
                    )
                temporary_path.unlink()
                unchanged += 1
                continue

            os.replace(temporary_path, destination)
            copied += 1
        finally:
            if temporary_name:
                Path(temporary_name).unlink(missing_ok=True)

    for record in records:
        destination = repo_root.joinpath(*safe_runtime_path(record["path"]).parts)
        if (not destination.is_file() or destination.is_symlink()
                or destination.stat().st_size != record["size_bytes"]
                or sha256_file(destination) != record["sha256"]):
            raise ImportErrorDetail(f"post-import verification failed: {destination}")

    return copied, unchanged


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--repo-root", type=Path, default=Path(__file__).resolve().parents[1],
        help="Potreby source checkout (default: repository root)"
    )
    parser.add_argument(
        "--source-dir", type=Path, required=True,
        help="directory containing the six original MP3 files"
    )
    args = parser.parse_args(argv)

    try:
        copied, unchanged = import_assets(args.repo_root, args.source_dir)
    except (OSError, ImportErrorDetail) as exc:
        print(f"Potreby music import failed: {exc}", file=sys.stderr)
        return 2

    print(f"Potreby music assets verified: {copied} copied, {unchanged} already present.")
    print("All six MP3 files match Manifests/audio-source-library.v1.json.")
    print("Install FFmpeg/ffplay, rebuild Potreby, and press F10 to toggle music.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
