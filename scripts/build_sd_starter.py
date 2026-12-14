#!/usr/bin/env python3
"""Build an SD starter pack from licensed upstream material, never user data."""
import collections
import hashlib
import pathlib
import struct
import sys
import urllib.request
import xml.etree.ElementTree as ET
import zipfile

SOURCE = "https://raw.githubusercontent.com/brianbv/lexitron-data/e6689b6ed69a41e9fe733b974a4a726ff7e5d4e7/"
ACK = "This product is created by the adaptation of LEXiTRON developed by NECTEC (http://www.nectec.or.th/)."
BIBLE_URL = "https://ebible.org/epub/thaKJV.epub"

def download(url, path, limit=64*1024*1024):
    path.parent.mkdir(parents=True, exist_ok=True)
    with urllib.request.urlopen(url, timeout=90) as response, path.open("wb") as out:
        size = 0
        while chunk := response.read(65536):
            size += len(chunk)
            if size > limit:
                raise ValueError("Source too large: " + url)
            out.write(chunk)
    if not size:
        raise ValueError("Empty source: " + url)

def build_dictionary(source, target, name, src, dst, min_words=10000):
    groups = collections.defaultdict(list)
    for _, node in ET.iterparse(source, events=("end",)):
        if node.tag != "Doc":
            continue
        def field(tag):
            item = node.find(tag)
            return "" if item is None else " ".join("".join(item.itertext()).split())
        word = field(src+"search") or field(src+"entry")
        # Some source records use numbered headwords. Keep the search term if present.
        meaning = field(dst+"entry")
        if word and meaning and "\x00" not in word and len(word.encode()) < 256:
            parts = [field(src+"cat"), meaning]
            if src == "t":
                parts.extend([field("tdef"), field("tsample")])
            entry = "\n".join(x for x in parts if x)
            if entry not in groups[word]:
                groups[word].append(entry)
        node.clear()
    if len(groups) < min_words:
        raise ValueError(f"Unexpectedly small dictionary: {len(groups)}")
    target.mkdir(parents=True, exist_ok=True)
    base = target / name
    # StarDict ASCII-case-insensitive order, then byte order.
    keys = sorted(groups, key=lambda w: (w.encode().lower(), w.encode()))
    offset = 0
    with base.with_suffix(".idx").open("wb") as idx, base.with_suffix(".dict").open("wb") as data:
        for word in keys:
            blob = "\n\n".join(groups[word]).encode()
            if len(blob)>65535:
                raise ValueError("Definition exceeds reader limit: " + word)
            idx.write(word.encode()+b"\0"+struct.pack(">II", offset, len(blob)))
            data.write(blob)
            offset += len(blob)
    idx_size = base.with_suffix(".idx").stat().st_size
    base.with_suffix(".ifo").write_text(
        "StarDict's dict ifo file\nversion=2.4.2\nwordcount="+str(len(keys))+
        "\nidxfilesize="+str(idx_size)+"\nbookname="+name+
        "\nsametypesequence=m\ndescription="+ACK+"\n", encoding="utf-8")
    print(name, len(keys), "headwords")

def main():
    root = pathlib.Path(sys.argv[1])
    work = pathlib.Path(sys.argv[2])
    work.mkdir(parents=True, exist_ok=True)
    bible = root/"bible"/"full.epub"
    download(BIBLE_URL, bible)
    with zipfile.ZipFile(bible) as z:
        assert z.read("mimetype") == b"application/epub+zip"
        assert "META-INF/container.xml" in z.namelist()
        assert z.testzip() is None
    for file, name, src, dst in (("etlex.utf-8","English-Thai","e","t"),("telex.utf-8","Thai-English","t","e")):
        download(SOURCE+file, work/file)
        build_dictionary(work/file, root/"dictionaries"/name, name, src, dst)
    for file in ("LICENSE.txt","LICENSE-th.txt"):
        download(SOURCE+file, root/"dictionaries"/file)
    (root/"dictionaries"/"ACKNOWLEDGEMENT.txt").write_text(ACK+"\nSource: "+SOURCE+"\n",encoding="utf-8")
    (root/"bible"/"SOURCE.txt").write_text("Thai KJV Bible, copyright 2003 Philip Pope, CC BY-NC-ND 4.0. Unmodified source EPUB: "+BIBLE_URL+"\n",encoding="utf-8")
    (root/"INSTALL.txt").write_text(
        "Back up SD before copying. Merge folders, do not delete existing files.\n"
        "Select Sarabun or NotoSansThai in Settings > Reader.\n"
        "Bible old/new entries open the full EPUB fallback when separate files are absent.\n"
        "Choose the desired testament and chapter in its contents. Both entries share progress.\n"
        "Select English-Thai or Thai-English in Dictionary / Translate. Initial indexing may take time.\n"
        "This pack does not contain separate testaments, reading plans or a full verse search index.\n"
        "Keep all source and license files. Bible text must not be modified or sold.\n",
        encoding="utf-8")
    paths = sorted(p for p in root.rglob("*") if p.is_file() and p.name != "SHA256SUMS.txt")
    (root/"SHA256SUMS.txt").write_text("".join(hashlib.sha256(p.read_bytes()).hexdigest()+"  "+p.relative_to(root).as_posix()+"\n" for p in paths),encoding="utf-8")
if __name__=="__main__":
    main()
