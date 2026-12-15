#!/usr/bin/env python3
"""Fetch CI-produced firmware and previously verified content by exact artifact ID.
Called only by a job depending on successful build AND reader-regression jobs.
"""
import json
import os
import re
import subprocess
from pathlib import Path

def api(path):
    return json.loads(subprocess.check_output(["gh","api",path]))

repo=os.environ["GITHUB_REPOSITORY"]
run=int(os.environ["GITHUB_RUN_ID"])
commit=os.environ["GITHUB_SHA"]
build=int(os.environ["GITHUB_RUN_NUMBER"])
cfg=json.loads(Path("scripts/complete_v1_inputs.json").read_text())
cfg.update(firmware_commit=commit,build=build,hybrid=True)
current=api(f"repos/{repo}/actions/runs/{run}")
if current["head_sha"]!=commit or current["head_branch"]!="feature/pocket-companion":
    raise SystemExit("Unexpected firmware source")
jobs=api(f"repos/{repo}/actions/runs/{run}/jobs?per_page=100")["jobs"]
for name in ("build","reader-regression"):
    found=[j for j in jobs if j["name"]==name]
    if len(found)!=1 or found[0]["conclusion"]!="success":
        raise SystemExit(f"Missing successful prerequisite: {name}")
items=api(f"repos/{repo}/actions/runs/{run}/artifacts?per_page=100")["artifacts"]
names={"firmware":"xteink-x3-firmware","verification":"nongjob-v1-rc-verification"}
Path("archives").mkdir()
for a in cfg["artifacts"]:
    if a["key"] in names:
        matches=[x for x in items if x["name"]==names[a["key"]] and not x["expired"]]
        if len(matches)!=1:raise SystemExit(f"Missing or duplicate artifact: {a['key']}")
        x=matches[0]
        if not re.fullmatch(r"sha256:[a-f0-9]{64}",x.get("digest") or ""):
            raise SystemExit("Artifact digest unavailable")
        a.update(run=run,id=x["id"],sha256=x["digest"][7:])
    else:
        source=api(f"repos/{repo}/actions/runs/{a['run']}")
        if source["conclusion"]!="success":raise SystemExit("Content source not successful")
    meta=api(f"repos/{repo}/actions/artifacts/{a['id']}")
    if meta["expired"] or meta["digest"]!="sha256:"+a["sha256"] or meta["workflow_run"]["id"]!=a["run"]:
        raise SystemExit(f"Unexpected artifact metadata: {a['key']}")
    with open("archives/"+a["key"]+".zip","wb") as f:
        subprocess.run(["gh","api",f"repos/{repo}/actions/artifacts/{a['id']}/zip"],stdout=f,check=True)
Path("current-complete-inputs.json").write_text(json.dumps(cfg,indent=2)+"\n")
