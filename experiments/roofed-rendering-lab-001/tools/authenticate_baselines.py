#!/usr/bin/env python3
"""Recompute source and raw historical evidence; performs no device operation."""
from __future__ import annotations
import argparse
import hashlib
import json
import re
import statistics
import subprocess
import zipfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
PREFIX = "experiments/voxel-frontiers-003/"
ORIGINAL = "5f83fdabb79e1142f156914df3a00e0077501f34"
SCALAR = "1e579c617395fd44cb869ee819696d10527cc40b"
PHYSICAL = "e9c9f45b07d10bc32d5d0d95e6067de0f0896fdd"
EVIDENCE = "c7af9f5b601f19f51c353febbefbe0ec21aebfb6"
DIRECTORY = PREFIX + "evidence/com9-native-dda-023/2026-12-12T0245Z/"
ROLLBACK_HASH = "a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56"
SCALAR_HASH = "81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0"

def git(*args: str) -> bytes:
    return subprocess.check_output(["git", *args], cwd=REPO)

def source(ref: str, path: str) -> bytes:
    return git("show", f"{ref}:{path}")

def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()

def summary(values):
    return {"n": len(values), "minimum": min(values), "median": statistics.median(values),
            "maximum": max(values), "tail_limit": "Seven retained distinct presents; no population p95/p99 claim."}

def main():
    p=argparse.ArgumentParser();p.add_argument("--output",type=Path,required=True)
    p.add_argument("--original-package",type=Path);args=p.parse_args()
    receipt=json.loads(source(EVIDENCE,DIRECTORY+"build-receipt.json"))
    checks={name:sha(source(SCALAR,PREFIX+name))==expected for name,expected in receipt["inputs"].items()}
    assert all(checks.values()), checks
    assert receipt["commit"]==SCALAR
    assert receipt["tree"]==git("rev-parse",SCALAR+"^{tree}").decode().strip()
    assert receipt["source_sha256"]==sha(json.dumps(receipt["inputs"],sort_keys=True).encode())
    app=source(EVIDENCE,DIRECTORY+"scalar-app.bin")
    assert sha(app)==SCALAR_HASH==receipt["outputs"]["firmware.bin"]
    assert app[0]==0xe9 and len(app)==474560
    original_record=source("10ef5956ec18e60e8ca5d348bc26cf1e860b3659",PREFIX+"evidence/crystal-run-023/COM9.md").decode()
    assert ORIGINAL in original_record and ROLLBACK_HASH in original_record
    physical_text=source(PHYSICAL,DIRECTORY+"COM9.md").decode()
    physical=json.loads(re.search(r"```json\s*(.*?)\s*```",physical_text,re.S).group(1))
    proof=physical["candidate"]["proof"]
    assert proof["sha256"]==SCALAR_HASH and proof["commit"]==SCALAR
    assert proof["rollback_app_sha256"]==ROLLBACK_HASH
    assert proof["exact_readback"] and proof["unchanged_below_app"]
    windows=physical["candidate"]["windows"]
    original_rows=physical["original023"]
    a=[r["projection_us"] for r in original_rows]
    b=[r["raster"]["projection_us"] for r in windows[0]["rows"]]
    assert len(a)==len(b)==7
    assert statistics.median(a)==435140 and statistics.median(b)==418676
    assert all(r["frame_ray_steps"]==1267830 for r in original_rows+windows[0]["rows"])
    assert all(r["pose"]==windows[0]["rows"][0]["pose"] for r in windows[0]["rows"])
    host={name:[float(s) for s in source(EVIDENCE,DIRECTORY+name+".us").split()] for name in ("a1","a2","b1","b2")}
    assert {len(v) for v in host.values()}=={336}
    ratios=[(b1+b2)/(a1+a2) for a1,a2,b1,b2 in zip(host["a1"],host["a2"],host["b1"],host["b2"])]
    output={
        "format":1,"physical_operations":[],"source_base":SCALAR,
        "pinned_commits":{ref:{"tree":git("rev-parse",ref+"^{tree}").decode().strip(),"subject":git("show","-s","--format=%s",ref).decode().strip()} for ref in (
            ORIGINAL,SCALAR,PHYSICAL,EVIDENCE,"79b46cfda90b34ebd1a641b04db6e73dde9e915f",
            "bf9dc27dabb87164baa7c28006404723b76c4449","d3671e89684f48d87207556880b4f725dd112cca")},
        "scalar_receipt":{
            "all_source_inputs_match":all(checks.values()),"input_count":len(checks),"inputs":receipt["inputs"],
            "source_fingerprint":receipt["source_sha256"],"compiler":receipt["compiler"],
            "resolved_packages":receipt["resolved_packages"],"environment":receipt["environment"],
            "git_app_bytes":len(app),"git_app_sha256":sha(app),"image_magic_valid":app[0]==0xe9,
            "full_image_validation":"See separately recorded esptool validation; magic alone is not full validity.",
        },
        "original_rollback":{
            "source":ORIGINAL,"app_sha256":ROLLBACK_HASH,
            "authentication":"Source and retained physical record checked; original app bytes are not present in this Git history.",
            "record_url":"https://github.com/techrote/CYD-WANDERER/blob/10ef5956ec18e60e8ca5d348bc26cf1e860b3659/"+PREFIX+"evidence/crystal-run-023/COM9.md",
            "never_substitute_rebuilt_binary":True,
        },
        "historical_physical":{
            "record_commit":PHYSICAL,"proof":proof,"original_projection_us":summary(a),
            "scalar_64_projection_us":summary(b),
            "median_projection_reduction_percent":100*(1-statistics.median(b)/statistics.median(a)),
            "same_64_ray_steps":1267830,
            "scalar_128_projection_us":summary([r["raster"]["projection_us"] for r in windows[1]["rows"]]),
            "scalar_128_ray_steps":1275608,
            "original_128":"No baseline supplied; not comparable.",
            "maximum_input_service_gap_ms":max(r["input_gap_ms_max"] for w in windows for r in w["rows"]),
            "input_drop_increments":[[r["input_drops"] for r in w["rows"]] for w in windows],
            "simulation_dropped_tick_counters":[[r["dropped_ticks"] for r in w["rows"]] for w in windows],
            "scalar_completed_intervals_us":[summary([r["completed_interval_us"] for r in w["rows"]]) for w in windows],
            "limitations":["Stationary H view only","Unequal serial polling cadence across original/scalar sessions",
                          "No full-route or optical/input-to-photon observation","Small correlated sample windows",
                          "spi_ownership_us measures retained transaction lifetime, not wire payload duration"],
        },
        "historical_host":{
            "poses":336,"whole_pass_order":"A1 B1 B2 A2","warmup":"Not stated in retained record",
            "compiler":"GCC 14.2 O2, strict FP","matched_ratio_median":statistics.median(ratios),
            "matched_reduction_percent":100*(1-statistics.median(ratios)),
            "slower_poses":sum(r>1 for r in ratios),"not_device_fps":True,
            "raw_input_sha256":{name:sha(source(EVIDENCE,DIRECTORY+name+".us")) for name in host},
        },
        "wire_payload_floor_ms":{"rgb565_bytes":320*240*2,"40000000_hz":320*240*2*8/40000000*1000,
                                 "80000000_hz":320*240*2*8/80000000*1000,"excludes_overhead_and_scanout":True},
    }
    if args.original_package:
        with zipfile.ZipFile(args.original_package) as z:
            assert z.testzip() is None
            original_app=z.read("firmware.bin")
            original_receipt=json.loads(z.read("build-receipt.json"))
            assert sha(original_app)==ROLLBACK_HASH==original_receipt["outputs"]["firmware.bin"]
            assert len(original_app)==474368
            assert original_receipt["commit"]==ORIGINAL
            assert original_receipt["tree"]==git("rev-parse",ORIGINAL+"^{tree}").decode().strip()
            original_checks={name:sha(source(ORIGINAL,PREFIX+name))==expected for name,expected in original_receipt["inputs"].items()}
            assert all(original_checks.values()),original_checks
            assert original_receipt["source_sha256"]==sha(json.dumps(original_receipt["inputs"],sort_keys=True).encode())
            assert sha(z.read("resources.json"))==original_receipt["outputs"]["resources.json"]
            output["original_rollback"].update({
                "authentication":"Retained original package bytes AND every source receipt input independently verified.",
                "archive_sha256":sha(args.original_package.read_bytes()),"app_bytes":len(original_app),
                "all_source_inputs_match":True,"input_count":len(original_checks),
                "source_fingerprint":original_receipt["source_sha256"],
                "receipt_inputs":original_receipt["inputs"],"image_magic_valid":original_app[0]==0xe9,
            })
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(output,indent=2)+"\n")
    print(json.dumps({"source_inputs_verified":len(checks),"scalar_app_sha256":sha(app),
                      "physical_projection_reduction_percent":output["historical_physical"]["median_projection_reduction_percent"],
                      "host_projection_reduction_percent":output["historical_host"]["matched_reduction_percent"]},indent=2))

if __name__=="__main__":main()
