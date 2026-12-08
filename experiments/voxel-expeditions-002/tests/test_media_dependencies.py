#!/usr/bin/env python3
"""Reject stale or modified actual measurements before their media copy."""
from pathlib import Path
import hashlib,json,shutil,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import build_media as media

checks=[]
def reject(label,action):
    try:action()
    except ValueError as error:checks.append({"name":label,"rejected":True,"reason":str(error)})
    else:raise AssertionError("Unqualified measurement accepted: "+label)

actual=media.benchmark_dependencies()
assert set(actual)=={"phases","sideworld","mesa"}
checks.append({"name":"exact actual native measurement dependencies","passed":True})
with tempfile.TemporaryDirectory(prefix="expedition-measurement-guard-") as temporary:
    base=Path(temporary);bench=base/"benchmarks";mesa=base/"mesa"
    shutil.copytree(ROOT/"build/benchmarks",bench)
    shutil.copytree(ROOT/"build/mesa-cache",mesa)
    run=lambda:media.benchmark_dependencies(bench,mesa)
    assert run()==actual
    def change_json(path,mutation,label):
        original=path.read_bytes();value=json.loads(original)
        mutation(value);path.write_text(json.dumps(value))
        try:reject(label,run)
        finally:path.write_bytes(original)
    phase=bench/"receipt.json";side=bench/"sideworld-coverage/comparison.json";cache=mesa/"benchmark.json"
    change_json(phase,lambda v:v.update(commit="0"*40),"stale phase benchmark commit")
    change_json(phase,lambda v:v.update(tree="0"*40),"false phase benchmark tree")
    change_json(phase,lambda v:v.update(result="FAIL"),"failed producer")
    change_json(phase,lambda v:v["source_sha256"].pop("tools/benchmark_interleaved.cpp"),"omitted compiled benchmark dependency")
    change_json(side,lambda v:v.update(git_head="0"*40),"stale Sideworld comparison")
    change_json(side,lambda v:v["source_sha256"].update({"sideworld/sideworld.cpp":"0"*64}),"stale Sideworld source bytes")
    change_json(cache,lambda v:v.update(runner_sha256="0"*64),"stale Mesa comparison runner")
    change_json(cache,lambda v:v.update(sources_unchanged=False),"unstable producer source")
    for label,path in (("phase",phase),("Sideworld",side),("Mesa",cache)):
        producer=json.loads(path.read_text())
        relative=next(name for name in producer["outputs"] if name.endswith(".csv"))
        raw=path.parent/relative;original=raw.read_bytes();raw.write_bytes(original+b"changed")
        try:reject("changed "+label+" raw measurement",run)
        finally:raw.write_bytes(original)
    assert run()==actual
report={"result":"PASS","checks":checks,"source_commit":media.git_value("rev-parse","HEAD"),
        "test_sha256":hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope":"actual fresh measurement receipts and files, corrupted only in disposable copies",
        "physical_operations":[]}
destination=ROOT/"build/measurement-guard-selftest.json"
destination.write_text(json.dumps(report,indent=2)+"\n")
print("MEASUREMENT_GUARD_SELFTEST "+json.dumps(report))
