from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from build_cinematic_subtitles import FRAME,draw,sheets


class CinematicBuilderTest(unittest.TestCase):
    def test_frame_count(self):
        sample=bytes(FRAME)
        self.assertEqual(sheets(struct.pack("<I",1)+sample,False),((4,sample),))
        self.assertEqual([i for i,_ in sheets(sample*2,True)],[0,FRAME])
        with self.assertRaises(ValueError):
            sheets(struct.pack("<I",2)+sample,False)

    def test_only_timed_rows_are_painted(self):
        raw=bytearray(FRAME)
        struct.pack_into("<III",raw,0,16,8,44)
        struct.pack_into("<H",raw,22,24)
        struct.pack_into("<IHHHH",raw,52,32780,0,0,64,256)
        raw[64+150]=1
        alpha=bytearray(65536)
        alpha[300]=255
        with patch("build_cinematic_subtitles.alpha",return_value=alpha):
            self.assertEqual(draw(raw,["甲"]),raw)
            alpha[16*256+300]=255
            with self.assertRaisesRegex(ValueError,"timing rows"):
                draw(raw,["甲"])


if __name__=="__main__":
    unittest.main()
