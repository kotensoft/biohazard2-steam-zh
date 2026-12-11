from pathlib import Path
import json
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from build_release_assets import verify,sha,RUNTIME
from build_inventory_description_table import read_guards,regenerate,write_table
from build_runtime_glyphs import overlay,result_overlay


class CompleteSourceTest(unittest.TestCase):
    def test_inventory_translations_rebuild_native_table(self):
        raw=(ROOT/"runtime/all-desc-records.inc").read_text()
        guards=read_guards(raw)
        text=json.loads((ROOT/"localization/text/inventory-descriptions.json").read_text())
        self.assertEqual(len(text),99)
        self.assertEqual(regenerate(text,guards),guards)
        self.assertEqual(write_table(guards),raw)

    def test_own_glyph_can_recur_at_multiple_slots(self):
        b=overlay({"1":"字","2":"字"},{"字":[1]*196})
        self.assertEqual(b[56:112],b[112:168])
        self.assertNotEqual(b[56:112],bytes(56))

    def test_runtime_results_use_authored_cell_art(self):
        src=json.loads((ROOT/"localization/text/runtime-result-art.json").read_text())
        self.assertEqual(len(result_overlay(src)),262144)
        src["rows"][0]["cells"][0]["alpha_rows"]=["--"*14]*14
        with self.assertRaisesRegex(ValueError,"differs"):
            result_overlay(src)
        self.assertEqual(len(result_overlay(src,True)),262144)

    def test_strict_output_coverage(self):
        with tempfile.TemporaryDirectory() as root:
            target="japanese/foo"
            asset=Path(root)/"glyphs"
            asset.write_bytes(b"test")
            m={"jobs":{"game/"+target:{},RUNTIME:{}},"target":{"game/"+target:sha(asset)}}
            verify(m,{target:asset})
            with self.assertRaisesRegex(ValueError,"Uncovered"):
                verify(m,{})
            asset.write_bytes(b"wrong")
            with self.assertRaisesRegex(ValueError,"differs"):
                verify(m,{target:asset})


if __name__=="__main__":
    unittest.main()
