import struct
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from edit_kendo_caption import LINE, ORIGINAL, cell_lines, color, modify_caption


def room():
    start = 140
    payload = bytes(8) + ORIGINAL + b"\x00\xfe" + bytes(4)
    data = bytearray(start) + bytearray(payload)
    struct.pack_into("<I", data, 8 + 13 * 4, start)
    struct.pack_into("<HHH", data, start, 8, 8, 8 + len(ORIGINAL))
    return bytes(data)


class EditableCaptionTests(unittest.TestCase):
    def setUp(self):
        self.rdt = room()
        self.atlas = color(0) * 65536
        self.art = ["0"*14 for _ in range(14)]
        self.art[4] = "01234321000000"

    def test_same_recipe_is_bit_exact(self):
        self.assertEqual(modify_caption(self.rdt, self.atlas, LINE, {}),
                         (self.rdt, self.atlas, {}))

    def test_new_character_is_local_and_preserves_controls(self):
        out, atlas, mapping = modify_caption(self.rdt, self.atlas, "您是谁！", {"您": self.art})
        self.assertEqual(mapping, {"您": 0xA4})
        self.assertEqual(len(out), len(self.rdt))
        self.assertEqual(sum(a != b for a, b in zip(self.rdt, out)), 1)
        self.assertEqual(len(atlas), len(self.atlas))
        offsets = {where + j for where in cell_lines(0xA4) for j in range(56)}
        self.assertTrue(all(index in offsets for index, (a, b) in enumerate(zip(self.atlas, atlas))
                            if a != b))
        self.assertEqual(atlas[cell_lines(0xA4)[4]+4:cell_lines(0xA4)[4]+8], color(1))

    def test_rejects_malformed_or_blank_new_glyph(self):
        for art in (["0"*14]*14, ["9"*14]*14, ["0"*13]*14, []):
            with self.subTest(art=art), self.assertRaises(ValueError):
                modify_caption(self.rdt,self.atlas,"您是谁！",{"您":art})

    def test_rejects_corrupted_native_timing(self):
        other = self.rdt.replace(b"\xfe\x57", b"\xfe\x58")
        with self.assertRaises(ValueError):
            modify_caption(other,self.atlas,LINE,{})
