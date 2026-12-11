from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from build_document_pages import pack,split,tim4


class DocumentBuilderTest(unittest.TestCase):
    def test_exact_page_boundaries(self):
        parts=[b"abcd",b"ef",b"xyz"]
        self.assertEqual(split(pack(parts)),parts)
        broken=bytearray(pack(parts))
        struct.pack_into("<I",broken,8,4)
        with self.assertRaises(ValueError):
            split(broken)
        with self.assertRaises(ValueError):
            split(pack(parts)+b"extra")

    def test_texture_size_and_color_unpacking(self):
        data=bytearray(64+32768)
        struct.pack_into("<III",data,0,16,8,44)
        struct.pack_into("<HH",data,16,16,1)
        struct.pack_into("<H",data,22,31)
        struct.pack_into("<IHHHH",data,52,12+32768,0,0,64,256)
        data[64]=0x01
        start,palette,indices=tim4(data)
        self.assertEqual(start,64)
        self.assertEqual(palette[1],(255,0,0))
        self.assertEqual(indices[:2],[1,0])
        with self.assertRaises(ValueError):
            tim4(data[:-1])


if __name__=="__main__":
    unittest.main()
