"""Synthetic format test; no third-party text bundled."""
import importlib.util
import pathlib
import struct
import tempfile
import unittest

spec = importlib.util.spec_from_file_location("starter", pathlib.Path(__file__).resolve().parents[1] / "scripts/build_sd_starter.py")
starter = importlib.util.module_from_spec(spec)
spec.loader.exec_module(starter)

class DictionaryTest(unittest.TestCase):
    def test_index_matches_data_and_merges_entries(self):
        with tempfile.TemporaryDirectory() as directory:
            root = pathlib.Path(directory)
            source = root / "source.xml"
            source.write_text("""<lexitron>
<Doc><esearch>Zoo</esearch><eentry>Zoo</eentry><tentry>สวนสัตว์</tentry></Doc>
<Doc><esearch>book</esearch><eentry>book1</eentry><tentry>หนังสือ</tentry></Doc>
<Doc><esearch>book</esearch><eentry>book2</eentry><tentry>จอง</tentry></Doc>
</lexitron>""", encoding="utf-8")
            starter.build_dictionary(source, root, "English-Thai", "e", "t", min_words=2)
            index = (root / "English-Thai.idx").read_bytes()
            data = (root / "English-Thai.dict").read_bytes()
            entries = {}
            pos = 0
            while pos < len(index):
                end = index.index(b"\0", pos)
                key = index[pos:end].decode()
                offset, size = struct.unpack(">II", index[end+1:end+9])
                self.assertLessEqual(offset+size, len(data))
                entries[key] = data[offset:offset+size].decode()
                pos = end+9
            self.assertEqual(list(entries), ["book", "Zoo"])
            self.assertEqual(entries["book"], "หนังสือ\n\nจอง")
            self.assertIn("wordcount=2", (root / "English-Thai.ifo").read_text())
            with self.assertRaises(ValueError):
                starter.build_dictionary(source, root, "too-small", "e", "t", min_words=3)

if __name__ == "__main__":
    unittest.main()
