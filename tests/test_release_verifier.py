from __future__ import annotations

import hashlib
import io
import tarfile
import tempfile
import unittest
from pathlib import Path

from tools.verify_release import (
    EXPECTED_FILES,
    ReleaseVerificationError,
    create_release_evidence,
    verify_archive,
    verify_checksum_file,
    verify_elf_x86_64,
)


def fake_elf() -> bytes:
    header = bytearray(64)
    header[:4] = b"\x7fELF"
    header[4:7] = bytes((2, 1, 1))
    header[18:20] = (62).to_bytes(2, "little")
    return bytes(header)


def make_archive(path: Path, binary: bytes, *, extra: tuple[str, bytes] | None = None,
                 traversal: str | None = None, include_docs: bool = True) -> None:
    with tarfile.open(path, "w:gz") as archive:
        def add_file(name: str, payload: bytes, mode: int = 0o755) -> None:
            info = tarfile.TarInfo(name)
            info.size = len(payload)
            info.mode = mode
            archive.addfile(info, io.BytesIO(payload))

        add_file("usr/local/bin/potreby", binary)
        if include_docs:
            add_file("usr/local/share/doc/potreby/README.md", b"# Potreby\n", 0o644)
            add_file("usr/local/share/doc/potreby/LICENSE", b"Apache License\n", 0o644)
        if extra:
            add_file(extra[0], extra[1], 0o644)
        if traversal:
            add_file(traversal, b"unsafe", 0o644)


class ReleaseVerifierTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.binary = self.root / "potreby-linux-x86_64"
        self.binary.write_bytes(fake_elf())
        self.binary.chmod(0o755)
        self.archive = self.root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
        make_archive(self.archive, self.binary.read_bytes())

    def tearDown(self) -> None:
        self.temporary.cleanup()

    def test_accepts_expected_x86_64_elf(self) -> None:
        verify_elf_x86_64(self.binary)

    def test_rejects_wrong_architecture(self) -> None:
        wrong = bytearray(fake_elf())
        wrong[18:20] = (183).to_bytes(2, "little")
        self.binary.write_bytes(wrong)
        with self.assertRaisesRegex(ReleaseVerificationError, "x86_64"):
            verify_elf_x86_64(self.binary)

    def test_accepts_exact_package_and_binary_match(self) -> None:
        result = verify_archive(self.archive, self.binary)
        self.assertEqual(result["file_count"], 3)
        self.assertEqual(result["binary_sha256"], hashlib.sha256(self.binary.read_bytes()).hexdigest())

    def test_rejects_unexpected_package_payload(self) -> None:
        make_archive(self.archive, self.binary.read_bytes(),
                     extra=("usr/local/share/potreby/atlas.png", b"not approved"))
        with self.assertRaisesRegex(ReleaseVerificationError, "unexpected release payload"):
            verify_archive(self.archive, self.binary)

    def test_rejects_traversal(self) -> None:
        make_archive(self.archive, self.binary.read_bytes(), traversal="../outside")
        with self.assertRaisesRegex(ReleaseVerificationError, "traversal"):
            verify_archive(self.archive, self.binary)

    def test_rejects_missing_license_or_readme(self) -> None:
        make_archive(self.archive, self.binary.read_bytes(), include_docs=False)
        with self.assertRaisesRegex(ReleaseVerificationError, "exactly"):
            verify_archive(self.archive, self.binary)

    def test_rejects_mismatched_staged_and_packaged_binaries(self) -> None:
        make_archive(self.archive, fake_elf() + b"different")
        with self.assertRaisesRegex(ReleaseVerificationError, "differs"):
            verify_archive(self.archive, self.binary)

    def test_emits_manifest_and_exact_checksums(self) -> None:
        manifest, checksums = create_release_evidence(
            self.binary, self.archive, self.root / "dist", "0.4.0",
            "refs/tags/v0.4.0", "a" * 64, "cmake version 3.28.3",
            "g++ (Ubuntu) 13.3.0", 1798150000,
        )
        verify_checksum_file(checksums, [self.binary, self.archive, manifest])
        self.assertEqual(manifest.exists(), True)
        self.assertEqual(len(checksums.read_text(encoding="utf-8").splitlines()), 3)

    def test_rejects_tag_metadata_that_is_not_a_full_sha256_commit(self) -> None:
        with self.assertRaisesRegex(ReleaseVerificationError, "full SHA-256"):
            create_release_evidence(
                self.binary, self.archive, self.root / "dist", "0.4.0",
                "refs/tags/v0.4.0", "1234", "cmake 3.28", "g++", 1,
            )


if __name__ == "__main__":
    unittest.main()
