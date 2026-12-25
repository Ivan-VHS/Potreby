from __future__ import annotations

import io
import os
import tarfile
import tempfile
import unittest
from pathlib import Path

from install_potreby import InstallError, install_archive


class PotrebyInstallerTests(unittest.TestCase):
    def make_archive(self, folder: Path, entries: dict[str, tuple[bytes, int]] | None = None) -> Path:
        archive_path = folder / "Potreby-0.4.0-Linux-x86_64.tar.gz"
        payloads = entries or {
            "bin/potreby": (b"native-binary-placeholder", 0o755),
            "share/doc/potreby/README.md": (b"Potreby release", 0o644),
            "share/doc/potreby/LICENSE": (b"License text", 0o644),
        }
        with tarfile.open(archive_path, "w:gz") as archive:
            for name, (payload, mode) in payloads.items():
                info = tarfile.TarInfo(name)
                info.size = len(payload)
                info.mode = mode
                archive.addfile(info, io.BytesIO(payload))
        return archive_path

    def test_install_extracts_only_the_minimal_runtime_files(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root)
            target = root / "Applications" / "Potreby"
            executable = install_archive(archive, target)
            self.assertEqual(executable.read_bytes(), b"native-binary-placeholder")
            self.assertTrue(os.access(executable, os.X_OK))
            self.assertTrue((target / "share/doc/potreby/LICENSE").is_file())

    def test_install_rejects_path_traversal(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root, {
                "../../outside": (b"no", 0o644),
                "bin/potreby": (b"binary", 0o755),
                "share/doc/potreby/README.md": (b"readme", 0o644),
                "share/doc/potreby/LICENSE": (b"license", 0o644),
            })
            with self.assertRaisesRegex(InstallError, "unsafe archive path"):
                install_archive(archive, root / "install")
            self.assertFalse((root.parent / "outside").exists())

    def test_install_rejects_symbolic_links(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive_path = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            with tarfile.open(archive_path, "w:gz") as archive:
                link = tarfile.TarInfo("bin/potreby")
                link.type = tarfile.SYMTYPE
                link.linkname = "/etc/passwd"
                archive.addfile(link)
            with self.assertRaisesRegex(InstallError, "links and special"):
                install_archive(archive_path, root / "install")

    def test_existing_installation_requires_explicit_force(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root)
            target = root / "Applications" / "Potreby"
            target.mkdir(parents=True)
            (target / "keep.txt").write_text("existing", encoding="utf-8")
            with self.assertRaisesRegex(InstallError, "pass --force"):
                install_archive(archive, target)
            self.assertEqual((target / "keep.txt").read_text(encoding="utf-8"), "existing")

    def test_force_replaces_existing_installation_atomically(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root)
            target = root / "Applications" / "Potreby"
            target.mkdir(parents=True)
            (target / "old.txt").write_text("old", encoding="utf-8")
            install_archive(archive, target, force=True)
            self.assertTrue((target / "bin/potreby").is_file())
            self.assertFalse((target / "old.txt").exists())


if __name__ == "__main__":
    unittest.main()
