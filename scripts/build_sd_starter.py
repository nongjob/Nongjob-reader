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
BIBLE_MIRROR = "https://www.thaipope.org/modules/thai.epub"

def download(url, path, limit=64*1024*1024):
    path.parent.mkdir(parents=True, exist_ok=True)
    request = urllib.request.Request(url, headers={"User-Agent": "NongjobReader-SDStarter/1.0"})
    with urllib.request.urlopen(request, timeout=90) as response, path.open("wb") as out:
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

def add_bible(root, work):
    # Both are official publisher/translator download pages. Do not use
    # a third-party copy or substitute a different translation on failure.
    bible = root / "bible" / "full.epub"
    temp = work / "download.epub"
    for url in (BIBLE_URL, BIBLE_MIRROR):
        try:
            download(url, temp)
            with zipfile.ZipFile(temp) as z:
                if z.read("mimetype") != b"application/epub+zip" or "META-INF/container.xml" not in z.namelist() or z.testzip():
                    raise ValueError("Invalid EPUB")
            bible.parent.mkdir(parents=True, exist_ok=True)
            import shutil
            shutil.copyfile(temp, bible)
            (bible.parent / "SOURCE.txt").write_text(
                "Thai KJV Bible, copyright 2003 Philip Pope. Unmodified source EPUB: "+url+
                "\nDistribution terms: https://ebible.org/find/details.php?id=thaKJV (CC BY-NC-ND 4.0). Preserve source attribution and text.\n",
                encoding="utf-8")
            print("Bible acquired from", url)
            return
        except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
            print("Bible source unavailable:", url, type(error).__name__, str(error))
            temp.unlink(missing_ok=True)
    raise RuntimeError("Official Bible download unavailable; use the separate data pack and install the publisher EPUB manually")

def write_manifest(root):
    has_bible = (root/"bible"/"full.epub").is_file()
    (root/"INSTALL.txt").write_text(
        "Back up SD before copying. Merge folders, do not delete existing files.\n"
        "Select Sarabun or NotoSansThai in Settings > Reader.\n"
        + ("Thai KJV EPUB is included at bible/full.epub.\n" if has_bible else
           "Bible EPUB not included. Download from https://ebible.org/find/details.php?id=thaKJV or https://www.thaipope.org/tsoftware.html and copy as /bible/full.epub.\n")
        + "Bible old/new entries open the full EPUB fallback when separate files are absent.\n"
        "Choose the desired testament and chapter in its contents. Both entries share progress.\n"
        "Select English-Thai or Thai-English in Dictionary / Translate. Initial indexing may take time.\n"
        "This pack does not contain separate testaments, reading plans or a full verse search index.\n"
        "Keep all source and license files. Bible text must not be modified or sold.\n",
        encoding="utf-8")
    paths = sorted(p for p in root.rglob("*") if p.is_file() and p.name != "SHA256SUMS.txt")
    (root/"SHA256SUMS.txt").write_text("".join(hashlib.sha256(p.read_bytes()).hexdigest()+"  "+p.relative_to(root).as_posix()+"\n" for p in paths),encoding="utf-8")

def main():
    root = pathlib.Path(sys.argv[1])
    work = pathlib.Path(sys.argv[2])
    mode = sys.argv[3] if len(sys.argv) > 3 else "all"
    if mode not in ("all", "data-only", "add-bible"):
        raise ValueError("Invalid build mode")
    work.mkdir(parents=True, exist_ok=True)
    if mode != "add-bible":
        for file, name, src, dst in (("etlex.utf-8","English-Thai","e","t"),("telex.utf-8","Thai-English","t","e")):
            download(SOURCE+file, work/file)
            build_dictionary(work/file, root/"dictionaries"/name, name, src, dst)
        for file in ("LICENSE.txt","LICENSE-th.txt"):
            download(SOURCE+file, root/"dictionaries"/file)
        (root/"dictionaries"/"ACKNOWLEDGEMENT.txt").write_text(ACK+"\nSource: "+SOURCE+"\n",encoding="utf-8")
        write_manifest(root)
    if mode != "data-only":
        if not (root/"SHA256SUMS.txt").is_file():
            raise RuntimeError("Build data pack first")
        add_bible(root, work)
        write_manifest(root)

if __name__=="__main__":
    main()
