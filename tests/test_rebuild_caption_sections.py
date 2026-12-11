from copy import deepcopy
from pathlib import Path
import struct
import sys
import unittest

from test_audit_room_source_recovery import room

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
from audit_room_source_recovery import recover, slots
from rebuild_caption_sections import build_room, extract_room, witness_relocation


class CaptionSectionTest(unittest.TestCase):
    def setUp(self):
        self.original = room(bytes.fromhex("fa029981fe000000"), bytes.fromhex("fa0298fe0000140203"))
        self.target = room(bytes.fromhex("fa02ef01fe000000"), bytes.fromhex("fa02ef02fe0000140203"))
        # Keep sections fixed; second line's larger encoding uses old padding.
        self.target = self.target[:-4] + self.target[-3:]
        self.rows, _ = recover(self.original,self.target,{1:"门",2:"锁"},13)

    def test_exact_stock_round_trip_and_edit(self):
        recipe = extract_room(self.original,self.target,self.rows)
        self.assertIsNotNone(recipe)
        self.assertEqual(build_room(self.original,recipe),self.target)
        changed=deepcopy(recipe)
        changed["sections"]["13"]["text"]["0"][1]="锁"
        built=build_room(self.original,changed)
        self.assertEqual(slots(built,13)[0],bytes.fromhex("fa02ef02fe000000"))
        self.assertEqual(slots(built,13)[1],slots(self.target,13)[1])

    def test_refuses_incomplete_or_overflow_data(self):
        self.assertIsNone(extract_room(self.original,self.target,self.rows[:1]))
        recipe=extract_room(self.original,self.target,self.rows)
        recipe["sections"]["13"]["text"]["0"][1]="门"*20
        with self.assertRaisesRegex(ValueError,"capacity"):
            build_room(self.original,recipe)
        with self.assertRaisesRegex(ValueError,"Wrong stock"):
            build_room(self.original+b"\0",recipe)

    def test_native_expansion_updates_only_witnessed_words(self):
        old_caption=bytes.fromhex("0200fa0299fe0000")
        new_caption=bytes.fromhex("0200fa02ef011afe00000000")
        head=bytearray(100)
        struct.pack_into("<I",head,8+10*4,100)
        struct.pack_into("<I",head,8+13*4,108)
        struct.pack_into("<I",head,8+18*4,116)
        untouched=b"\x07\x08\x09\x0a"
        a=bytes(head)+struct.pack("<II",116,4)+old_caption+untouched
        struct.pack_into("<I",head,8+18*4,120)
        b=bytes(head)+struct.pack("<II",120,4)+new_caption+untouched
        self.assertEqual(witness_relocation(a,b),{"delta":4,"words":[100]})
        rows,_=recover(a,b,{1:"门"},13)
        recipe=extract_room(a,b,rows)
        self.assertEqual(build_room(a,recipe),b)
        self.assertIsNone(witness_relocation(a,b[:-1]+bytes(1)))
        with self.assertRaises(ValueError):
            bad=deepcopy(recipe)
            bad["relocation"]["words"]=[104]
            build_room(a,bad)


if __name__=="__main__":
    unittest.main()
