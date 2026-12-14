#!/usr/bin/env python3
"""Build a separate KJV Bible add-on from the publisher's VPL text.
Thai scripture text and punctuation are retained exactly as exported.
WEB English is paired by reference, not presented as a new translation.
"""
import argparse
import collections
import hashlib
import pathlib
import re
import zipfile
from build_bible_epub import build_epub, plan_groups

CODES = ("GEN EXO LEV NUM DEU JOS JDG RUT 1SA 2SA 1KI 2KI 1CH 2CH EZR NEH EST JOB PSA PRO ECC SNG "
         "ISA JER LAM EZK DAN HOS JOL AMO OBA JON MIC NAM HAB ZEP HAG ZEC MAL MAT MRK LUK JHN ACT ROM "
         "1CO 2CO GAL EPH PHP COL 1TH 2TH 1TI 2TI TIT PHM HEB JAS 1PE 2PE 1JN 2JN 3JN JUD REV").split()
NAMES = ("ปฐมกาล|อพยพ|เลวีนิติ|กันดารวิถี|เฉลยธรรมบัญญัติ|โยชูวา|ผู้วินิจฉัย|นางรูธ|"
         "1 ซามูเอล|2 ซามูเอล|1 พงศ์กษัตริย์|2 พงศ์กษัตริย์|1 พงศาวดาร|2 พงศาวดาร|เอสรา|เนหะมีย์|"
         "เอสเธอร์|โยบ|สดุดี|สุภาษิต|ปัญญาจารย์|เพลงซาโลมอน|อิสยาห์|เยเรมีย์|เพลงคร่ำครวญ|เอเสเคียล|"
         "ดาเนียล|โฮเชยา|โยเอล|อาโมส|โอบาดีห์|โยนาห์|มีคาห์|นาฮูม|ฮาบากุก|เศฟันยาห์|ฮักกัย|เศคาริยาห์|"
         "มาลาคี|มัทธิว|มาระโก|ลูกา|ยอห์น|กิจการ|โรม|1 โครินธ์|2 โครินธ์|กาลาเทีย|เอเฟซัส|ฟีลิปปี|"
         "โคโลสี|1 เธสะโลนิกา|2 เธสะโลนิกา|1 ทิโมธี|2 ทิโมธี|ทิตัส|ฟีเลโมน|ฮีบรู|ยากอบ|"
         "1 เปโตร|2 เปโตร|1 ยอห์น|2 ยอห์น|3 ยอห์น|ยูดา|วิวรณ์").split("|")
assert len(CODES) == len(NAMES) == 66
NAMES = dict(zip(CODES, NAMES))
ALIASES = dict(zip(
    "SOL SOS EZE JOE NAH MAR JOH PHI JAM 1JO 2JO 3JO 1SM 2SM 1KG 2KG 1CR 2CR 1TS 2TS 1TM 2TM 1PT 2PT".split(),
    "SNG SNG EZK JOL NAM MRK JHN PHP JAS 1JN 2JN 3JN 1SA 2SA 1KI 2KI 1CH 2CH 1TH 2TH 1TI 2TI 1PE 2PE".split()))
SOURCE = ("Thai KJV Bible, copyright 2003 Philip Pope, CC BY-NC-ND 4.0. "
          "https://ebible.org/thaKJV/copyright.htm . Non-commercial redistribution only; "
          "scripture words and punctuation unchanged. English: World English Bible (public domain), "
          "https://ebible.org/find/details.php?id=engwebp . Two separately identified translations.")
REF = re.compile(r"^\s*([1-3]?[A-Za-z]{2,3})\s+(\d+):(\d+)[ \t]+(.+)$")

def parse_vpl(text):
    records = {}
    for line in text.splitlines():
        m = REF.match(line)
        if not m:
            continue
        code, ch, vs, value = m.groups()
        code = ALIASES.get(code.upper(), code.upper())
        if code not in NAMES:
            continue
        key = code, int(ch), int(vs)
        if key in records or not (1 <= key[1] <= 150 and 1 <= key[2] <= 300) or not value.strip():
            raise ValueError(f"Duplicate or invalid verse: {key}")
        records[key] = value
    return records

def read_archive(path):
    best = {}
    with zipfile.ZipFile(path) as z:
        if z.testzip():
            raise ValueError(f"Damaged archive {path}")
        for item in z.infolist():
            if item.is_dir() or item.file_size > 80_000_000 or not item.filename.lower().endswith((".txt", ".vpl")):
                continue
            try:
                rows = parse_vpl(z.read(item).decode("utf-8-sig"))
            except (UnicodeError, ValueError):
                continue
            if len(rows) > len(best):
                best = rows
    if len(best) < 30000 or {k[0] for k in best} != set(CODES):
        raise ValueError(f"Expected a complete 66-book VPL export, found {len(best)} records")
    return best

def make_pack(root, thai, english, require_complete=True):
    if require_complete and (len(thai)<30000 or {k[0] for k in thai}!=set(CODES)):
        raise ValueError("Incomplete Thai input")
    bible = root / "bible"
    out = bible / "kjv-v1"
    nav = out / "nav"
    nav.mkdir(parents=True, exist_ok=False)
    books = {"OT": collections.OrderedDict(), "NT": collections.OrderedDict()}
    book_lines, search, daily = [], [], []
    offsets = {"OT": 0, "NT": 0}
    unmatched = 0
    for n, code in enumerate(CODES):
        testament = "OT" if n<39 else "NT"
        title = NAMES[code] + " (" + code + ")"
        chapters = collections.OrderedDict()
        for key in sorted(k for k in thai if k[0]==code):
            _, ch, verse = key
            th, en = thai[key], english.get(key, "")
            if not en:
                unmatched += 1
            chapters.setdefault(ch, []).append((verse, th, en))
            ref = f"{title} {ch}:{verse}"
            line = f"{ref} | {th} | {en}"
            if "|" in th or "|" in en or len(line.encode("utf-8"))>2560:
                raise ValueError(f"Unrepresentable verse for exact search: {ref}")
            search.append(line)
            if en and len(line.encode("utf-8"))<850 and (code in ("PSA","PRO") or testament=="NT"):
                daily.append(line)
        if not chapters:
            continue
        books[testament][title] = chapters
        book_lines.append(f"{testament}|{code}|{title}")
        rows = []
        for ch, verses in chapters.items():
            native = out / "text" / code / f"{ch}.txt"
            native.parent.mkdir(parents=True, exist_ok=True)
            native.write_text("".join(f"{v} | {th} | {en}\n" for v, th, en in verses), encoding="utf-8")
            rows.append(f"{ch}|{offsets[testament]}|" + ",".join(str(v[0]) for v in verses))
            offsets[testament] += 1
        (nav / (code+".txt")).write_text("\n".join(rows)+"\n", encoding="utf-8")
    (nav/"books.txt").write_text("NJBIBLE1\n"+"\n".join(book_lines)+"\n", encoding="utf-8")
    for testament, name in (("OT","old"),("NT","new")):
        build_epub(out/(name+".epub"), "Thai KJV + WEB - "+testament, books[testament], "both", source_note=SOURCE)
    for days in (30,90,365):
        groups = plan_groups(books, days)
        if require_complete and len(groups)!=days:
            raise ValueError("Insufficient plan coverage")
        build_epub(out/f"plan{days}.epub", f"Thai KJV + WEB - {days} day plan", {}, "both", plan=groups, source_note=SOURCE)
    (out/"verses.txt").write_text("# "+SOURCE+"\n"+"\n".join(search)+"\n", encoding="utf-8")
    if require_complete and len(daily)<365:
        raise ValueError("Too few daily candidates")
    count = min(365,len(daily))
    (out/"daily.txt").write_text("# "+SOURCE+"\n"+"\n".join(daily[i*len(daily)//count] for i in range(count))+"\n", encoding="utf-8")
    report = f"Thai verses {len(thai)}, unmatched English references {unmatched}, search records {len(search)}, books {len(book_lines)}, OT chapters {offsets['OT']}, NT chapters {offsets['NT']}, daily selection {count}."
    (out/"SOURCE.txt").write_text(SOURCE+"\n"+report+"\n",encoding="utf-8")
    for epub in out.glob("*.epub"):
        with zipfile.ZipFile(epub) as z:
            if z.testzip() or z.read("mimetype")!=b"application/epub+zip":
                raise ValueError(f"Damaged output {epub}")
    (root/"INSTALL-BIBLE.txt").write_text(
        "Merge the bible folder into your SD root. Keep the original Starter Pack and your files. "
        "The new kjv-v1 folder is separate; do not replace older EPUBs. "
        "New firmware reads native chapter TXT files under kjv-v1/text; retain nav and SOURCE.txt. "
        "Existing /bible.txt and /bible/verses.txt take precedence. "
        "The Bible daily selection is a sample, not a devotional commentary. "
        "Both texts retain source attribution. Non-commercial use only.\n"+report+"\n",encoding="utf-8")
    with (root/"SHA256SUMS.txt").open("w",encoding="utf-8") as f:
        for file in sorted(root.rglob("*")):
            if file.is_file() and file.name!="SHA256SUMS.txt":
                f.write(hashlib.sha256(file.read_bytes()).hexdigest()+"  "+file.relative_to(root).as_posix()+"\n")
    print(report)

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("thai",type=pathlib.Path)
    p.add_argument("english",type=pathlib.Path)
    p.add_argument("output",type=pathlib.Path)
    args=p.parse_args()
    make_pack(args.output,read_archive(args.thai),read_archive(args.english))
