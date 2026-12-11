from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from build_common_screens import picture,rectangles,word_at


class ScreenBuilderTest(unittest.TestCase):
    def test_split_plane_framebuffer_offsets(self):
        self.assertEqual([word_at(x,y) for x,y in ((255,0),(256,0),(256,1),(256,128))],
                         [510,131072,131328,131200])

    def test_rectangles_cannot_touch_unrelated_pixels(self):
        raw=bytearray(64+32768)
        struct.pack_into("<III",raw,0,16,8,44)
        struct.pack_into("<IHHHH",raw,52,32780,0,0,64,256)
        colors=[1,2,3,4,5]
        with patch("build_common_screens.rgba",return_value=(b"\0\0\0\xff"+bytes(12))):
            b=rectangles(raw,[(10,20,2,2,"甲",1,colors)])
            _,_,p=picture(b)
            self.assertEqual([i for i,v in enumerate(p) if v!=0],[20*256+10])
            with self.assertRaisesRegex(ValueError,"Overlapping"):
                rectangles(raw,[(10,20,2,2,"甲",1,colors)]*2)


if __name__=="__main__":
    unittest.main()
