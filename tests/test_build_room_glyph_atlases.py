from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
from build_room_glyph_atlases import glyph_pixels,patch,tiles
from adt_codec import decode
from encode_adt import encode


class AtlasRecipeTest(unittest.TestCase):
    def test_glyph_changes_one_tile(self):
        h={"art":["00000000000000"]*14}
        h["art"][2]="00000004440000"
        b=glyph_pixels(h)
        stock=bytes(262144)
        self.assertEqual([i for i,(x,y) in enumerate(zip(tiles(stock),tiles(patch(stock,{17:b}))))
                          if x!=y],[17])
        h["art"][1]="6"*14
        with self.assertRaises(ValueError):
            glyph_pixels(h)

    def test_deterministic_adt(self):
        raw=bytes(range(256))*12+b"123123123"
        encoded=encode(raw,b"ABCD")
        self.assertEqual(decode(encoded),raw)
        self.assertEqual(encode(raw,b"ABCD"),encoded)


if __name__=="__main__":
    unittest.main()
