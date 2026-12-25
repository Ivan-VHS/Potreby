#!/usr/bin/env python3
"""Verify the Linux x86_64 Potreby release payload before publication.

The verifier deliberately uses only the Python standard library. It checks
ELF architecture, CLI version, package contents, safe archive entries and the
SHA-256 file that the installer consumes.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import stat
import struct
import subprocess
import sys
import tarfile
from pathlib import Path, PurePosixPath
from typing import Any


class VerificationError(RuntimeError):
    """A release artifact failed its publication contract."""


ELF_MAGIC = b"\x7fELF"
EM_X86_64 = 62
EXPECTED_PACKAGE_FILES = {
    "bin/potreby",
    "share/doc/potreby/README.md",
    "share/doc/potreby/LICENSE",
}
EXPECTED_PACKAGE_DIRS = {"bin", "share", "share/doc", "share/doc/potreby"}
MAX_ARCHIVE_ENTRIES = 32
MAX_PACKAGE_FILE_BYTES = 128 * 1024 * 1024
VERSION_RE = re.compile(r"(?<![0-9])([0-9]+\.[0-9]+\.[0-9]+(?:[-+][0-9A-Za-z.-]+)?)(?![0-9A-Za-z.-])")
SHA256_RE = re.compile(r"^[0-9a-fA-F]{64}$")
COMMIT_RE = re.compile(r"^(?:[0-9a-fA-F]{40}|[0-9a-fA-F]{64})$")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def inspect_elf_x86_64(path: Path) -> dict[str, Any]:
    """Read enough of the ELF header to reject the wrong binary/architecture."""
    try:
        with path.open("rb") as stream:
            header = stream.read(64)
    except OSError as exc:
        raise VerificationError(f"cannot read executable {path}: {exc}") from exc

    if len(header) < 24 or header[:4] != ELF_MAGIC:
        raise VerificationError("release executable is not an ELF binary")
    if header[4] != 2:
        raise VerificationError("release executable must use ELF64")
    if header[5] != 1:
        raise VerificationError("Linux x86_64 release executable must use little-endian ELF")
    if header[6] != 1:
        raise VerificationError("release executable has an unsupported ELF header version")

    byte_order = "little"
    header_size = int.from_bytes(header[52:54], byte_order)
    if header_size != 64:
        raise VerificationError(f"ELF64 executable has an invalid header size: {header_size}")
    elf_type = int.from_bytes(header[16:18], byte_order)
    machine = int.from_bytes(header[18:20], byte_order)
    elf_version = int.from_bytes(header[20:24], byte_order)
    if elf_type not in (2, 3):  # ET_EXEC or PIE/shared-object style ET_DYN.
        raise VerificationError(f"unsupported ELF executable type: {elf_type}")
    if machine != EM_X86_64:
        raise VerificationError(f"release executable is not x86_64 (ELF machine={machine})")
    if elf_version != 1:
        raise VerificationError("release executable has an invalid ELF version")

    mode = path.stat().st_mode
    if not stat.S_ISREG(mode) or not mode & (stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH):
        raise VerificationError("release executable must be a regular executable file")

    return {"format": "ELF64", "byte_order": byte_order, "machine": "x86_64", "elf_type": elf_type}


def read_cli_version(binary: Path) -> str:
    """Ask the staged executable for its own version instead of trusting a tag."""
    try:
        result = subprocess.run(
            [str(binary), "--version"],
            check=True,
            capture_output=True,
            text=True,
            timeout=10,
        )
    except (OSError, subprocess.SubprocessError) as exc:
        raise VerificationError(f"executable --version check failed: {exc}") from exc

    output = (result.stdout + "\n" + result.stderr).strip()
    match = VERSION_RE.search(output)
    if not match:
        raise VerificationError(f"executable --version did not report a semantic version: {output!r}")
    return match.group(1)


def parse_checksums(path: Path) -> dict[str, str]:
    """Parse GNU sha256sum lines and reject malformed or duplicate entries."""
    try:
        lines = path.read_text(encoding="utf-8").splitlines()
    except (OSError, UnicodeError) as exc:
        raise VerificationError(f"cannot read SHA256SUMS: {exc}") from exc

    entries: dict[str, str] = {}
    for number, line in enumerate(lines, start=1):
        if not line.strip():
            continue
        parts = line.split(maxsplit=1)
        if len(parts) != 2 or not SHA256_RE.fullmatch(parts[0]):
            raise VerificationError(f"invalid SHA256SUMS entry on line {number}")
        filename = parts[1].lstrip("*")
        if not filename or filename in (".", "..") or "/" in filename or "\\" in filename:
            raise VerificationError(f"unsafe checksum filename on line {number}: {filename!r}")
        if filename in entries:
            raise VerificationError(f"duplicate SHA256SUMS entry: {filename}")
        entries[filename] = parts[0].lower()

    if not entries:
        raise VerificationError("SHA256SUMS contains no entries")
    return entries


def _safe_tar_name(name: str) -> str:
    if name in (".", "./"):
        return "."
    if not name:
        raise VerificationError("archive contains an empty path")
    if "\\" in name:
        raise VerificationError(f"archive path contains a backslash: {name!r}")
    path = PurePosixPath(name)
    if path.is_absolute() or not path.parts or ".." in path.parts:
        raise VerificationError(f"unsafe archive path: {name!r}")
    normalized = "/".join(part for part in path.parts if part not in ("", "."))
    return normalized or "."


def inspect_archive(path: Path, binary_digest: str) -> list[dict[str, Any]]:
    """Validate the CPack TGZ layout and prove it carries the staged executable.

    CPack's TGZ generator wraps install paths in a single directory named after
    the package file (for example ``Potreby-0.4.0-Linux-x86_64/``). The verifier
    strips that one expected prefix before comparing the install payload.
    """
    package_root = path.name.removesuffix(".tar.gz")
    if not package_root.startswith("Potreby-"):
        raise VerificationError(f"unexpected CPack package root: {package_root!r}")

    files: set[str] = set()
    directories: set[str] = set()
    seen: set[str] = set()
    manifest_entries: list[dict[str, Any]] = []
    binary_seen = False
    total_uncompressed = 0

    try:
        with tarfile.open(path, mode="r:gz") as archive:
            members = archive.getmembers()
            if len(members) > MAX_ARCHIVE_ENTRIES:
                raise VerificationError(
                    f"release package has too many entries: {len(members)} > {MAX_ARCHIVE_ENTRIES}"
                )

            root_prefix = package_root + "/"
            for member in members:
                archive_name = _safe_tar_name(member.name)
                if archive_name == package_root:
                    if not member.isdir():
                        raise VerificationError("CPack package root must be a directory")
                    continue
                if not archive_name.startswith(root_prefix):
                    raise VerificationError(
                        f"archive entry is outside the expected CPack root {package_root!r}: {archive_name!r}"
                    )

                name = archive_name[len(root_prefix):]
                if not name:
                    raise VerificationError("archive contains an empty package-relative path")
                if name in seen:
                    raise VerificationError(f"duplicate archive path: {name}")
                seen.add(name)

                if member.issym() or member.islnk() or member.isdev() or member.isfifo():
                    raise VerificationError(f"unsupported link or special archive entry: {name}")
                if member.isdir():
                    if name not in EXPECTED_PACKAGE_DIRS:
                        raise VerificationError(f"unexpected directory in release package: {name}")
                    directories.add(name)
                    manifest_entries.append({"path": name, "type": "directory"})
                    continue
                if not member.isfile():
                    raise VerificationError(f"unsupported archive entry type: {name}")
                if member.size <= 0:
                    raise VerificationError(f"release package file is empty: {name}")
                if member.size > MAX_PACKAGE_FILE_BYTES:
                    raise VerificationError(
                        f"release package file exceeds {MAX_PACKAGE_FILE_BYTES} bytes: {name}"
                    )

                total_uncompressed += member.size
                if total_uncompressed > MAX_PACKAGE_FILE_BYTES + 2 * 1024 * 1024:
                    raise VerificationError("release package exceeds the uncompressed size budget")

                files.add(name)
                entry: dict[str, Any] = {"path": name, "type": "file", "size": member.size}
                if name == "bin/potreby":
                    if not member.mode & 0o111:
                        raise VerificationError("packaged bin/potreby is not executable")
                    extracted = archive.extractfile(member)
                    if extracted is None:
                        raise VerificationError("cannot read packaged bin/potreby")
                    digest = hashlib.sha256()
                    with extracted:
                        for chunk in iter(lambda: extracted.read(1024 * 1024), b""):
                            digest.update(chunk)
                    if digest.hexdigest() != binary_digest:
                        raise VerificationError("packaged executable differs from the staged release executable")
                    entry["sha256"] = digest.hexdigest()
                    binary_seen = True
                elif name in EXPECTED_PACKAGE_FILES:
                    pass
                else:
                    raise VerificationError(f"unexpected file in release package: {name}")
                manifest_entries.append(entry)
    except (OSError, tarfile.TarError) as exc:
        raise VerificationError(f"cannot inspect release archive: {exc}") from exc

    if files != EXPECTED_PACKAGE_FILES:
        missing = sorted(EXPECTED_PACKAGE_FILES - files)
        extra = sorted(files - EXPECTED_PACKAGE_FILES)
        raise VerificationError(f"package file set mismatch; missing={missing}, extra={extra}")
    if directories != EXPECTED_PACKAGE_DIRS:
        missing = sorted(EXPECTED_PACKAGE_DIRS - directories)
        extra = sorted(directories - EXPECTED_PACKAGE_DIRS)
        raise VerificationError(f"package directory set mismatch; missing={missing}, extra={extra}")
    if not binary_seen:
        raise VerificationError("release package does not contain bin/potreby")

    manifest_entries.sort(key=lambda item: (item["path"], item["type"]))
    return manifest_entries


def verify_release(
    binary: Path,
    archive: Path,
    checksums: Path,
    tag: str,
    commit: str,
    manifest_out: Path | None = None,
) -> dict[str, Any]:
    for label, path in (("binary", binary), ("archive", archive), ("checksums", checksums)):
        if not path.is_file():
            raise VerificationError(f"{label} is missing: {path}")

    elf = inspect_elf_x86_64(binary)
    version = read_cli_version(binary)
    expected_archive = f"Potreby-{version}-Linux-x86_64.tar.gz"
    if archive.name != expected_archive:
        raise VerificationError(f"unexpected package name: {archive.name}; expected {expected_archive}")

    tag_version = tag[1:] if tag.startswith("v") else tag
    if VERSION_RE.fullmatch(tag_version) and tag_version != version:
        raise VerificationError(f"tag version {tag_version} does not match executable version {version}")
    if not COMMIT_RE.fullmatch(commit):
        raise VerificationError("source commit must be a full 40- or 64-character hexadecimal SHA")

    entries = parse_checksums(checksums)
    expected_names = {binary.name, archive.name}
    if set(entries) != expected_names:
        raise VerificationError(
            f"SHA256SUMS must cover exactly {sorted(expected_names)}; found {sorted(entries)}"
        )

    binary_digest = sha256_file(binary)
    archive_digest = sha256_file(archive)
    if entries[binary.name] != binary_digest:
        raise VerificationError("SHA-256 mismatch for the staged executable")
    if entries[archive.name] != archive_digest:
        raise VerificationError("SHA-256 mismatch for the install archive")

    package_entries = inspect_archive(archive, binary_digest)
    manifest = {
        "schema": "potreby.release-manifest.v1",
        "product": "Potreby",
        "version": version,
        "tag": tag,
        "source_commit": commit,
        "target": {"os": "linux", "architecture": "x86_64", **elf},
        "artifacts": [
            {"name": binary.name, "size_bytes": binary.stat().st_size, "sha256": binary_digest},
            {"name": archive.name, "size_bytes": archive.stat().st_size, "sha256": archive_digest},
        ],
        "package_root": archive.name.removesuffix(".tar.gz"),
        "package_files": package_entries,
        "checksum_file": {"name": checksums.name, "entries": entries},
        "verification": {
            "cli_version": "passed",
            "elf_architecture": "passed",
            "package_contents": "passed",
            "package_executable_matches_staged_binary": "passed",
            "sha256": "passed",
        },
    }

    if manifest_out is not None:
        manifest_out.parent.mkdir(parents=True, exist_ok=True)
        manifest_out.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True, help="staged Linux x86_64 executable")
    parser.add_argument("--archive", type=Path, required=True, help="CPack TGZ install archive")
    parser.add_argument("--checksums", type=Path, required=True, help="GNU sha256sum output")
    parser.add_argument("--tag", required=True, help="Git tag or dispatch ref name")
    parser.add_argument("--commit", required=True, help="full source commit SHA")
    parser.add_argument("--manifest-out", type=Path, help="optional JSON release manifest output")
    args = parser.parse_args()

    try:
        manifest = verify_release(
            args.binary, args.archive, args.checksums, args.tag, args.commit, args.manifest_out
        )
    except (VerificationError, OSError) as exc:
        print(f"potreby-release-verifier: {exc}", file=sys.stderr)
        return 2

    print(
        "Potreby release verification passed: "
        f"{manifest['version']} / Linux x86_64 / "
        f"{len(manifest['package_files'])} package entries."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
