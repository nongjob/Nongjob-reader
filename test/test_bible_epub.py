import importlib.util
import pathlib
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("build_bible_epub", ROOT / "scripts/build_bible_epub.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

class BibleEpubTest(unittest.TestCase):
    def test_epub_chapters_and_escaping(self):
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d)
            source = p / "bible.tsv"
            source.write_text("OT\tBook & One\t1\t1\tข้อความ <ไทย>\tEnglish & text\nOT\tBook & One\t2\t1\tบทสอง\tSecond\nNT\tBook Two\t1\t1\tทดสอบ\tTest\n", encoding="utf-8")
            books = module.read_rows(source)
            target = p / "old.epub"
            module.build_epub(target, "Bible - Old Testament", books["OT"], "both")
            with zipfile.ZipFile(target) as z:
                self.assertEqual(z.namelist()[0], "mimetype")
                self.assertEqual(z.getinfo("mimetype").compress_type, zipfile.ZIP_STORED)
                self.assertEqual(z.read("mimetype"), b"application/epub+zip")
                for name in z.namelist()[1:]:
                    ET.fromstring(z.read(name))
                self.assertIn("ข้อความ <ไทย>", "".join(ET.fromstring(z.read("OEBPS/c1.xhtml")).itertext()))
                self.assertIn("English & text", "".join(ET.fromstring(z.read("OEBPS/c1.xhtml")).itertext()))
                self.assertIn("OEBPS/c2.xhtml", z.namelist())

    def test_plan_partitions_and_anchors(self):
        books = {"OT": {"Genesis": {1: [(i, "ไทย", "English") for i in range(1, 41)]}},
                 "NT": {"John": {1: [(i, "ไทย", "English") for i in range(1, 41)]}}}
        groups = module.plan_groups(books, 30)
        self.assertEqual(len(groups), 30)
        self.assertEqual(sum(map(len, groups)), 80)
        self.assertEqual(len({(r[0],r[1],r[2]) for g in groups for r in g}), 80)
        self.assertLessEqual(max(map(len,groups))-min(map(len,groups)),1)
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d) / "plan30.epub"
            module.build_epub(p, "Bible - 30 Day Plan", {}, "both", plan=groups)
            with zipfile.ZipFile(p) as z:
                self.assertIn("OEBPS/c30.xhtml", z.namelist())
                self.assertNotIn("OEBPS/c31.xhtml", z.namelist())
                for name in z.namelist()[1:]:
                    ET.fromstring(z.read(name))
                self.assertIn("Genesis 1:1", z.read("OEBPS/c1.xhtml").decode())

    def test_search_export(self):
        books = {"OT":{"Book":{1:[(1,"ไทย","Test | text")]}}, "NT":{}}
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d)/"verses.txt"
            module.write_search_file(p,books)
            self.assertEqual(p.read_text(encoding="utf-8"),"Book 1:1 | ไทย | Test ｜ text\n")

    def test_duplicate_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            p = pathlib.Path(d) / "input.tsv"
            p.write_text("OT\tBook\t1\t1\tไทย\tEnglish\n"*2, encoding="utf-8")
            with self.assertRaises(ValueError):
                module.read_rows(p)

if __name__ == "__main__":
    unittest.main()
