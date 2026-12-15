#!/usr/bin/env python3
"""Verify already-built RC97 artifacts without republishing binary files."""
import hashlib, json, os, subprocess, tempfile, zipfile
from pathlib import Path

def api(path):
    return json.loads(subprocess.check_output(["gh","api",path]))
def digest(data):
    return hashlib.sha256(data).hexdigest()

cfg=json.loads(Path("docs/family-preview/rc97-artifacts.json").read_text())
repo=os.environ["GITHUB_REPOSITORY"]
run=api(f"repos/{repo}/actions/runs/{cfg['run']}")
assert run["head_sha"]==cfg["source"] and run["conclusion"]=="success"
jobs=api(f"repos/{repo}/actions/runs/{cfg['run']}/jobs?per_page=100")["jobs"]
assert {j["name"] for j in jobs if j["conclusion"]=="success"} >= {"build","build-x4c","reader-regression","complete"}
result={"build":cfg["build"],"source":cfg["source"],"run":cfg["run"],"public_binary_clearance":False,"artifacts":[]}
with tempfile.TemporaryDirectory() as tmp:
    for a in cfg["artifacts"]:
        path=f"repos/{repo}/actions/artifacts/{a['id']}"
        meta=api(path)
        assert meta["name"]==a["name"] and not meta["expired"]
        assert meta["workflow_run"]["id"]==cfg["run"] and meta["digest"]=="sha256:"+a["sha256"]
        zpath=Path(tmp)/f"{a['id']}.zip"
        with zpath.open("wb") as f:
            subprocess.run(["gh","api",path+"/zip"],stdout=f,check=True)
        assert digest(zpath.read_bytes())==a["sha256"], "archive digest mismatch"
        record={k:a[k] for k in ("name","id","target","sha256")}
        with zipfile.ZipFile(zpath) as z:
            assert z.testzip() is None
            if "file" in a:
                raw=z.read(a["file"])
                report=json.loads(z.read(a["report"]))
                assert raw[0]==0xe9 and int.from_bytes(raw[12:14],"little")==a["chip"]
                import re
                tags=set(re.findall(rb"CROSSPOINT-BOARD-V1:([a-z0-9_-]{1,23});",raw))
                assert tags=={a["board"].encode()}
                assert digest(raw)==report["sha256"] and report["board_tag"]==a["board"]
                assert z.read("SHA256SUMS.txt").decode().split()[0]==digest(raw)
                record["firmware"]=report
            else:
                assert any(n.endswith("Complete-RC97.zip") for n in z.namelist())
        result["artifacts"].append(record)
Path("dist").mkdir(exist_ok=True)
Path("dist/RC97-VERIFICATION.json").write_text(json.dumps(result,indent=2)+"\n")
print(json.dumps(result,indent=2))
