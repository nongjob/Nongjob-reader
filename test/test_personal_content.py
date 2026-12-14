import importlib.util
from pathlib import Path
import tempfile
import unittest
import hashlib
import datetime as dt
import calendar

spec=importlib.util.spec_from_file_location("personal",Path(__file__).resolve().parents[1]/"scripts/build_personal_content.py")
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class PersonalTests(unittest.TestCase):
    def test_offline_build(self):
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)/"pack";m.build(out)
            for name,count in [("tarot",78),("mindfulness",12),("custom",1)]:
                index=(out/"content"/name/"index.txt").read_text().splitlines()
                self.assertEqual(index[0],"NJCONTENT1");self.assertEqual(len(index)-1,count)
                self.assertEqual(sorted(index[1:]),index[1:])
                self.assertEqual(len(list((out/"content"/name/"text").glob("*.txt"))),count)
            for line in (out/"SHA256SUMS.txt").read_text().splitlines():
                digest,path=line.split("  ",1);self.assertEqual(digest,hashlib.sha256((out/path).read_bytes()).hexdigest())
            self.assertFalse((out/"content"/"quran").exists())
            self.assertEqual(len(list((out/"calendar/th").glob("*.txt"))),25)
            self.assertIn("15|W|6|1|0",(out/"calendar/th/2026-12.txt").read_text())
            self.assertIn("29|W|15|88|1",(out/"calendar/th/2026-07.txt").read_text())
    def test_bad_input(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):m.write_pack(Path(tmp),"bad",[("../escape","Bad","Text")],"source")
            with self.assertRaises(ValueError):m.write_pack(Path(tmp),"bad",[("id","Bad","x"*4097)],"source")
            with self.assertRaises(ValueError):m.write_pack(Path(tmp),"bad",[("id","Bad","x\x01y")],"source")
            with self.assertRaises(ValueError):m.write_pack(Path(tmp),"bad",[("id","Bad\tlabel","text")],"source")
            with self.assertRaises(ValueError):m.write_pack(Path(tmp),"bad",[("id","Bad","a"),("id","Other","b")],"source")
    def test_bilara(self):
        items=m.bilara_items({"mn1:1.1":"ทดสอบ","mn1:1.2":"text"},"mn1")
        self.assertIn("ทดสอบ",items[0][2]);self.assertIn("mn1:1.2",items[0][2])
    def test_lunar_validation(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);csv=root/"data.csv"
            csv.write_text("date,phase,day,month,holy\n2026-02-01,W,1,3,0\n")
            with self.assertRaises(ValueError):m.lunar_import(root,csv,"synthetic test only")
            csv.write_text("date,phase,day,month,holy\n"+"".join(f"2026-02-{d:02d},W,1,3,0\n" for d in range(1,29)))
            m.lunar_import(root,csv,"synthetic test only")
            self.assertEqual(len((root/"calendar/th/2026-02.txt").read_text().splitlines()),28)
    def test_quran_requires_notice_and_full_corpus(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);src=root/"source.txt";src.write_text("1|1|text\n")
            with self.assertRaises(ValueError):m.quran_import(root,src)
            src.write_text("# Tanzil Copyright Attribution\n1|1|text\n")
            with self.assertRaises(ValueError):m.quran_import(root,src)
if __name__=="__main__":unittest.main()
