import hashlib
import os
from pathlib import Path
import tempfile
import unittest
from linux.import_bio2_save import import_save, proton_name

JP = "レオン１＿０２＿研究所モニタ－室.BIOHAZARD2"
MOJIBAKE = JP.encode("cp932").decode("cp936")
SAVE = b"SC" + b"x" * 2046

class SaveImport(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.TemporaryDirectory()
        self.addCleanup(self.t.cleanup)
        root = Path(self.t.name)
        self.w = root / "windows"
        self.w.mkdir()
        self.p = root / "proton"
        self.p.mkdir()
        self.src = self.w / MOJIBAKE
        self.src.write_bytes(SAVE)
        self.out = self.p / JP

    def test_preview_and_repeated_import_and_rollback(self):
        self.assertEqual("preview", import_save(self.src, self.p)["status"])
        self.assertEqual([], list(self.p.iterdir()))
        applied = import_save(self.src, self.p, apply=True)
        self.assertEqual(("copied", hashlib.sha256(SAVE).hexdigest()), (applied["status"], applied["sha256"]))
        self.assertEqual(SAVE, self.out.read_bytes())
        self.assertEqual("already-present", import_save(self.src, self.p, apply=True)["status"])
        self.out.unlink()
        self.assertEqual(SAVE, self.src.read_bytes())
        self.assertEqual([], list(self.p.iterdir()))

    def test_never_overwrite_newer_slot(self):
        newer = b"SC" + b"y" * 2046
        self.out.write_bytes(newer)
        with self.assertRaises(FileExistsError):
            import_save(self.src, self.p, apply=True)
        self.assertEqual(newer, self.out.read_bytes())
        self.assertEqual(SAVE, self.src.read_bytes())

    def test_do_not_follow_destination_symlink(self):
        self.out.symlink_to(self.src)
        with self.assertRaises(OSError):
            import_save(self.src, self.p, apply=True)
        self.assertTrue(self.out.is_symlink())

    def test_wrong_content_disallowed(self):
        for data in (b"SCtoo short", b"X" * 2048):
            self.src.write_bytes(data)
            with self.assertRaises(ValueError):
                import_save(self.src, self.p, apply=True)
            self.assertEqual([], list(self.p.iterdir()))

    def test_only_expected_name(self):
        self.assertEqual(JP, proton_name(JP))
        self.assertEqual(JP, proton_name(MOJIBAKE))
        with self.assertRaises(ValueError):
            proton_name("random.BIOHAZARD2")
        with self.assertRaises(ValueError):
            proton_name("../" + JP)

if __name__ == "__main__":
    unittest.main()
