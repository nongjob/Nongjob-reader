#!/usr/bin/env python3
"""Regenerate only the five firmware UI faces, retaining the original font
stack and adding a small Thai Unicode range from a pinned OFL font source.

Run before PlatformIO's built-in table packing. Reader faces are untouched.
The resulting bitmap glyphs are built into firmware, not loaded from SD.
"""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import urllib.request

SCRIPT = Path(__file__).resolve().parent
BUILTIN = SCRIPT.parent / "builtinFonts"
SOURCE = BUILTIN / "source"
REV = "7d82a06388d70ec34312df7e7cede76ba8bbf7b5"
BASE = f"https://raw.githubusercontent.com/google/fonts/{REV}/ofl/sarabun/"
ARABIC_INTERVALS = (
    "0x060C,0x060C", "0x061B,0x061B", "0x061F,0x061F",
    "0x0621,0x0621", "0x0640,0x0640", "0x0654,0x0654",
    "0x0660,0x0669", "0x06BA,0x06BA", "0x06D4,0x06D4",
    "0x06D5,0x06D5", "0x06F0,0x06F9", "0xFB56,0xFB59",
    "0xFB66,0xFB69", "0xFB7A,0xFB7D", "0xFB88,0xFB95",
    "0xFB9E,0xFB9F", "0xFBA6,0xFBB1", "0xFBFC,0xFBFF",
    "0xFE80,0xFEFC",
)
INTERVAL = re.compile(r"\{\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*0x[0-9A-Fa-f]+\s*\}")
# Core Thai letters, vowel signs, tone marks and decimal digits. Also check
# every Thai character actually used by the localized menu text.
THAI_CORE = set(range(0x0E01, 0x0E3B)) | set(range(0x0E40, 0x0E4F)) | set(range(0x0E50, 0x0E5A))

def coverage(header, name):
    marker = f"EpdUnicodeInterval {name}Intervals[] = {{"
    table = header.split(marker, 1)[1].split("};", 1)[0]
    ranges = [(int(a,16), int(b,16)) for a,b in INTERVAL.findall(table)]
    if not ranges or any(a > b for a,b in ranges) or any(ranges[i][1] >= ranges[i+1][0] for i in range(len(ranges)-1)):
        raise ValueError(f"{name}: invalid Unicode intervals")
    return {cp for a,b in ranges for cp in range(a,b+1)}

def fetch(destination, name):
    path = destination / name
    if not path.exists():
        with urllib.request.urlopen(BASE + name, timeout=60) as response:
            content = response.read(2 * 1024 * 1024 + 1)
        if not content or len(content) > 2 * 1024 * 1024:
            raise ValueError(f"Unexpected size: {name}")
        if name.endswith(".ttf") and content[:4] not in (b"\x00\x01\x00\x00", b"OTTO"):
            raise ValueError(f"Not a font: {name}")
        path.write_bytes(content)
    print(f"{name}: {hashlib.sha256(path.read_bytes()).hexdigest()}")
    return path

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-cache", type=Path, default=BUILTIN / "source" / "Sarabun")
    parser.add_argument("--verify-only", action="store_true")
    args = parser.parse_args()
    thai_yaml = SCRIPT.parent.parent / "I18n/translations/thai.yaml"
    required = THAI_CORE | {ord(c) for c in thai_yaml.read_text(encoding="utf-8") if 0x0E00 <= ord(c) <= 0x0E7F}
    faces = [(8, "Regular"), (10, "Regular"), (10, "Bold"), (12, "Regular"), (12, "Bold")]
    def verify(path, name):
        text = path.read_text(encoding="utf-8")
        missing = required - coverage(text, name)
        if missing:
            raise ValueError(f"{name} missing Thai glyphs: " + ", ".join(f"U+{cp:04X}" for cp in sorted(missing)))
        print(f"{name}: verified {len(required)} required Thai codepoints")
    if args.verify_only:
        for size, style in faces:
            name = f"ubuntu_{size}_{style.lower()}"
            verify(BUILTIN / (name + ".h"), name)
        return
    args.source_cache.mkdir(parents=True, exist_ok=True)
    regular = fetch(args.source_cache, "Sarabun-Regular.ttf")
    bold = fetch(args.source_cache, "Sarabun-Bold.ttf")
    fetch(args.source_cache, "OFL.txt")
    # Generate to temporary files, then replace only after all faces validate.
    # The existing Latin/Hebrew/Arabic stack and UI weights are unchanged.
    with tempfile.TemporaryDirectory(dir=BUILTIN) as temp:
        tmp = Path(temp)
        for size, style in faces:
            name = f"ubuntu_{size}_{style.lower()}"
            weight = "ExtraBold" if style == "Bold" else "SemiBold"
            stack = [
                SOURCE / "Ubuntu" / f"UbuntuSans-{weight}.ttf",
                SOURCE / "NotoSans" / f"NotoSans-{weight}.ttf",
                SOURCE / "NotoSansHebrew" / f"NotoSansHebrew-{weight}.ttf",
                SOURCE / "NotoSansArabic" / f"NotoSansArabic-{weight}.ttf",
                SOURCE / "Ubuntu" / f"Ubuntu-Vietnamese-{style}.ttf",
                bold if style == "Bold" else regular,
            ]
            command = [sys.executable, str(SCRIPT / "fontconvert.py"), name, str(size), *map(str, stack),
                       "--additional-intervals", "0x05D0,0x05EA"]
            for interval in ARABIC_INTERVALS:
                command.extend(["--additional-intervals", interval])
            command.extend(["--additional-intervals", "0x0E01,0x0E5B", "--force-autohint"])
            if size == 8:
                command.extend(["--glyph-x-nudge", "0x31,16"])
            out = tmp / (name + ".h")
            with out.open("w", encoding="utf-8") as stream:
                subprocess.run(command, check=True, stdout=stream)
            verify(out, name)
        for size, style in faces:
            filename = f"ubuntu_{size}_{style.lower()}.h"
            (tmp / filename).replace(BUILTIN / filename)

if __name__ == "__main__":
    main()
