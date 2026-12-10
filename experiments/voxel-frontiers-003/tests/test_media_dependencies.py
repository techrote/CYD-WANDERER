#!/usr/bin/env python3
"""Reject stale or modified actual measurements before their media copy."""
from pathlib import Path
import hashlib,json,shutil,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import build_media as media
import verify_packages as independent

checks=[]
def reject(label,action):
    try:action()
    except (ValueError,independent.VerificationError) as error:checks.append({"name":label,"rejected":True,"reason":str(error)})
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
ray_actual=media.ray_setup_dependency()
checks.append({"name":"exact frozen-reference cave measurement dependencies","passed":True})
with tempfile.TemporaryDirectory(prefix="frontiers-ray-measurement-guard-") as temporary:
    folder=Path(temporary);ray=folder/"evidence/ray-setup"
    shutil.copytree(ROOT/"build/ray-setup",ray)
    ray_run=lambda:media.ray_setup_dependency(ray)
    source={"commit":media.git_value("rev-parse","HEAD"),"tree":media.git_value("rev-parse","HEAD^{tree}")}
    verify=lambda:independent.verify_ray_setup_measurement(folder,source,media.sources(),ray_run(),ROOT.parents[1],"experiments/voxel-frontiers-003/",False)
    assert ray_run()==ray_actual and verify()["physical_fps"]=="NOT MEASURED"
    checks.append({"name":"independently recomputed cave raw timing and work populations","passed":True})
    receipt=ray/"build-receipt.json"
    def ray_receipt_change(mutation,label):
        original=receipt.read_bytes();value=json.loads(original);mutation(value);receipt.write_text(json.dumps(value))
        try:reject(label,ray_run)
        finally:receipt.write_bytes(original)
    ray_receipt_change(lambda value:value.update(commit="0"*40),"stale cave candidate commit")
    ray_receipt_change(lambda value:value.update(dirty=True),"dirty cave comparison relabelled as delivery")
    ray_receipt_change(lambda value:value.update(reference_commit="0"*40),"substituted cave reference")
    ray_receipt_change(lambda value:value["reference_inputs"].update({"cavern/cavern.cpp":"0"*64}),"changed frozen cave source blob")
    ray_receipt_change(lambda value:value["outputs"].pop("trials.csv"),"omitted raw adverse samples")
    ray_receipt_change(lambda value:value.update(physical_fps="60"),"hosted timing claimed as physical FPS")
    def modified_result(name,mutation,label):
        path=ray/name;original=path.read_bytes();original_receipt=receipt.read_bytes()
        try:
            value=json.loads(original);mutation(value);path.write_text(json.dumps(value))
            record=json.loads(original_receipt);record["outputs"][name]=hashlib.sha256(path.read_bytes()).hexdigest();receipt.write_text(json.dumps(record))
            # Hashes and custody are repaired deliberately: the independent raw
            # oracle must reject the false fact, not only a stale outer checksum.
            ray_run();reject(label,verify)
        finally:path.write_bytes(original);receipt.write_bytes(original_receipt)
    modified_result("summary.json",lambda value:value.update(adverse_samples=value["adverse_samples"]+1),"false adverse count with repaired hashes")
    modified_result("summary.json",lambda value:value.update(median_candidate_over_reference=.01),"false speedup with repaired hashes")
    modified_result("result.json",lambda value:value.update(compared_pixels=value["compared_pixels"]-76800),"reduced matched pixel population with repaired hashes")
    modified_result("result.json",lambda value:value.update(service_callbacks=value["service_callbacks"]//2),"combined callbacks confused with one renderer")
    def modified_raw(mutation,label):
        path=ray/"trials.csv";original=path.read_bytes();original_receipt=receipt.read_bytes()
        try:
            lines=path.read_text().splitlines();path.write_text("\n".join(mutation(lines))+"\n")
            record=json.loads(original_receipt);record["outputs"]["trials.csv"]=hashlib.sha256(path.read_bytes()).hexdigest();receipt.write_text(json.dumps(record))
            ray_run();reject(label,verify)
        finally:path.write_bytes(original);receipt.write_bytes(original_receipt)
    modified_raw(lambda lines:lines[:1]+lines[2:],"dropped timing pose with repaired hashes")
    modified_raw(lambda lines:lines[:2]+lines[1:],"duplicated timing pose with repaired hashes")
    assert ray_run()==ray_actual and verify()["reference_git_verified"] is True
report={"result":"PASS","checks":checks,"source_commit":media.git_value("rev-parse","HEAD"),
        "test_sha256":hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope":"actual fresh measurement receipts and files, corrupted only in disposable copies",
        "physical_operations":[]}
destination=ROOT/"build/measurement-guard-selftest.json"
destination.write_text(json.dumps(report,indent=2)+"\n")
print("MEASUREMENT_GUARD_SELFTEST "+json.dumps(report))
