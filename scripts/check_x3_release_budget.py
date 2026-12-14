#!/usr/bin/env python3
"""Fail closed if the final PIO X3 size report is missing or exceeds RC limits."""
import argparse
import re
from pathlib import Path
import json

def verify(log):
    clean=re.sub(r"\x1b\[[0-?]*[ -/]*[@-~]","",log)
    # Ignore the bootloader's earlier Flash report: the final app report
    # must contain both RAM and Flash in the correct order.
    app=clean[clean.rfind("RAM:"):] if "RAM:" in clean else ""
    values={}
    for name in ("RAM","Flash"):
        hits=re.findall(rf"{name}:\s*\[[^\]]*\]\s*[0-9.]+%\s*\(used\s+(\d+)\s+bytes\s+from\s+(\d+)\s+bytes\)",app)
        if not hits: raise ValueError(f"Missing final {name} size report")
        values[name]=tuple(map(int,hits[-1]))
    for name,limit,capacity in (("RAM",25,327680),("Flash",85,6553600)):
        used,total=values[name]
        if total!=capacity or used<=0 or used*100>total*limit:
            raise ValueError(f"{name} budget failure: {used}/{total}; limit {limit}%")
    return {name:{"used":u,"capacity":t,"percent":round(100*u/t,2)} for name,(u,t) in values.items()}

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("log",type=Path);p.add_argument("--out",type=Path)
    a=p.parse_args();result=verify(a.log.read_text(errors="replace"));text=json.dumps(result,indent=2)
    print(text)
    if a.out:a.out.write_text(text+"\n")
