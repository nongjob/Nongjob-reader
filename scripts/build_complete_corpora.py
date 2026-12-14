#!/usr/bin/env python3
"""Optional extended offline library. No modified sacred texts or fonts."""
import argparse
import hashlib
import html
import json
from pathlib import Path
import re
import urllib.request
import zipfile
from collections import OrderedDict
from build_personal_content import SC_COMMIT, quran_import, write_pack, bilara_items
from build_bible_epub import build_epub

QURAN_REV="052b515f3a24dfacbe4cafc3b89f0681a447f462"
QURAN_URL=f"https://raw.githubusercontent.com/acfatah/tanzil/{QURAN_REV}/data/quran-uthmani.txt"
API="https://quranenc.com/api/v1/"
def download(url,cap):
    if not url.startswith(("https://quranenc.com/","https://raw.githubusercontent.com/")):
        raise ValueError("Unapproved source")
    request=urllib.request.Request(url,headers={"User-Agent":"Nongjob-OS/1.0 content builder"})
    with urllib.request.urlopen(request,timeout=90) as response:
        if not response.geturl().startswith(("https://quranenc.com/","https://raw.githubusercontent.com/")):
            raise ValueError("Unapproved redirect")
        raw=response.read(cap+1)
    if not raw or len(raw)>cap:raise ValueError("Unexpected source size")
    return raw

def key(s):
    return [int(x) if x.isdigit() else x for x in re.split(r"(\d+)",str(s))]

def pali_records(path):
    doc=json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(doc,dict) or not doc:raise ValueError(f"Invalid root text {path.name}")
    for ref,text in doc.items():
        if not isinstance(ref,str) or not isinstance(text,str):raise ValueError("Invalid segment")
        if text.strip():yield ref,text

def make_pali_library(root,checkout):
    base=checkout/"root/pli/ms"
    lic=(checkout/"LICENSE.md").read_text(encoding="utf-8")
    if "CC0" not in lic:raise ValueError("SuttaCentral licence missing")
    groups=[("vinaya","Vinaya Pitaka",base/"vinaya"),
            ("dn","Digha Nikaya",base/"sutta/dn"),
            ("mn","Majjhima Nikaya",base/"sutta/mn"),
            ("sn","Samyutta Nikaya",base/"sutta/sn"),
            ("an","Anguttara Nikaya",base/"sutta/an"),
            ("kn","Khuddaka Nikaya",base/"sutta/kn"),
            ("abhidhamma","Abhidhamma Pitaka",base/"abhidhamma")]
    dest=root/"content/tipitaka/library";dest.mkdir(parents=True)
    source=f"Pali root texts, Mahasangiti edition, SuttaCentral Bilara data. Public domain root text. Revision {SC_COMMIT}. https://suttacentral.net/licensing"
    inventory={}
    for ident,title,path in groups:
        files=sorted(path.rglob("*_root-pli-ms.json"),key=key)
        if not files:raise ValueError(f"No source files for {ident}")
        # Bounded XHTML spines and EPUB volumes for the low-memory reader.
        chapters=OrderedDict();rows=[];size=0;vol=1;segments=0;chap=1
        def flush_chapter():
            nonlocal rows,size,chap
            if rows:
                chapters[chap]=rows;chap+=1;rows=[];size=0
        def flush_volume():
            nonlocal chapters,vol,chap
            if chapters:
                build_epub(dest/f"{ident}-{vol:03d}.epub",f"Pali - {title} {vol}",OrderedDict([(title,chapters)]),"en",source_note=source)
                chapters=OrderedDict();vol+=1;chap=1
        for f in files:
            for ref,text in pali_records(f):
                n=len(text.encode("utf-8"))+len(ref.encode("utf-8"))+100
                if n>65536:raise ValueError(f"Oversized source segment: {ref}")
                if rows and size+n>24000:flush_chapter()
                if len(chapters)>=64:flush_volume()
                # Exact source segment and reference retained, no synthetic translation.
                rows.append((len(rows)+1,"",ref+" — "+text));size+=n;segments+=1
        flush_chapter();flush_volume()
        inventory[ident]={"source_files":len(files),"segments":segments,"volumes":vol-1}
    if sum(v["segments"] for v in inventory.values())<300000:raise ValueError("Incomplete Pali source")
    (dest/"SOURCE.txt").write_text(source+"\n\n"+lic,encoding="utf-8")
    (dest/"INVENTORY.json").write_text(json.dumps(inventory,indent=2)+"\n",encoding="utf-8")
    return inventory

def official_translation(root,language,translation_key):
    import io
    import sqlite3
    import tempfile
    # The source's official SQLite edition is used if EPUB is unavailable.
    # Preserve the original archive as well as every translation and footnote.
    meta=json.loads(download(API+f"translations/list/{language}/?localization=en",2_000_000))
    candidates=[x for x in meta["translations"] if x["key"]==translation_key]
    if len(candidates)!=1:raise ValueError(f"Official translation absent: {translation_key}")
    row=candidates[0]
    version=row.get("version")
    if not version:raise ValueError(f"No source version: {translation_key}")
    url=row.get("database_url") or row.get("database_uncompressed_url")
    if not url:raise ValueError(f"No official database: {translation_key}")
    data=download(url,40_000_000)
    if data.startswith(b"SQLite format 3\x00"):db=data;ext="sqlite"
    else:
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            members=[x for x in z.infolist() if not x.is_dir() and x.filename.lower().endswith((".sqlite",".sqlite3",".db"))]
            if len(members)!=1 or members[0].file_size>60_000_000:raise ValueError("Invalid database archive")
            db=z.read(members[0]);ext="zip"
    dest=root/"content/quran/library";dest.mkdir(parents=True,exist_ok=True)
    (dest/f"source-{language}.{ext}").write_bytes(data)
    with tempfile.TemporaryDirectory() as tmp:
        path=Path(tmp)/"source.sqlite";path.write_bytes(db)
        con=sqlite3.connect(path.as_uri()+"?mode=ro",uri=True)
        try:
            tables=con.execute("SELECT name FROM sqlite_master WHERE type='table'").fetchall()
            found=[]
            for (table,) in tables:
                q='"'+table.replace('"','""')+'"'
                cols={x[1].lower() for x in con.execute("PRAGMA table_info("+q+")")}
                if {"sura","aya","translation","footnotes"}<=cols:found.append(q)
            if len(found)!=1:raise ValueError(f"Unexpected official schema: {tables}")
            verses=con.execute("SELECT sura,aya,translation,footnotes FROM "+found[0]+" ORDER BY CAST(sura AS INTEGER),CAST(aya AS INTEGER)").fetchall()
        finally:con.close()
    expected=[]
    for s in (root/"content/quran/quran-source.txt").read_text(encoding="utf-8-sig").splitlines():
        if s and not s.startswith("#"):
            ch,ay,_=s.split("|",2);expected.append((int(ch),int(ay)))
    if len(expected)!=6236 or [(int(s),int(a)) for s,a,_,_ in verses]!=expected:
        raise ValueError(f"Translation reference mismatch: {translation_key}")
    books=OrderedDict()
    for s,a,text,notes in verses:
        if not isinstance(text,str) or not text.strip() or (notes is not None and not isinstance(notes,str)):raise ValueError("Invalid translation record")
        # Keep all content and notes intact; markup only separates source text.
        # Smaller spine chunks protect the X3 from very long surahs.
        book=books.setdefault(f"Surah {int(s):03d}",OrderedDict())
        chunk=(int(a)-1)//12+1
        body=text+("\n\n"+notes if notes else "")
        book.setdefault(chunk,[]).append((int(a),body,body))
    notice=(f"{row['title']}\n{row.get('description','')}\nVersion: {version}\nPublisher/source: QuranEnc.com\n{url}\n"
        "Source text and footnotes retained verbatim; EPUB reflow only. The original database is included. "
        "Update to latest source edition; no inappropriate ads.\nTerms: https://quranenc.com/th/home/api/terms\n")
    out=dest/f"quran-{language}.epub"
    build_epub(out,row["title"],books,language,source_note=notice)
    with zipfile.ZipFile(out) as z:
        if z.testzip() is not None:raise ValueError("Invalid generated EPUB")
    (dest/f"SOURCE-{language}.txt").write_text(notice,encoding="utf-8")
    return {"key":translation_key,"version":version,"verses":len(verses),"source_sha256":hashlib.sha256(data).hexdigest(),"sha256":hashlib.sha256(out.read_bytes()).hexdigest()}

def main():
    p=argparse.ArgumentParser();p.add_argument("out",type=Path);p.add_argument("--bilara",type=Path)
    p.add_argument("--quran",action="store_true")
    a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False);inventory={}
    if a.bilara:inventory["pali"]=make_pali_library(a.out,a.bilara)
    if a.quran:
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            src=Path(tmp)/"quran.txt";src.write_bytes(download(QURAN_URL,3_000_000))
            inventory["arabic_entries"]=quran_import(a.out,src)
        inventory["translations"]=[official_translation(a.out,"th","thai_rwwad"),official_translation(a.out,"en","english_rwwad")]
    if not inventory:raise ValueError("Choose a corpus")
    (a.out/"CORPORA.json").write_text(json.dumps(inventory,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    (a.out/"INSTALL-EXTENDED.txt").write_text(
        "Merge content/ into SD root, retaining previous books and Bible data. Pali root library: /content/tipitaka/library. "
        "Arabic Quran: Daily > Quran > Browse content. Translation EPUBs (source database and notes retained): /content/quran/library. "
        "Use the existing EPUB reader via Daily library or SD file browser. No complete Thai Tipitaka translation is claimed. "
        "Arabic shaping must be checked on the device. Source notices and publisher EPUBs must be kept intact.\n",encoding="utf-8")
    with (a.out/"SHA256SUMS.txt").open("w",encoding="utf-8") as f:
        for path in sorted(a.out.rglob("*")):
            if path.is_file() and path.name!="SHA256SUMS.txt":
                f.write(f"{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.relative_to(a.out).as_posix()}\n")
if __name__=="__main__":main()
