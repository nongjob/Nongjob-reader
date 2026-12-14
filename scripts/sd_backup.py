#!/usr/bin/env python3
"""Offline SD card backup/verify/restore for Nongjob Reader (Python 3.10+).

Power off the reader before removing the card. Includes hidden .crosspoint files.
Archives contain private data. Restore only to a new or empty directory.
Usage: sd_backup.py backup SD_ROOT NEW.zip
       sd_backup.py verify BACKUP.zip
       sd_backup.py restore BACKUP.zip EMPTY_SD_ROOT
       sd_backup.py self-test
Computer-side only; no network, no dependencies.
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import shutil
import stat
import tempfile
import zipfile

MANIFEST = "manifest.json"
MAX_MANIFEST = 32 * 1024 * 1024

def copy_hash(src, dst=None):
    h = hashlib.sha256()
    size = 0
    while block := src.read(1024 * 1024):
        h.update(block)
        size += len(block)
        if dst is not None:
            dst.write(block)
    return {"size": size, "sha256": h.hexdigest()}

def safe(name):
    p = PurePosixPath(name)
    if (not name or name == "." or p.is_absolute() or p.as_posix() != name
        or any(x in (".", "..") or any(c in x for c in (chr(92), chr(0), ":"))
               or x.endswith((" ", ".")) for x in p.parts)):
        raise ValueError("Unsafe archive path: " + repr(name))
    return p

def inspect(z):
    names = z.namelist()
    if len(names) != len(set(names)) or MANIFEST not in names:
        raise ValueError("Duplicate entries or missing manifest")
    if z.getinfo(MANIFEST).file_size > MAX_MANIFEST:
        raise ValueError("Manifest too large")
    doc = json.loads(z.read(MANIFEST))
    if doc.get("version") != 1 or not isinstance(doc.get("files"), dict):
        raise ValueError("Unsupported backup")
    files = doc["files"]
    if set(names) != {MANIFEST} | {"sd/" + name for name in files}:
        raise ValueError("Unexpected archive entries")
    keys = {name.casefold() for name in files}
    if len(keys) != len(files):
        raise ValueError("Case-insensitive duplicate")
    for name, meta in files.items():
        p = safe(name)
        if any(str(parent).casefold() in keys for parent in p.parents if str(parent) != "."):
            raise ValueError("Conflicting paths")
        info = z.getinfo("sd/" + name)
        if info.is_dir() or stat.S_IFMT(info.external_attr >> 16) not in (0, stat.S_IFREG):
            raise ValueError("Non-regular archive member")
        if type(meta.get("size")) is not int or meta["size"] != info.file_size:
            raise ValueError("Invalid size")
        if not isinstance(meta.get("sha256"), str) or len(meta["sha256"]) != 64:
            raise ValueError("Invalid digest")
    return files

def verify(archive):
    with zipfile.ZipFile(archive) as z:
        files = inspect(z)
        for name, meta in files.items():
            with z.open("sd/" + name) as src:
                if copy_hash(src) != meta:
                    raise ValueError("Checksum mismatch: " + name)
    return len(files)

def backup(root, archive):
    root, archive = Path(root).resolve(), Path(archive).resolve()
    if not root.is_dir() or archive.exists() or archive.is_relative_to(root):
        raise ValueError("Use a new archive outside the SD root")
    files = {}
    created = False
    try:
        with archive.open("xb") as out:
            created = True
            with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, allowZip64=True) as z:
                for p in sorted(root.rglob("*")):
                    if p.is_symlink():
                        raise ValueError("Symlink not supported")
                    if p.is_dir():
                        continue
                    if not p.is_file():
                        raise ValueError("Non-regular source")
                    name = p.relative_to(root).as_posix()
                    safe(name)
                    before = p.stat()
                    with p.open("rb") as src, z.open("sd/" + name, "w", force_zip64=True) as dst:
                        files[name] = copy_hash(src, dst)
                    after = p.stat()
                    if before.st_mtime_ns != after.st_mtime_ns or before.st_size != after.st_size or files[name]["size"] != after.st_size:
                        raise ValueError("Source changed during backup")
                manifest = json.dumps({"version": 1, "files": files}, ensure_ascii=False).encode()
                if len(manifest) > MAX_MANIFEST:
                    raise ValueError("Manifest too large")
                z.writestr(MANIFEST, manifest)
        return verify(archive)
    except BaseException:
        if created:
            archive.unlink(missing_ok=True)
        raise

def restore(archive, target):
    archive, target = Path(archive).resolve(), Path(target)
    if target.is_symlink():
        raise ValueError("Symlink target")
    target = target.resolve()
    if target.exists() and (not target.is_dir() or any(target.iterdir())):
        raise ValueError("Restore requires an empty target")
    if archive.is_relative_to(target):
        raise ValueError("Archive must be outside target")
    verify(archive)
    target.mkdir(parents=True, exist_ok=True)
    written = []
    try:
        with zipfile.ZipFile(archive) as z:
            files = inspect(z)
            if sum(m["size"] for m in files.values()) > shutil.disk_usage(target).free:
                raise ValueError("Insufficient free space")
            for name, meta in files.items():
                p = target.joinpath(*safe(name).parts)
                p.parent.mkdir(parents=True, exist_ok=True)
                if not p.resolve().is_relative_to(target):
                    raise ValueError("Unsafe destination")
                with z.open("sd/" + name) as src, p.open("xb") as dst:
                    written.append(p)
                    actual = copy_hash(src, dst)
                if actual != meta:
                    raise ValueError("Checksum mismatch: " + name)
        return len(written)
    except BaseException:
        for p in reversed(written):
            p.unlink(missing_ok=True)
        raise

def self_test():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp) / "sd"
        root.mkdir()
        (root / ".crosspoint").mkdir()
        (root / ".crosspoint" / "settings.json").write_text("{}")
        (root / "หนังสือ.epub").write_bytes(b"book")
        archive = Path(tmp) / "backup.zip"
        assert backup(root, archive) == 2
        assert verify(archive) == 2
        target = Path(tmp) / "restored"
        assert restore(archive, target) == 2
        assert (target / "หนังสือ.epub").read_bytes() == b"book"
        assert (target / ".crosspoint" / "settings.json").read_text() == "{}"
        for action in (lambda: restore(archive, target), lambda: backup(root, archive),
                       lambda: safe("../outside"), lambda: safe("/outside")):
            try:
                action()
            except ValueError:
                pass
            else:
                raise AssertionError("Unsafe action accepted")
        bad = Path(tmp) / "bad.zip"
        with zipfile.ZipFile(archive) as src, zipfile.ZipFile(bad, "w") as dst:
            for name in src.namelist():
                dst.writestr(name, b"fail" if name == "sd/หนังสือ.epub" else src.read(name))
        try:
            verify(bad)
        except ValueError:
            pass
        else:
            raise AssertionError("Tampered backup accepted")
    print("Backup/restore, Thai names, hidden data, no-overwrite and tamper checks passed")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="cmd", required=True)
    for cmd, args in (("backup", ("root", "archive")), ("verify", ("archive",)),
                      ("restore", ("archive", "target")), ("self-test", ())):
        p = sub.add_parser(cmd)
        for arg in args:
            p.add_argument(arg, type=Path)
    a = parser.parse_args()
    if a.cmd == "self-test":
        self_test()
        return
    count = backup(a.root, a.archive) if a.cmd == "backup" else verify(a.archive) if a.cmd == "verify" else restore(a.archive, a.target)
    print(f"{a.cmd}: {count} files verified")

if __name__ == "__main__":
    main()
