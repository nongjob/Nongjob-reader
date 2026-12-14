import importlib.util
from pathlib import Path
import unittest
spec=importlib.util.spec_from_file_location("budget",Path(__file__).resolve().parents[1]/"scripts/check_x3_release_budget.py")
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def log(ram=68440,flash=5185501):
    return f"Flash: [ ] 4.5% (used 294580 bytes from 6553600 bytes)\nRAM: [==] 20.9% (used {ram} bytes from 327680 bytes)\nFlash: [========] 79.1% (used {flash} bytes from 6553600 bytes)\n"
class Budget(unittest.TestCase):
    def test_pass(self):self.assertEqual(m.verify(log())["Flash"]["used"],5185501)
    def test_fail(self):
        for s in ("",log().split("Flash: [========]")[0],log(ram=81921),log(flash=5570561),log().replace("327680","327681")):
            with self.assertRaises(ValueError):m.verify(s)
if __name__=="__main__":unittest.main()
