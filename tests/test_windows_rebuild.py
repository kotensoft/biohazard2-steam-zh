import json
from pathlib import Path
import sys
import tempfile
import unittest

from compression import zstd

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "windows"))
import rebuild as w


class WindowsRebuild(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.stock = self.root / "stock"
        self.pack = self.root / "base"
        self.dest = self.stock / "re2zh"
        (self.stock / "japanese").mkdir(parents=True)
        (self.pack / "payload").mkdir(parents=True)
        self.file = "japanese/MENU.DAT"
        self.ptr = self.stock / self.file
        self.original = (b"stock" * 100) + b"before"
        self.bt = (b"stock" * 100) + b"after!"
        self.ptr.write_bytes(self.original)
        dic = zstd.ZstdDict(self.original, is_raw=True).as_prefix
        self.blob = self.pack / "payload/one.zst"
        self.blob.write_bytes(zstd.compress(self.bt, zstd_dict=dic))
        self.native = self.root / "d3d9.dll"
        self.native.write_bytes(b"native")
        self.m = {
            "stock": {self.file: w.digest(self.ptr)},
            "pack": {"payload/one.zst": w.digest(self.blob)},
            "target": {w.NATIVE: "0"*64, "game/" + self.file: "0"*64},
            "jobs": {"game/" + self.file: {"kind": "delta", "source": self.file, "payload": "payload/one.zst"}},
        }
        import hashlib
        self.m["target"]["game/" + self.file] = hashlib.sha256(self.bt).hexdigest()
        self.write_manifest()

    def write_manifest(self):
        (self.pack / "manifest.json").write_text(json.dumps(self.m), encoding="utf-8")

    def rebuild(self, dest=None, check=False):
        return w.rebuild(self.stock, self.pack, dest or self.dest, self.native, w.digest(self.native), check)

    def test_rebuild_and_existing_destination(self):
        self.assertEqual(self.rebuild(check=True), 2)
        self.assertFalse(self.dest.exists())
        self.assertEqual(self.rebuild(), 2)
        self.assertEqual((self.dest / self.file).read_bytes(), self.bt)
        self.assertEqual(self.ptr.read_bytes(), self.original)
        self.assertEqual((self.dest / "japanese/d3d9.dll").read_bytes(), self.native.read_bytes())
        self.assertEqual((self.dest / "japanese/re2zh-windows.v1").read_bytes(), w.MARKER)
        self.assertEqual(list((self.dest / "japanese/zh-saves").iterdir()), [])
        with self.assertRaisesRegex(ValueError, "Destination"):
            self.rebuild()

    def test_no_half_install_from_invalid_hash(self):
        self.m["target"]["game/" + self.file] = "f"*64
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "checksum"):
            self.rebuild()
        self.assertFalse(self.dest.exists())
        self.assertEqual(list(self.stock.iterdir()), [self.stock / "japanese"])

    def test_case_collision_and_wrong_output(self):
        with self.assertRaisesRegex(ValueError, "Destination"):
            self.rebuild(self.stock / "japanese/unsafe")
        self.m["stock"][self.file.lower()] = self.m["stock"][self.file]
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "collision"):
            self.rebuild()
        self.assertFalse(self.dest.exists())

    def test_default_graphics_preserves_changed_original(self):
        import hashlib
        canonical = hashlib.sha256(w.DISPLAY_DEFAULT).hexdigest()
        original = self.stock / w.DISPLAY_CONFIG
        original.write_bytes(b"[dxcfg]\r\ngamma=1.3\r\n")
        self.m["stock"][w.DISPLAY_CONFIG] = canonical
        target = "game/" + w.DISPLAY_CONFIG
        self.m["target"][target] = canonical
        self.write_manifest()
        self.assertEqual(self.rebuild(), 3)
        self.assertEqual(original.read_bytes(), b"[dxcfg]\r\ngamma=1.3\r\n")
        self.assertEqual((self.dest / w.DISPLAY_CONFIG).read_bytes(), w.DISPLAY_DEFAULT)

    def test_never_uses_mutable_graphics_as_delta_input(self):
        import hashlib
        canonical = hashlib.sha256(w.DISPLAY_DEFAULT).hexdigest()
        self.m["stock"][w.DISPLAY_CONFIG] = canonical
        self.m["target"]["game/" + w.DISPLAY_CONFIG] = canonical
        self.m["jobs"]["game/" + self.file]["source"] = w.DISPLAY_CONFIG
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "graphics settings"):
            self.rebuild()
        self.assertFalse(self.dest.exists())

    def test_archive_prefix_and_trailing_data(self):
        self.blob.write_bytes(self.blob.read_bytes() + b"trailing bytes")
        self.m["pack"]["payload/one.zst"] = w.digest(self.blob)
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, "patch frame"):
            self.rebuild()
        self.assertFalse(self.dest.exists())


if __name__ == "__main__":
    unittest.main()
