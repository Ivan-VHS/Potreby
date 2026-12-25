#!/usr/bin/env python3
"""Verify and describe a Potreby Linux x86_64 release package.

The verifier deliberately accepts only the small, documented runtime package:
one ELF64 x86_64 executable plus README and license. It rejects archive traversal,
links, special files, unexpected payloads and mismatched staged/package bytes.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import struct
import sys
import tarfile
import tempfile
import subprocess
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import BinaryIO

MAX_FILE_BYTES = 128 * 1024 * 1024
MAX_ARCHIVE_BYTES = 256 * 1024 * 1024
EXPECTED_FILES = {
    ("bin", "potreby"),
    ("share", "doc", "potreby", "README.md"),
    ("share", "doc", "potreby", "LICENSE"),
}
HEX_SHA = re.compile(r"^[0-9a-f]{64}$")
SEMVER = re.compile(r"^[0-9]+\.[0-9]+\.[0-9]+$")


class ReleaseVerificationError(ValueError):
    """A release package failed a fail-closed verification gate."""


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ReleaseVerificationError(message)


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def verify_elf_x86_64(path: Path) -> None:
    require(path.is_file() and not path.is_symlink(), "release executable is missing or is a symbolic link")
    require(path.stat().st_size >= 64, "release executable is too small to be an ELF64 image")
    with path.open("rb") as source:
        header = source.read(64)
    require(header[:4] == b"\x7fELF", "release executable is not ELF")
    require(header[4] == 2, "release executable is not ELF64")
    require(header[5] == 1, "release executable is not little-endian ELF")
    require(header[6] == 1, "release executable has an unsupported ELF identification version")
    machine = struct.unpack_from("<H", header, 18)[0]
    require(machine == 62, f"release executable targets ELF machine {machine}, expected x86_64 (62)")
    require(os.access(path, os.X_OK), "release executable does not have its executable bit set")


def _normalized_archive_path(name: str) -> tuple[str, ...]:
    require(isinstance(name, str) and name, "archive contains an empty path")
    require("\x00" not in name and "\\" not in name, f"archive path contains a forbidden character: {name!r}")
    path = PurePosixPath(name)
    require(not path.is_absolute(), f"archive contains an absolute path: {name}")
    parts = tuple(part for part in path.parts if part not in ("", "."))
    require(parts and all(part != ".." for part in parts), f"archive path traversal rejected: {name}")
    require(len(parts) <= 16, f"archive path is too deep: {name}")
    return parts


def verify_archive(archive_path: Path, executable_path: Path) -> dict[str, object]:
    require(archive_path.is_file() and not archive_path.is_symlink(), "release TGZ is missing or is a symbolic link")
    require(archive_path.stat().st_size <= MAX_ARCHIVE_BYTES, "release TGZ exceeds the configured size limit")
    expected_binary_sha = sha256_file(executable_path)
    found: dict[tuple[str, ...], tarfile.TarInfo] = {}
    total_bytes = 0

    try:
        with tarfile.open(archive_path, mode="r:gz") as archive:
            for member in archive.getmembers():
                parts = _normalized_archive_path(member.name)
                if member.isdir():
                    continue
                require(member.isfile(), f"archive member is not a regular file: {member.name}")
                require(not member.issym() and not member.islnk() and not member.isdev() and not member.isfifo(),
                        f"archive contains a link or special file: {member.name}")
                require(member.size >= 0 and member.size <= MAX_FILE_BYTES,
                        f"archive member exceeds the size limit: {member.name}")
                total_bytes += member.size
                require(total_bytes <= MAX_ARCHIVE_BYTES, "uncompressed package exceeds the configured size limit")

                suffix = next((candidate for candidate in EXPECTED_FILES if len(parts) >= len(candidate)
                               and parts[-len(candidate):] == candidate), None)
                require(suffix is not None, f"unexpected release payload is not allowed: {member.name}")
                require(suffix not in found, f"duplicate release payload path: {member.name}")
                found[suffix] = member

            require(set(found) == EXPECTED_FILES,
                    "release archive must contain exactly bin/potreby, share/doc/potreby/README.md and share/doc/potreby/LICENSE")

            binary_member = found[("bin", "potreby")]
            require(bool(binary_member.mode & 0o111), "packaged Potreby executable is not marked executable")
            binary_stream = archive.extractfile(binary_member)
            require(binary_stream is not None, "cannot read the packaged Potreby executable")
            with binary_stream:
                digest = hashlib.sha256()
                for block in iter(lambda: binary_stream.read(1024 * 1024), b""):
                    digest.update(block)
            require(digest.hexdigest() == expected_binary_sha,
                    "packaged executable differs from the staged release executable")

            for doc_key in (("share", "doc", "potreby", "README.md"), ("share", "doc", "potreby", "LICENSE")):
                stream = archive.extractfile(found[doc_key])
                require(stream is not None, f"cannot read required package document: {doc_key[-1]}")
                with stream:
                    sample = stream.read(1024 * 1024)
                require(sample.strip(), f"required package document is empty: {doc_key[-1]}")
    except (tarfile.TarError, OSError) as error:
        raise ReleaseVerificationError(f"cannot inspect release TGZ: {error}") from error

    return {
        "archive_bytes": archive_path.stat().st_size,
        "uncompressed_bytes": total_bytes,
        "file_count": len(found),
        "binary_sha256": expected_binary_sha,
    }


def smoke_test_packaged_binary(archive_path: Path) -> None:
    """Run headless commands from the exact executable bytes stored in the TGZ."""
    try:
        with tarfile.open(archive_path, mode="r:gz") as archive:
            member = next(item for item in archive.getmembers()
                          if item.isfile() and _normalized_archive_path(item.name)[-2:] == ("bin", "potreby"))
            source = archive.extractfile(member)
            require(source is not None, "cannot extract executable for package smoke test")
            with tempfile.TemporaryDirectory(prefix="potreby-release-smoke-") as temporary:
                executable = Path(temporary) / "potreby"
                with source, executable.open("wb") as output:
                    for block in iter(lambda: source.read(1024 * 1024), b""):
                        output.write(block)
                executable.chmod(0o755)
                for argument in ("--help", "--version", "--self-test"):
                    completed = subprocess.run(
                        [str(executable), argument],
                        check=False,
                        capture_output=True,
                        text=True,
                        timeout=15,
                    )
                    require(completed.returncode == 0,
                            f"packaged executable {argument} failed ({completed.returncode}): "
                            f"{completed.stderr[-1200:]}")
    except (tarfile.TarError, OSError, StopIteration, subprocess.SubprocessError) as error:
        raise ReleaseVerificationError(f"packaged executable smoke test failed: {error}") from error


def create_release_evidence(
    executable: Path,
    archive: Path,
    output_dir: Path,
    version: str,
    source_ref: str,
    source_commit: str,
    cmake_version: str,
    compiler: str,
    source_date_epoch: int,
) -> tuple[Path, Path]:
    require(SEMVER.fullmatch(version) is not None, "version must be canonical X.Y.Z semantic version")
    require(bool(source_ref.strip()) and "\n" not in source_ref, "source ref is empty or malformed")
    require(HEX_SHA.fullmatch(source_commit.lower()) is not None, "source commit must be a full SHA-256 Git object ID")
    require(source_date_epoch >= 0, "SOURCE_DATE_EPOCH must be a non-negative integer")
    require(bool(cmake_version.strip()) and bool(compiler.strip()), "toolchain metadata is missing")

    output_dir.mkdir(parents=True, exist_ok=True)
    binary_digest = sha256_file(executable)
    archive_digest = sha256_file(archive)
    instant = datetime.fromtimestamp(source_date_epoch, tz=timezone.utc).replace(microsecond=0)

    manifest = {
        "schema": "potreby.release-manifest.v1",
        "version": version,
        "platform": "linux-x86_64",
        "source_ref": source_ref,
        "source_commit": source_commit.lower(),
        "source_date_epoch": source_date_epoch,
        "source_timestamp_utc": instant.isoformat().replace("+00:00", "Z"),
        "toolchain": {
            "cmake": cmake_version.strip(),
            "compiler": compiler.strip(),
            "python": sys.version.split()[0],
        },
        "artifacts": [
            {
                "name": executable.name,
                "size_bytes": executable.stat().st_size,
                "sha256": binary_digest,
                "role": "standalone-elf-executable",
            },
            {
                "name": archive.name,
                "size_bytes": archive.stat().st_size,
                "sha256": archive_digest,
                "role": "portable-tgz-package",
            },
        ],
        "package_policy": {
            "allowed_payloads": [
                "bin/potreby",
                "share/doc/potreby/README.md",
                "share/doc/potreby/LICENSE",
            ],
            "unapproved_artwork_included": False,
            "audio_production_modules_included": False,
            "platform_claims": ["linux-x86_64"],
        },
    }
    manifest_path = output_dir / "RELEASE-MANIFEST.json"
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, sort_keys=True, indent=2) + "\n",
                             encoding="utf-8")

    checksum_paths = [executable, archive, manifest_path]
    checksums_path = output_dir / "SHA256SUMS"
    checksums_path.write_text(
        "".join(f"{sha256_file(path)}  {path.name}\n" for path in sorted(checksum_paths, key=lambda p: p.name)),
        encoding="utf-8",
    )
    return manifest_path, checksums_path


def verify_checksum_file(checksum_path: Path, expected_files: list[Path]) -> None:
    lines = checksum_path.read_text(encoding="utf-8").splitlines()
    entries: dict[str, str] = {}
    for line in lines:
        parts = line.split()
        require(len(parts) == 2 and HEX_SHA.fullmatch(parts[0]) is not None,
                "SHA256SUMS contains a malformed line")
        require(parts[1] not in entries, f"SHA256SUMS contains a duplicate entry: {parts[1]}")
        entries[parts[1]] = parts[0]
    expected_names = {path.name for path in expected_files}
    require(set(entries) == expected_names, "SHA256SUMS does not cover exactly the release artifacts and manifest")
    for path in expected_files:
        require(entries[path.name] == sha256_file(path), f"SHA-256 mismatch: {path.name}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--source-ref", required=True)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--cmake-version", required=True)
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--source-date-epoch", type=int, required=True)
    args = parser.parse_args()

    try:
        verify_elf_x86_64(args.binary)
        archive_result = verify_archive(args.archive, args.binary)
        smoke_test_packaged_binary(args.archive)
        manifest, checksums = create_release_evidence(
            args.binary, args.archive, args.output_dir, args.version, args.source_ref,
            args.source_commit, args.cmake_version, args.compiler, args.source_date_epoch,
        )
        verify_checksum_file(checksums, [args.binary, args.archive, manifest])
    except (OSError, ValueError, KeyError, TypeError, ReleaseVerificationError) as error:
        print(f"potreby-release-verifier: {error}", file=sys.stderr)
        return 1

    print(f"Release verification passed: {archive_result['file_count']} files in package")
    print(f"Manifest: {manifest}")
    print(f"Checksums: {checksums}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
