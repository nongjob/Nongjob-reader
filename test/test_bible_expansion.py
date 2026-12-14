import pathlib
import sys
import tempfile
import unittest
import zipfile
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"scripts"))
from build_bible_expansion import parse_vpl, make_pack

class ExpansionTest(unittest.TestCase):
    def test_exact_text_and_indices(self):
        th = parse_vpl("Gen 1:1 ไทย​!\nGen 1:3 อีกข้อ.\nJoh 3:16 ไทย?\n")
        en = parse_vpl("GEN 1:1 English.\nGEN 1:3 More.\nJHN 3:16 English?\n")
        self.assertEqual(th[("GEN",1,1)],"ไทย​!")
        with tempfile.TemporaryDirectory() as d:
            root=pathlib.Path(d)
            make_pack(root,th,en,require_complete=False)
            out=root/"bible"/"kjv-v1"
            self.assertEqual((out/"nav"/"GEN.txt").read_text(),"1|0|1,3\n")
            self.assertEqual((out/"nav"/"JHN.txt").read_text(),"3|0|16\n")
            self.assertEqual((out/"text"/"GEN"/"1.txt").read_text(),"1 | ไทย​! | English.\n3 | อีกข้อ. | More.\n")
            self.assertEqual((out/"text"/"JHN"/"3.txt").read_text(),"16 | ไทย? | English?\n")
            with zipfile.ZipFile(out/"old.epub") as z:
                data=z.read("OEBPS/c1.xhtml").decode()
                self.assertIn('id="v3"',data)
                self.assertIn("ไทย​!",data)
                self.assertIn("Philip Pope",data)
            self.assertIn("ไทย​!",(out/"verses.txt").read_text())
    def test_duplicate(self):
        with self.assertRaises(ValueError):
            parse_vpl("GEN 1:1 A\nGen 1:1 B")
if __name__=="__main__":
    unittest.main()
