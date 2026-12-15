#!/usr/bin/env python3
"""Assemble verified RC artifacts; never overwrite a user's SD card."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import zipfile

def sha(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()

def safe_name(name):
    p=PurePosixPath(name)
    if not name or "\\" in name or ":" in name or p.is_absolute() or any(x in ("", ".", "..") for x in name.split("/")):
        raise ValueError(f"Unsafe archive path: {name}")
    if any(x.startswith(".") or x.lower().endswith((".ttf",".otf",".woff",".woff2")) for x in p.parts):
        raise ValueError(f"Unexpected hidden/font file: {name}")
    return p

def unpack(source,dest):
    dest.mkdir()
    seen=set()
    with zipfile.ZipFile(source) as z:
        if len(z.infolist())>100000 or sum(x.file_size for x in z.infolist())>600_000_000:
            raise ValueError("Unexpected archive size")
        for info in z.infolist():
            p=safe_name(info.filename.rstrip("/"))
            k=str(p).casefold()
            if k in seen or stat.S_ISLNK(info.external_attr>>16):
                raise ValueError(f"Duplicate or symlink: {p}")
            seen.add(k)
            out=dest.joinpath(*p.parts)
            if info.is_dir():out.mkdir(parents=True,exist_ok=True);continue
            out.parent.mkdir(parents=True,exist_ok=True)
            with z.open(info) as src,out.open("xb") as dst:shutil.copyfileobj(src,dst)

def verify_manifest(root):
    listed=set()
    for line in (root/"SHA256SUMS.txt").read_text(encoding="utf-8").splitlines():
        m=re.fullmatch(r"([0-9a-f]{64})  (.+)",line)
        if not m:raise ValueError("Malformed manifest")
        p=safe_name(m[2]);n=p.as_posix()
        if n in listed or sha(root/n)!=m[1]:raise ValueError(f"Manifest mismatch: {n}")
        listed.add(n)
    actual={p.relative_to(root).as_posix() for p in root.rglob("*") if p.is_file() and p!=root/"SHA256SUMS.txt"}
    if listed!=actual:raise ValueError("Manifest does not cover every file")

def put(source,dest,seen,relative):
    k=relative.casefold()
    if k in seen:raise ValueError(f"Conflicting package path: {relative}")
    seen.add(k);dest.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(source,dest)

def assemble(cfg,archives,work,output,source_tree):
    if work.exists() or output.exists():raise ValueError("Refusing to overwrite output")
    work.mkdir()
    package=work/f"Nongjob-OS-V1.0-Complete-RC{cfg['build']}"
    sd=package/"COPY-TO-SD";sd.mkdir(parents=True)
    optional=package/"OPTIONAL-BIBLE-NONCOMMERCIAL";optional.mkdir()
    docs=package/"DOCUMENTS";docs.mkdir()
    seen=set();records=[]
    for a in cfg["artifacts"]:
        z=archives/(a["key"]+".zip")
        if sha(z)!=a["sha256"]:raise ValueError(f"Archive digest mismatch: {a['key']}")
        root=work/("input-"+a["key"]);unpack(z,root)
        if a["manifest"]:verify_manifest(root)
        count=0
        for p in sorted(root.rglob("*")):
            if not p.is_file():continue
            rel=p.relative_to(root);name=rel.as_posix()
            if rel.parts[0] in a["roots"]:
                target=optional if a["key"]=="bible" else sd
                put(p,target/rel,seen,target.name+"/"+name);count+=1
            else:
                put(p,docs/"original-manifests"/a["key"]/rel,seen,"docs/"+a["key"]+"/"+name)
        if a["roots"] and not count:raise ValueError(f"No install files: {a['key']}")
        records.append(dict(a,install_files=count))
    required=["firmware.bin","content/tarot/index.txt","content/tipitaka/index.txt","content/tipitaka/library/INVENTORY.json",
              "content/quran/index.txt","content/quran/library/quran-th.epub","content/quran/library/quran-en.epub",
              "content/mindfulness/index.txt","content/custom/index.txt","calendar/th/2026-12.txt","calendar/th/2027-12.txt"]
    for rel in required:
        if not (sd/rel).is_file():raise ValueError(f"Missing install file {rel}")
    if not (optional/"bible/kjv-v1/nav/books.txt").is_file():raise ValueError("Missing Bible index")
    if (sd/"firmware.bin").stat().st_size<1_000_000:raise ValueError("Truncated firmware")
    budget=docs/"original-manifests/verification/x3-resource-budget.json"
    if not budget.is_file():raise ValueError("Missing CI resource evidence")
    b=json.loads(budget.read_text())
    if b["RAM"]["percent"]>25 or b["Flash"]["percent"]>85:raise ValueError("Resource budget exceeded")
    for name in ("INSTALL-TH.txt","INSTALL-EN.txt","CHANGELOG.md","RECOVERY.txt","LICENSE-NOTES.txt"):
        text=(source_tree/"docs/complete-v1"/name).read_text(encoding="utf-8")
        text=text.replace("RC80",f"RC{cfg['build']}").replace("RC Build #80",f"RC Build #{cfg['build']}").replace("96377b57d794aa3e134d0ea32b0356c5c00ebc52",cfg["firmware_commit"])
        if cfg.get("hybrid"):
            if name=="INSTALL-TH.txt":text+="\nHybrid Reader: ปุ่มข้างบน/ล่างเปลี่ยนหน้า Carousel; ปุ่มหน้าซ้าย/ขวาเลื่อนรายการ; OK เปิด; Back กลับ Home. Home แสดงหนังสือปัจจุบันเท่านั้น. Library แยกเป็นหน้าใหม่. ปุ่ม Back ค้างเปิดตั้งค่าด่วน.\n"
            if name=="INSTALL-EN.txt":text+="\nHybrid Reader: upper/lower side buttons switch carousel pages; front left/right selects; OK opens; Back returns Home. Home is current book only; Library is separate. Hold Back for quick settings.\n"
            if name=="CHANGELOG.md":text+="\n## Hybrid Reader\n- Current-book-only home, separate Library, side-button carousel, front-button selection, quiet page indicator.\n- Existing reader, preferences and content data retained.\n"
        (package/name).write_text(text,encoding="utf-8")
    # Notices from the exact firmware source checkout; no standalone font files.
    lic=docs/"firmware-licenses";lic.mkdir()
    exact=source_tree if cfg.get("hybrid") else source_tree/"firmware-source"
    shutil.copyfile(exact/"LICENSE",lic/"MIT.txt")
    for p in (exact/"licenses").iterdir():
        if p.is_file():shutil.copyfile(p,lic/p.name)
    (docs/"BUILD-INPUTS.json").write_text(json.dumps(dict(firmware_commit=cfg["firmware_commit"],build=cfg["build"],artifacts=records),indent=2)+"\n")
    with (package/"SHA256SUMS.txt").open("w",encoding="utf-8") as f:
        for p in sorted(package.rglob("*")):
            if p.is_file() and p!=package/"SHA256SUMS.txt":
                f.write(f"{sha(p)}  {p.relative_to(package).as_posix()}\n")
    verify_manifest(package)
    output.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(output,"x",compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for p in sorted(package.rglob("*")):
            if p.is_file():z.write(p,p.relative_to(package.parent).as_posix())
    with zipfile.ZipFile(output) as z:
        if z.testzip() is not None:raise ValueError("Final ZIP damaged")
    print(f"Created {output}: {output.stat().st_size:,} bytes; SHA256 {sha(output)}")
    return package

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("--inputs",type=Path,required=True);p.add_argument("--archives",type=Path,required=True)
    p.add_argument("--work",type=Path,required=True);p.add_argument("--out",type=Path,required=True)
    p.add_argument("--source-tree",type=Path,default=Path("."))
    a=p.parse_args();assemble(json.loads(a.inputs.read_text()),a.archives,a.work,a.out,a.source_tree)
