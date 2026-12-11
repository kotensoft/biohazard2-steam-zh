import hashlib
import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import stage_pregame_set as s


@unittest.skipUnless(shutil.which("zstd"), "zstd is required")
class StagePregameSet(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.root = Path(t.name)
        self.stock, self.base, self.overlay = (self.root / name for name in ("stock", "base", "overlay"))
        self.base.mkdir()
        self.manifest = self.base / "manifest.json"
        self.contract = self.root / "contract.json"
        self.rel = "japanese/Gallery/mock.dat"
        self.raw = b"a" * 4096
        self.localized = b"a" * 4090 + b"change"
        for p, data in ((self.stock, self.raw), (self.overlay, self.localized)):
            f = p / self.rel
            f.parent.mkdir(parents=True)
            f.write_bytes(data)
        self.spec = {"path": self.rel, "original": s.sha(self.raw), "patched": s.sha(self.localized)}
        self.contract.write_text(json.dumps([self.spec]))
        self.manifest.write_text(json.dumps(
            {"stock": {self.rel: self.spec["original"]},
             "target": {"game/" + self.rel: self.spec["original"]}, "jobs": {}, "pack": {}}))
        self.settings = patch.object(s, "CONTRACT", self.contract)
        self.settings.start()
        self.addCleanup(self.settings.stop)

    def test_repeatable(self):
        a, b = self.root / "a", self.root / "b"
        for p in (a, b):
            self.assertEqual(s.stage(self.manifest, self.stock, [self.overlay], p)[0], 1)
        paths = sorted(f.relative_to(a) for f in a.rglob("*") if f.is_file())
        self.assertEqual(len(paths), 2)
        for p in paths:
            self.assertEqual(hashlib.sha256((a / p).read_bytes()).digest(),
                             hashlib.sha256((b / p).read_bytes()).digest())
        self.assertEqual((self.stock / self.rel).read_bytes(), self.raw)

    def test_reject_collision_and_symlink(self):
        out = self.root / "out"
        with self.assertRaisesRegex(ValueError, "exactly one"):
            s.stage(self.manifest, self.stock, [self.overlay, self.overlay], out)
        self.assertFalse(out.exists())
        target = self.overlay / self.rel
        target.unlink()
        target.symlink_to(self.stock / self.rel)
        with self.assertRaisesRegex(ValueError, "ordinary file"):
            s.stage(self.manifest, self.stock, [self.overlay], out)
        self.assertFalse(out.exists())

    def test_reject_bad_hash(self):
        out = self.root / "out"
        (self.overlay / self.rel).write_bytes(self.raw)
        with self.assertRaisesRegex(ValueError, "digest"):
            s.stage(self.manifest, self.stock, [self.overlay], out)
        self.assertFalse(out.exists())


if __name__ == "__main__":
    unittest.main()
