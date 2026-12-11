import io
import json
from pathlib import Path
import sys
import tarfile
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import export_translation_sources as e


class TextExport(unittest.TestCase):
    def make(self, files):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        dest = Path(tmp.name) / "test.tar.zst"
        with tarfile.open(dest, "w:zst") as t:
            for name, value in files:
                b = value.encode("utf8")
                info = tarfile.TarInfo(name)
                info.size = len(b)
                t.addfile(info, io.BytesIO(b))
        return dest

    def seed(self):
        return [
            (e.PREFIX + "file00-zh.json", json.dumps(
                {"pages":{"1":["样文",["方案甲","方案乙"]],"2":None}, "original":"not shared"})),
            (e.PREFIX + "stage3-zh-draft.tsv", "0000000000000000\t示例。\tprivate note\n"),
            (e.PREFIX + "document-titles.tsv", "id\tJP\tZH\n00\tORIGINAL\t测试\n"),
            ("qa/never-exported.txt", "private fixture"),
            (e.PREFIX + "stage3-source-r1.tsv", "private fixture"),
        ]

    def test_allowlisted_projection(self):
        data = e.collect(self.make(self.seed()))
        self.assertEqual(data["document_pages"]["00"]["1"], ["样文",["方案甲","方案乙"]])
        self.assertIsNone(data["document_pages"]["00"]["2"])
        self.assertEqual(data["document_titles"]["00"], "测试")
        self.assertNotIn("private", str(data))
        self.assertNotIn("ORIGINAL", str(data))

    def test_private_and_duplicate_block(self):
        seed=self.seed()
        seed[1]=(seed[1][0],"0000000000000000\t192.168.3.1\n")
        with self.assertRaisesRegex(ValueError, "private"):
            e.collect(self.make(seed))
        seed=self.seed()
        with self.assertRaisesRegex(ValueError, "Repeated"):
            e.collect(self.make(seed+[seed[1]]))


if __name__ == "__main__":
    unittest.main()
