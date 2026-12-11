import hashlib
import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import stage_pregame_delta as d


@unittest.skipUnless(shutil.which("zstd"), "zstd is required")
class StagePregameDelta(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        root = Path(t.name).resolve()
        self.stock = root / "stock"
        self.candidate = root / "candidate"
        self.manifest = root / "base" / "manifest.json"
        self.out = root / "stage"
        self.original = b"x" * 10000
        self.new = b"x" * 9990 + b"translation"[:10]
        self.old_hash = hashlib.sha256(self.original).hexdigest()
        self.new_hash = hashlib.sha256(self.new).hexdigest()
        (self.stock / d.STOCK).parent.mkdir(parents=True)
        (self.stock / d.STOCK).write_bytes(self.original)
        self.candidate.write_bytes(self.new)
        self.manifest.parent.mkdir()
        self.base = {"stock": {d.STOCK: self.old_hash},
                     "target": {d.TARGET: self.old_hash, "unrelated": "keep"},
                     "jobs": {}, "pack": {"other": "keep"}}
        self.manifest.write_text(json.dumps(self.base))
        overrides = patch.multiple(d, SIZE=len(self.original),
                                   STOCK_SHA=self.old_hash, TARGET_SHA=self.new_hash)
        overrides.start()
        self.addCleanup(overrides.stop)

    def test_manifest_and_inputs(self):
        n, h = d.stage(self.manifest, self.stock, self.candidate, self.out)
        actual = json.loads((self.out / "manifest.json").read_text())
        blob = (self.out / d.PAYLOAD).read_bytes()
        self.assertEqual(actual["stock"], self.base["stock"])
        self.assertEqual(actual["target"], {d.TARGET: self.new_hash, "unrelated": "keep"})
        self.assertEqual(actual["jobs"][d.TARGET],
                         {"kind": "delta", "source": d.STOCK, "payload": d.PAYLOAD})
        self.assertEqual(actual["pack"], {"other": "keep", d.PAYLOAD: d.sha(blob)})
        self.assertEqual((n, h), (len(blob), d.sha(blob)))
        self.assertEqual(json.loads(self.manifest.read_text()), self.base)
        self.assertEqual((self.stock / d.STOCK).read_bytes(), self.original)

    def test_modified_candidate_rejected_without_writing(self):
        self.candidate.write_bytes(self.original)
        with self.assertRaisesRegex(ValueError, "match"):
            d.stage(self.manifest, self.stock, self.candidate, self.out)
        self.assertFalse(self.out.exists())

    def test_reject_preexisting_jobs(self):
        self.base["jobs"][d.TARGET] = {}
        self.manifest.write_text(json.dumps(self.base))
        with self.assertRaisesRegex(ValueError, "Base pack"):
            d.stage(self.manifest, self.stock, self.candidate, self.out)
        self.assertFalse(self.out.exists())

    def test_no_writes_into_original_game_or_existing_output(self):
        with self.assertRaises(ValueError):
            d.stage(self.manifest, self.stock, self.candidate, self.stock / "stage")
        self.out.mkdir()
        keep = self.out / "keep"
        keep.write_text("unchanged")
        with self.assertRaises(ValueError):
            d.stage(self.manifest, self.stock, self.candidate, self.out)
        self.assertEqual(keep.read_text(), "unchanged")


if __name__ == "__main__":
    unittest.main()
