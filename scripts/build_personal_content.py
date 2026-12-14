#!/usr/bin/env python3
"""Build validated offline Personal Edition packs. No font files or executable plugins."""
import argparse
import calendar
import csv
import datetime as dt
import hashlib
import json
from pathlib import Path
import re
import urllib.request

MAX_TEXT=4096
MAX_INDEX=32768
MAX_ENTRIES=512
SC_COMMIT="0955fb8133bcc883ae21768d152806f7b062fd02"
SC_BASE=f"https://raw.githubusercontent.com/suttacentral/bilara-data/{SC_COMMIT}/"
SC_FILES=[
    "translation/th/dhiranandi/sutta/an/an3/an3.36_translation-th-dhiranandi.json",
    "translation/th/dhiranandi/sutta/mn/mn26_translation-th-dhiranandi.json",
]
MAJOR=[
    ("The Fool","ผู้เริ่มต้น","ความเปิดกว้างและการเริ่มต้น","Openness and beginnings"),
    ("The Magician","นักมายากล","ใช้ทักษะและสิ่งที่มี","Use the resources you have"),
    ("The High Priestess","มหาปุโรหิตหญิง","การฟังและไตร่ตรอง","Listen and reflect"),
    ("The Empress","จักรพรรดินี","การดูแลและสร้างสรรค์","Care and creativity"),
    ("The Emperor","จักรพรรดิ","ขอบเขตและโครงสร้าง","Boundaries and structure"),
    ("The Hierophant","มหาปุโรหิต","การเรียนรู้และประเพณี","Learning and tradition"),
    ("The Lovers","คู่รัก","คุณค่าและการเลือก","Values and choice"),
    ("The Chariot","รถศึก","ทิศทางและความตั้งใจ","Direction and resolve"),
    ("Strength","พลัง","ความกล้าหาญอย่างอ่อนโยน","Gentle courage"),
    ("The Hermit","ฤๅษี","เวลาอยู่กับตนเอง","Time for solitude"),
    ("Wheel of Fortune","วงล้อ","การเปลี่ยนแปลง","Change and cycles"),
    ("Justice","ความยุติธรรม","ความรับผิดชอบและความสมดุล","Responsibility and balance"),
    ("The Hanged Man","ผู้ห้อยตัว","มองจากมุมใหม่","A different perspective"),
    ("Death","ความเปลี่ยนผ่าน","ปล่อยสิ่งที่สิ้นสุด ไม่ใช่คำทำนายความตาย","Letting go, not a prediction of death"),
    ("Temperance","ความพอดี","ความสมดุลและความอดทน","Balance and patience"),
    ("The Devil","พันธนาการ","สังเกตความเคยชินที่จำกัดตน","Notice limiting habits"),
    ("The Tower","หอคอย","ทบทวนสิ่งที่ไม่มั่นคง","Reconsider unstable assumptions"),
    ("The Star","ดวงดาว","ความหวังและการฟื้นตัว","Hope and renewal"),
    ("The Moon","ดวงจันทร์","ยอมรับความไม่แน่นอน","Accept uncertainty"),
    ("The Sun","ดวงอาทิตย์","ความชัดเจนและความสุข","Clarity and joy"),
    ("Judgement","การตื่นรู้","ทบทวนและเริ่มใหม่","Review and begin again"),
    ("The World","โลก","ความสำเร็จและการเชื่อมโยง","Completion and connection"),
]
SUITS=[
    ("Wands","ไม้เท้า","แรงบันดาลใจและการลงมือทำ","Energy and action"),
    ("Cups","ถ้วย","อารมณ์และความสัมพันธ์","Feelings and relationships"),
    ("Swords","ดาบ","ความคิดและการสื่อสาร","Thought and communication"),
    ("Pentacles","เหรียญ","ทรัพยากรและชีวิตประจำวัน","Resources and practical life"),
]
RANKS=[
    ("Ace","หนึ่ง","เริ่มต้น","A beginning"),("Two","สอง","ทางเลือก","Choice"),
    ("Three","สาม","ร่วมมือและเติบโต","Collaboration and growth"),("Four","สี่","รากฐาน","Foundation"),
    ("Five","ห้า","รับมือความท้าทาย","Working through challenges"),("Six","หก","ปรับสมดุล","Restoring balance"),
    ("Seven","เจ็ด","ทบทวนและประเมิน","Review and assess"),("Eight","แปด","ความพยายาม","Effort"),
    ("Nine","เก้า","ความเข้าใจตนเอง","Self-understanding"),("Ten","สิบ","ครบวงจร","Completion"),
    ("Page","มหาดเล็ก","เรียนรู้","Learning"),("Knight","อัศวิน","ลงมืออย่างมีจุดหมาย","Purposeful action"),
    ("Queen","ราชินี","ดูแลและเข้าใจ","Care and understanding"),("King","ราชา","รับผิดชอบและนำทาง","Responsible leadership"),
]
REFLECTIONS=[
    ("Small steps","วันนี้ทำสิ่งเล็ก ๆ ที่มีความหมายสักอย่าง"),
    ("Rest","ให้เวลาตัวเองพักโดยไม่ต้องรู้สึกผิด"),
    ("Attention","ลองสังเกตสิ่งรอบตัวโดยไม่รีบตัดสิน"),
    ("Kindness","เลือกพูดกับตัวเองอย่างอ่อนโยน"),
    ("Gratitude","นึกถึงเรื่องหนึ่งที่ทำให้วันนี้มีความหมาย"),
    ("Boundaries","เลือกสิ่งที่จำเป็นและวางสิ่งที่ไม่จำเป็นลง"),
    ("Patience","ทำสิ่งที่ทำได้ในจังหวะของตัวเอง"),
    ("Curiosity","ตั้งคำถามด้วยความสนใจแทนการรีบหาคำตอบ"),
    ("Connection","ส่งข้อความดี ๆ ให้คนที่คุณนึกถึง"),
    ("Stillness","พักจากหน้าจอสักครู่และสังเกตลมหายใจ"),
    ("Reflection","วันนี้มีอะไรที่อยากเรียนรู้จากประสบการณ์"),
    ("Enough","ไม่จำเป็นต้องทำทุกอย่างให้เสร็จในวันเดียว"),
]
def check_text(s):
    if not isinstance(s,str) or not s.strip() or any((ord(ch)<32 and ch not in "\t\n\r") or 127<=ord(ch)<=159 for ch in s) or len(s.encode("utf-8"))>MAX_TEXT:
        raise ValueError("Invalid or oversized content")
    return s

def write_pack(root,name,items,source):
    if not items or len(items)>MAX_ENTRIES: raise ValueError("Invalid pack count")
    base=root/"content"/name
    if base.exists(): raise ValueError(f"Refusing to overwrite {base}")
    lines=["NJCONTENT1"]; seen=set()
    for ident,label,text in sorted(items):
        if not re.fullmatch(r"[a-z0-9_-]{1,32}",ident) or ident in seen:
            raise ValueError("Invalid or duplicate content ID")
        if not label or "|" in label or "\n" in label or "\r" in label or any(ord(ch)<32 or 127<=ord(ch)<=159 for ch in label) or len(label.encode("utf-8"))>160:
            raise ValueError("Invalid label")
        check_text(text);seen.add(ident);lines.append(f"{ident}|{label}")
    index="\n".join(lines)+"\n"
    if len(index.encode("utf-8"))>MAX_INDEX: raise ValueError("Index exceeds device limit")
    (base/"text").mkdir(parents=True)
    for ident,label,text in items:
        (base/"text"/f"{ident}.txt").write_bytes(text.encode("utf-8"))
    (base/"index.txt").write_text(index,encoding="utf-8")
    (base/"SOURCE.txt").write_text(source,encoding="utf-8")
    return len(items)

def tarot():
    cards=[]
    for n,(en,th,meaning,meaning_en) in enumerate(MAJOR):
        cards.append((f"card-{n:02d}",f"{en} / {th}",f"{meaning}\n\n{meaning_en}\n\nวันนี้มีเรื่องใดที่อยากทบทวนด้วยมุมมองนี้?\nWhat might this theme invite you to reflect on?"))
    for suit,(en,th,theme,theme_en) in enumerate(SUITS):
        for i,(rank,rth,rtheme,r_en) in enumerate(RANKS):
            n=22+suit*14+i
            cards.append((f"card-{n:02d}",f"{rank} of {en} / {rth}{th}",f"{theme} : {rtheme}\n\n{theme_en}: {r_en}\n\nใช้เป็นคำถามเพื่อทบทวนชีวิต ไม่ใช่การทำนายเหตุการณ์"))
    return cards

def split_records(records,limit=MAX_TEXT):
    """Preserve source record strings intact; never split inside a verse or segment."""
    groups=[]; current=[]; size=0
    for ref,text in records:
        check_text(text)
        row=f"{ref}\n{text}\n\n"
        n=len(row.encode("utf-8"))
        if n>limit: raise ValueError(f"Source record exceeds safe text cap: {ref}")
        if size+n>limit:
            groups.append(current);current=[];size=0
        current.append((ref,row));size+=n
    if current: groups.append(current)
    return groups

def bilara_items(doc,tag):
    if not isinstance(doc,dict) or not doc: raise ValueError("Invalid Bilara JSON")
    records=[]
    for ref,text in doc.items():
        if not isinstance(ref,str) or not isinstance(text,str): raise ValueError("Invalid Bilara segment")
        if text.strip(): records.append((ref,text))
    result=[]
    for i,g in enumerate(split_records(records,3500)):
        result.append((f"{tag}-{i+1:03d}",f"{tag.upper()} • {i+1}", "".join(row for _,row in g)))
    return result

def fetch_sc(path):
    with urllib.request.urlopen(SC_BASE+path,timeout=45) as response:
        raw=response.read(2_000_001)
    if len(raw)>2_000_000: raise ValueError("SuttaCentral input too large")
    return raw

def sutta_sample(root):
    license_text=fetch_sc("LICENSE.md").decode("utf-8")
    if "CC0" not in license_text: raise ValueError("Cannot verify Bilara licence")
    items=[]
    for path in SC_FILES:
        tag=path.split("/")[-1].split("_")[0].replace(".","-")
        items.extend(bilara_items(json.loads(fetch_sc(path)),tag))
    source=("Selected Thai discourses translated by Dhiranandi, SuttaCentral Bilara Data. "
            "Not the complete Tipitaka. Source segments preserved, with reference labels added.\n"
            f"Revision: {SC_COMMIT}\n"+"\n".join(SC_BASE+p for p in SC_FILES)+"\n\n"+license_text)
    return write_pack(root,"tipitaka",items,source)

def quran_import(root,path):
    # User obtains the official text with ayah numbers and copyright block.
    raw=path.read_text(encoding="utf-8-sig")
    notice="\n".join(line for line in raw.splitlines() if line.startswith("#"))
    if "Tanzil" not in notice or "Copyright" not in notice or "Attribution" not in notice:
        raise ValueError("Official Tanzil source notice is required")
    by={}
    for line in raw.splitlines():
        if not line or line.startswith("#"): continue
        s,a,text=line.split("|",2);s,a=int(s),int(a)
        verses=by.setdefault(s,[])
        if a!=len(verses)+1 or not text.strip():raise ValueError("Invalid ayah order")
        verses.append((f"{s}:{a}",text))
    # Standard Tanzil numbering; require complete sequence in each chapter.
    counts=[7,286,200,176,120,165,206,75,129,109,123,111,43,52,99,128,111,110,98,135,112,78,118,64,77,227,93,88,69,60,34,30,73,54,45,83,182,88,75,85,54,53,89,59,37,35,38,29,18,45,60,49,62,55,78,96,29,22,24,13,14,11,11,18,12,12,30,52,52,44,28,28,20,56,40,31,50,40,46,42,29,19,36,25,22,17,19,26,30,20,15,21,11,8,8,19,5,8,8,11,11,8,3,9,5,4,7,3,6,3,5,4,5,6]
    if sorted(by)!=list(range(1,115)) or any(len(by[s])!=counts[s-1] for s in by):raise ValueError("Incomplete Quran corpus")
    items=[]
    for s in sorted(by):
        for i,g in enumerate(split_records(by[s],3900)):
            items.append((f"s{s:03d}-{i+1:03d}",f"Surah {s} | {g[0][0]}–{g[-1][0]}".replace("|","·"),"".join(row for _,row in g)))
    count=write_pack(root,"quran",items,"Source: https://tanzil.net/download/\n"+notice+"\n\nText preserved verbatim; reference labels and page breaks added. Arabic display must be verified on the target device.\n")
    # Keep the source byte-for-byte, including the original copyright block.
    (root/"content/quran/quran-source.txt").write_bytes(path.read_bytes())
    return count

def lunar_import(root,path,source):
    if not source.strip():raise ValueError("Provide the verified source and redistribution terms")
    groups={}
    with path.open(encoding="utf-8-sig",newline="") as f:
        for row in csv.DictReader(f):
            date=dt.date.fromisoformat(row["date"]);wax=row["phase"];day=int(row["day"]);month=int(row["month"]);holy=row["holy"]
            if not 2000<=date.year<=2099 or wax not in ("W","R") or not 1<=day<=15 or not (1<=month<=12 or month==88) or holy not in ("0","1"):raise ValueError("Invalid lunar record")
            bucket=groups.setdefault((date.year,date.month),{})
            if date.day in bucket:raise ValueError("Duplicate date")
            bucket[date.day]=f"{date.day:02d}|{wax}|{day}|{month}|{holy}"
    if not groups:raise ValueError("Empty lunar data")
    for (year,month),rows in groups.items():
        if sorted(rows)!=list(range(1,calendar.monthrange(year,month)[1]+1)):raise ValueError("Incomplete lunar month")
    dest=root/"calendar"/"th";dest.mkdir(parents=True,exist_ok=False)
    for (year,month),rows in groups.items():
        (dest/f"{year:04d}-{month:02d}.txt").write_text("\n".join(rows[d] for d in sorted(rows))+"\n",encoding="utf-8")
    (dest/"SOURCE.txt").write_text(source,encoding="utf-8")

def civil_lunar_rows():
    """Civil Thai calendar only, 2026–27. Derive daily dates from month lengths.
    Month 2 begins 2025-12-20; 2026 includes an intercalary second month 8.
    The following year has normal lunar months. Check published calendar anchors.
    This is not astronomical phase prediction or a perpetual calendar.
    """
    start=dt.date(2025,12,20)
    months=[2,3,4,5,6,7,8,88,9,10,11,12,1,2,3,4,5,6,7,8,9,10,11,12,1,2]
    rows={}
    for month in months:
        length=30 if month%2==0 else 29
        for i in range(length):
            date=start+dt.timedelta(days=i)
            phase,day=("W",i+1) if i<15 else ("R",i-14)
            holy=int(day==8 or (phase=="W" and day==15) or i==length-1)
            if 2026<=date.year<=2027:rows[date]=(phase,day,month,holy)
        start+=dt.timedelta(days=length)
    anchors={
        "2026-01-03":("W",15,2,1),"2026-03-03":("W",15,4,1),
        "2026-05-31":("W",15,7,1),"2026-07-29":("W",15,88,1),
        "2026-10-26":("W",15,11,1),"2026-12-09":("R",15,12,1),
        "2026-12-24":("W",15,1,1),"2027-01-07":("R",14,1,1),
        "2027-02-21":("W",15,3,1),"2027-05-20":("W",15,6,1),
        "2027-07-18":("W",15,8,1),"2027-10-15":("W",15,11,1),
        "2027-12-27":("R",14,1,1),
    }
    if len(rows)!=730 or any(rows.get(dt.date.fromisoformat(d))!=v for d,v in anchors.items()):
        raise ValueError("Civil lunar anchor mismatch")
    return rows

def built_in_calendar(root):
    rows=civil_lunar_rows()
    dest=root/"calendar"/"th";dest.mkdir(parents=True,exist_ok=False)
    for year in (2026,2027):
        for month in range(1,13):
            lines=[]
            for day in range(1,calendar.monthrange(year,month)[1]+1):
                phase,lunar_day,lunar_month,holy=rows[dt.date(year,month,day)]
                lines.append(f"{day:02d}|{phase}|{lunar_day}|{lunar_month}|{holy}")
            (dest/f"{year:04d}-{month:02d}.txt").write_text("\n".join(lines)+"\n",encoding="utf-8")
    (dest/"SOURCE.txt").write_text(
        "Nongjob independently calculated Thai civil lunar calendar, Gregorian date labels, 2026–2027 only.\n"
        "Month lengths and intercalary month checked against published factual dates. Not astronomical moon phase or local temple schedules.\n"
        "Reference checks: https://www.thaipbs.or.th/now/content/564524\n"
        "https://myhora.com/calendar/buddhist-2570.aspx\n"
        "https://patithinthai.com/wan-phra/2570/\n"
        "All output numeric factual dates; no copied editorial text, artwork or proprietary software. Other years need verified import.\n",encoding="utf-8")

def build(root,include_sutta=False,quran=None,lunar=None,lunar_source=""):
    root.mkdir(parents=True,exist_ok=False)
    write_pack(root,"tarot",tarot(),"Original Nongjob reflection prompts; no copied art. 78 cards. Not predictions.\n")
    write_pack(root,"mindfulness",[(f"note-{i:02d}",label,body) for i,(label,body) in enumerate(REFLECTIONS)],"Original Nongjob non-religious prompts.\n")
    write_pack(root,"custom",[("example-01","Example / ตัวอย่าง","Replace this sample with your own licensed UTF-8 text.")],"Sample only. User-owned content or licensed texts only.\n")
    if include_sutta:sutta_sample(root)
    if quran:quran_import(root,quran)
    if lunar:lunar_import(root,lunar,lunar_source)
    else:built_in_calendar(root)
    (root/"INSTALL-PERSONAL.txt").write_text(
        "Merge content/ (and calendar/ if provided) into SD root. Keep /bible, /.crosspoint and all books.\n"
        "Tools > Theme packs & widgets > Daily content pack: select pack or Off.\n"
        "Tarot includes 78 original reflection descriptions; no traditional illustration reproductions.\n"
        "Tipitaka sample (when included): two Thai discourses, not the complete canon.\n"
        "Quran: import official Tanzil UTF-8 text with aya numbers and original copyright notice using --quran.\n"
        "Thai civil lunar calendar 2026–2027 included; other dates require verified imports using --lunar-csv and --lunar-source.\n"
        "Personal photo: /sleep/personal.bmp, <=1024x1024, <=2 MiB. Old sleep modes remain available.\n"
        "No fonts are bundled. Preserve all SOURCE.txt files. Verify Arabic and Thai rendering on hardware.\n",encoding="utf-8")
    with (root/"SHA256SUMS.txt").open("w",encoding="utf-8") as f:
        for p in sorted(root.rglob("*")):
            if p.is_file() and p.name!="SHA256SUMS.txt":
                f.write(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(root).as_posix()}\n")

if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("out",type=Path);p.add_argument("--include-sutta-sample",action="store_true")
    p.add_argument("--quran",type=Path);p.add_argument("--lunar-csv",type=Path);p.add_argument("--lunar-source",default="")
    a=p.parse_args();build(a.out,a.include_sutta_sample,a.quran,a.lunar_csv,a.lunar_source)
