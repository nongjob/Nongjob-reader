#!/usr/bin/env python3
"""Validate Xteink family application images and record build size evidence."""
import argparse
import hashlib
import json
import re
from pathlib import Path

TARGETS = {"x3-x4": (5, b"x4"), "x4c": (9, b"x4c")}

def verify_image(data, target):
    chip, board = TARGETS[target]
    if len(data) < 1_000_000 or data[0] != 0xE9:
        raise ValueError("Not a complete ESP application image")
    if int.from_bytes(data[12:14], "little") != chip:
        raise ValueError("Incorrect ESP chip ID")
    tags = set(re.findall(rb"CROSSPOINT-BOARD-V1:([a-z0-9_-]{1,23});", data))
    if tags != {board}:
        raise ValueError(f"Incorrect or missing board tag: {tags!r}")
    return {"target": target, "chip_id": chip, "board_tag": board.decode(),
            "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}

def size_report(log):
    clean = re.sub(r"\x1b\[[0-?]*[ -/]*[@-~]", "", log)
    app = clean[clean.rfind("RAM:"):] if "RAM:" in clean else ""
    result = {}
    for name in ("RAM", "Flash"):
        hits = re.findall(rf"{name}:\s*\[[^\]]*\]\s*[0-9.]+%\s*\(used\s+(\d+)\s+bytes\s+from\s+(\d+)\s+bytes\)", app)
        if not hits:
            raise ValueError(f"Missing final {name} report")
        used, total = map(int, hits[-1])
        if not 0 < used <= total:
            raise ValueError(f"Invalid {name} report: {used}/{total}")
        result[name] = {"used": used, "capacity": total, "percent": round(100*used/total, 2)}
    return result

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--target", choices=TARGETS, required=True)
    p.add_argument("--image", type=Path, required=True)
    p.add_argument("--log", type=Path, required=True)
    p.add_argument("--out", type=Path, required=True)
    a = p.parse_args()
    report = verify_image(a.image.read_bytes(), a.target)
    report["static_memory"] = size_report(a.log.read_text(errors="replace"))
    text = json.dumps(report, indent=2) + "\n"
    a.out.write_text(text)
    print(text, end="")

if __name__ == "__main__":
    main()
