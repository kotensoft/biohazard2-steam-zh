import struct
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
from audit_room_source_recovery import glyph_map, readable, recover, tokens


def room(l1, l2):
    b = bytearray(100)
    struct.pack_into("<I", b, 8+13*4, 100)
    return bytes(b)+struct.pack("<HH",4,4+len(l1))+l1+l2


class SourceAuditTest(unittest.TestCase):
    def test_truncated_and_control_grammar(self):
        self.assertIsNone(tokens(bytes.fromhex("fa02ef")))
        self.assertIsNone(tokens(bytes.fromhex("fa02ef06f1")))
        self.assertEqual(tokens(bytes.fromhex("fa02ef06fcf03bfe0008")),
                         ([(b"",b"\xfa\x02"),(b"\xef\x06",b"\xfc"),
                           (b"\xf0\x3b",b"\xfe\x00")], 10-1))

    def test_hold_unmapped_or_ambiguous(self):
        atlas = bytes(4*256*256)
        self.assertEqual(glyph_map(atlas,{bytes(784):{"门","问"}}),{})
        self.assertIsNone(readable(b"\xef\x01",{}))
        self.assertEqual(readable(bytes.fromhex("ef01f03b1a"),{1:"门",311:"拿"}),"门拿！")

    def test_scoped_recovery_and_hold_timing_changes(self):
        a=room(bytes.fromhex("fa029981fe00"),bytes.fromhex("fa0299fe00"))
        b=room(bytes.fromhex("fa02ef011afe00"),bytes.fromhex("fa02ef01fe51"))
        rows, counts = recover(a,b,{1:"门"},13)
        self.assertEqual(dict(counts),{"changed":2,"pixel_matched":1,"held_controls":1})
        self.assertEqual(rows[0]["zh_spans"],["","门！"])
        self.assertEqual(rows[0]["slot"],0)
        self.assertEqual(recover(a,b,{1:"门"},14),([],{}))


if __name__ == "__main__":
    unittest.main()
