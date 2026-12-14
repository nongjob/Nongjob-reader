#!/usr/bin/env python3
"""Build two offline Bible EPUBs from a user-supplied, licensed UTF-8 TSV.

Columns: testament (OT/NT), book, chapter, verse, Thai, English.
The input must be in reading order. No translation text is bundled.
"""
import argparse
import csv
import html
import hashlib
import pathlib
import zipfile
from collections import OrderedDict

def read_rows(path):
    books = {"OT": OrderedDict(), "NT": OrderedDict()}
    seen = set()
    with path.open(encoding="utf-8-sig", newline="") as f:
        for n, row in enumerate(csv.reader(f, delimiter="\t"), 1):
            if not row or not any(row):
                continue
            if n == 1 and row[0].lower() == "testament":
                continue
            if len(row) != 6:
                raise ValueError(f"Line {n}: expected 6 TSV fields")
            testament, book, chapter, verse, thai, english = (v.strip() for v in row)
            if testament not in books or not book or not (thai or english):
                raise ValueError(f"Line {n}: invalid testament/book/text")
            chapter, verse = int(chapter), int(verse)
            if chapter < 1 or verse < 1:
                raise ValueError(f"Line {n}: invalid chapter/verse")
            key = (testament, book, chapter, verse)
            if key in seen:
                raise ValueError(f"Line {n}: duplicate verse")
            seen.add(key)
            books[testament].setdefault(book, OrderedDict()).setdefault(chapter, []).append((verse, thai, english))
    return books

def plan_groups(books, days):
    """Partition canonical reading order into balanced daily verse counts.
    Never duplicate or omit a verse; short inputs use fewer nonempty days."""
    if days not in (30, 90, 365):
        raise ValueError("Unsupported plan length")
    rows = [(book, chapter, verse, thai, english)
            for testament in ("OT", "NT")
            for book, chapters in books[testament].items()
            for chapter, verses in chapters.items()
            for verse, thai, english in verses]
    count = min(days, len(rows))
    return [rows[i*len(rows)//count:(i+1)*len(rows)//count] for i in range(count)]

def build_epub(output, title, books, language, plan=None, source_note=""):
    e = html.escape
    chapters = []
    for book, entries in books.items():
        for chapter, verses in entries.items():
            filename = f"c{len(chapters)+1}.xhtml"
            chapters.append((filename, book, chapter, verses))
    if plan is not None:
        chapters = [(f"c{i}.xhtml", "Day / วันที่", i,
                     [(verse, thai, english, f"{book} {chapter}:{verse}")
                      for book, chapter, verse, thai, english in rows])
                    for i, rows in enumerate(plan, 1)]
    if not chapters:
        raise ValueError(f"No chapters for {title}")
    nav = []
    ncx = []
    manifest = []
    spine = []
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr("mimetype", "application/epub+zip", compress_type=zipfile.ZIP_STORED)
        z.writestr("META-INF/container.xml", '<?xml version="1.0"?><container version="1.0" xmlns="urn:oasis:names:tc:opendocument:xmlns:container"><rootfiles><rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/></rootfiles></container>')
        for i, (filename, book, chapter, verses) in enumerate(chapters, 1):
            label = f"{book} {chapter}"
            body = [f"<h1>{e(label)}</h1>"]
            if i == 1 and source_note:
                body.append(f"<p>{e(source_note)}</p>")
            for j, row in enumerate(verses, 1):
                verse, thai, english = row[:3]
                reference = row[3] if plan is not None else str(verse)
                anchor = j if plan is not None else verse
                primary = english if language == "en" else thai
                body.append(f'<p id="v{anchor}"><strong>{e(reference)}</strong> {e(primary)}</p>')
                if language == "both" and english:
                    body.append(f'<p xml:lang="en">{e(english)}</p>')
            z.writestr("OEBPS/"+filename, '<?xml version="1.0" encoding="UTF-8"?><html xmlns="http://www.w3.org/1999/xhtml"><head><title>'+e(label)+'</title></head><body>'+"".join(body)+"</body></html>")
            nav.append(f'<li><a href="{filename}">{e(label)}</a></li>')
            ncx.append(f'<navPoint id="n{i}" playOrder="{i}"><navLabel><text>{e(label)}</text></navLabel><content src="{filename}"/></navPoint>')
            manifest.append(f'<item id="c{i}" href="{filename}" media-type="application/xhtml+xml"/>')
            spine.append(f'<itemref idref="c{i}"/>')
        lang = "en" if language == "en" else "th"
        uid = "nongjob-bible-"+hashlib.sha256((title+"-"+language).encode()).hexdigest()[:24]
        z.writestr("OEBPS/nav.xhtml", '<?xml version="1.0" encoding="UTF-8"?><html xmlns="http://www.w3.org/1999/xhtml" xmlns:epub="http://www.idpf.org/2007/ops"><head><title>Contents</title></head><body><nav epub:type="toc"><ol>'+"".join(nav)+"</ol></nav></body></html>")
        z.writestr("OEBPS/toc.ncx", '<?xml version="1.0" encoding="UTF-8"?><ncx xmlns="http://www.daisy.org/z3986/2005/ncx/" version="2005-1"><head><meta name="dtb:uid" content="'+uid+'"/></head><docTitle><text>'+e(title)+'</text></docTitle><navMap>'+"".join(ncx)+"</navMap></ncx>")
        z.writestr("OEBPS/content.opf", '<?xml version="1.0" encoding="UTF-8"?><package xmlns="http://www.idpf.org/2007/opf" version="3.0" unique-identifier="uid"><metadata xmlns:dc="http://purl.org/dc/elements/1.1/"><dc:identifier id="uid">'+uid+'</dc:identifier><dc:title>'+e(title)+'</dc:title><dc:language>'+lang+'</dc:language><dc:rights>'+e(source_note)+'</dc:rights><meta property="dcterms:modified">2026-12-14T00:00:00Z</meta></metadata><manifest><item id="nav" href="nav.xhtml" media-type="application/xhtml+xml" properties="nav"/><item id="ncx" href="toc.ncx" media-type="application/x-dtbncx+xml"/>'+"".join(manifest)+'</manifest><spine toc="ncx">'+"".join(spine)+"</spine></package>")

def write_search_file(path, books):
    # Existing DailyVerseSource uses ref | Thai | English. Do not overwrite
    # the user's /bible.txt; this optional generated file is search-only.
    with path.open("w", encoding="utf-8", newline="\n") as output:
        for testament in ("OT","NT"):
            for book, chapters in books[testament].items():
                for chapter, verses in chapters.items():
                    for verse, thai, english in verses:
                        fields = [f"{book} {chapter}:{verse}", thai, english]
                        clean = [" ".join(field.split()).replace("|", "｜") for field in fields]
                        line = " | ".join(clean)
                        if len(line.encode("utf-8")) > 2560:
                            raise ValueError(f"Verse too long for device search: {fields[0]}")
                        output.write(line+"\n")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    parser.add_argument("--language", choices=("th","en","both"), default="both")
    parser.add_argument("--plans", action="store_true", help="Also generate independent 30/90/365-day EPUBs")
    args = parser.parse_args()
    books = read_rows(args.input)
    if not books["OT"] or not books["NT"]:
        parser.error("Input must contain both testaments")
    args.output.mkdir(parents=True, exist_ok=True)
    for key, title, filename in (("OT","Bible - Old Testament","old.epub"),("NT","Bible - New Testament","new.epub")):
        build_epub(args.output / filename, title, books[key], args.language)
    write_search_file(args.output / "verses.txt", books)
    if args.plans:
        for days in (30, 90, 365):
            groups = plan_groups(books, days)
            build_epub(args.output / f"plan{days}.epub", f"Bible - {days} Day Plan",
                       {}, args.language, plan=groups)

if __name__ == "__main__":
    main()
