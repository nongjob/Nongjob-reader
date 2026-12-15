#!/usr/bin/env python3
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from verify_xteink_family import verify_image, size_report

def image(chip, tag):
    data = bytearray(1_000_000)
    data[0] = 0xe9
    data[12:14] = chip.to_bytes(2, "little")
    data[100:100+len(tag)] = tag
    return bytes(data)

class FamilyTests(unittest.TestCase):
    def test_valid(self):
        for target, chip, tag in (("x3-x4",5,b"x4"),("x4c",9,b"x4c")):
            r = verify_image(image(chip,b"CROSSPOINT-BOARD-V1:"+tag+b";"),target)
            self.assertEqual(r["board_tag"],tag.decode())
            self.assertEqual(len(r["sha256"]),64)
    def test_wrong_board(self):
        for chip, tag in ((9,b"x4pro"), (9,b"sticky"), (5,b"x4"), (9,b"x4c;CROSSPOINT-BOARD-V1:x4pro")):
            with self.assertRaises(ValueError):
                verify_image(image(chip,b"CROSSPOINT-BOARD-V1:"+tag+b";"),"x4c")
        with self.assertRaises(ValueError):
            verify_image(image(5,b""),"x3-x4")
        with self.assertRaises(ValueError):
            verify_image(b"", "x3-x4")
    def test_report(self):
        line = "RAM: [=] 20% (used 100 bytes from 500 bytes)\nFlash: [=] 50% (used 1000 bytes from 2000 bytes)"
        self.assertEqual(size_report(line)["RAM"]["used"],100)
        with self.assertRaises(ValueError):
            size_report("RAM: no report")
if __name__ == "__main__":
    unittest.main()
