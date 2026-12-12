#!/usr/bin/env python3
"""Matched per-case ABBA+BAAB host timings; no device extrapolation."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
import platform
import resource
import statistics
import subprocess
import time
from pathlib import Path

TIMINGS = ("projection_us", "conversion_us", "host_service_gap_us", "setup_us")
IDENTITY = (
    "case", "name", "scene", "fixture", "geometry", "range", "hud", "ticks",
    "state", "scene_hash", "save_hash", "rgb_hash", "samples", "services",
    "logical_steps", "max_steps", "shape_checks", "x", "feet", "z", "heading", "pitch", "speed",
)


def percentile(values, quantile):
    values = sorted(values)
    return values[int((len(values) - 1) * quantile)]


def distribution(values):
    return {
        "p50_us": statistics.median(values),
        "p95_us": percentile(values, .95),
        "p99_us": percentile(values, .99),
        "worst_us": max(values),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--control", required=True)
    parser.add_argument("--candidate", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--cpu", type=int, default=2)
    parser.add_argument("--cases", type=int, default=16)
    parser.add_argument("--case", type=int, action="append", dest="selected_cases", help="repeat to inspect specific full/smoke case indices")
    parser.add_argument("--full", action="store_true")
    parser.add_argument("--approximate", action="store_true", help="require cross-arm camera/state identity and within-arm deterministic render, not RGB/hit identity")
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--warmup", type=int, default=2)
    args = parser.parse_args()
    if args.cases < 1 or args.repeats < 1 or args.warmup < 0:
        parser.error("positive cases/repeats and nonnegative warmup are required")
    if args.cpu not in os.sched_getaffinity(0):
        parser.error("--cpu is unavailable in this process affinity set")
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=False)
    receipt = {
        "host_only": True, "physical_run": False, "arguments": vars(args),
        "executables": {
            name: {"path": str(Path(path).resolve()), "sha256": hashlib.sha256(Path(path).read_bytes()).hexdigest()}
            for name, path in (("control", args.control), ("candidate", args.candidate))
        },
        "description": "projection includes traversal and shading; conversion and host service gaps are separate; no LCD or optical timing",
    }
    (out / "run-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    selected = args.selected_cases if args.selected_cases else range(args.cases)
    if any(case < 0 for case in selected):
        parser.error("selected case indices must be nonnegative")
    raw, paired, invocations = [], [], []
    for case in selected:
        groups = {"A": [], "B": []}
        expected = None
        expected_arm={}
        shared_fields=tuple(k for k in IDENTITY if k not in ("rgb_hash","logical_steps","max_steps","shape_checks")) if args.approximate else IDENTITY
        for order, tag in enumerate("ABBABAAB"):
            executable = args.control if tag == "A" else args.candidate
            target = out / "scratch"
            command = [
                "taskset", "-c", str(args.cpu), executable, "--out", str(target),
                "--case", str(case), "--repeats", str(args.repeats), "--warmup", str(args.warmup),
            ]
            if not args.full:
                command.append("--smoke")
            before = resource.getrusage(resource.RUSAGE_CHILDREN)
            started = time.perf_counter()
            subprocess.run(command, capture_output=True, text=True, check=True, timeout=120)
            elapsed = time.perf_counter() - started
            after = resource.getrusage(resource.RUSAGE_CHILDREN)
            invocations.append({
                "case": case, "tag": tag, "order": order, "wall_seconds": elapsed,
                "process_user_seconds": after.ru_utime - before.ru_utime,
                "process_system_seconds": after.ru_stime - before.ru_stime,
            })
            with (target / "frames.csv").open() as source:
                rows = list(csv.DictReader(source))
            if len(rows) != args.repeats:
                raise RuntimeError("Missing measured samples: case " + str(case))
            for row in rows:
                observed = tuple(row[key] for key in shared_fields)
                full_observed=tuple(row[key] for key in IDENTITY)
                if expected is None:
                    expected = observed
                if tag not in expected_arm:
                    expected_arm[tag]=full_observed
                if observed != expected or full_observed!=expected_arm[tag]:
                    raise RuntimeError("Unmatched shared identity or nondeterministic arm output in timing case " + str(case))
                row.update({"tag": tag, "order": order, "block": case})
                raw.append(row)
                groups[tag].append(float(row["projection_us"]))
        control = statistics.median(groups["A"])
        candidate = statistics.median(groups["B"])
        paired.append({
            "case": case, "name": rows[0]["name"], "control_median_us": control,
            "candidate_median_us": candidate, "ratio": candidate / control,
            "control_samples": len(groups["A"]), "candidate_samples": len(groups["B"]),
        })
        if case % 32 == 0:
            print("completed case", case, flush=True)
    for name, rows in (("raw.csv", raw), ("paired.csv", paired), ("invocations.csv", invocations)):
        with (out / name).open("w") as destination:
            writer = csv.DictWriter(destination, fieldnames=list(rows[0]))
            writer.writeheader()
            writer.writerows(rows)
    ratios = [item["ratio"] for item in paired]
    summary = {
        "host_only": True, "physical_run": False, "cpu_affinity": args.cpu,
        "sequence": "ABBA BAAB per case", "warmup_each_invocation": args.warmup,
        "measured_each_invocation": args.repeats, "cases": len(paired),
        "ratio_median": statistics.median(ratios), "ratio_p95": percentile(ratios, .95),
        "ratio_worst": max(ratios), "slower_cases": sum(ratio > 1 for ratio in ratios),
        "raw_samples_retained": len(raw), "identity_checked_each_sample": True,
        "approximate_backend":args.approximate,"cross_arm_rgb_equality_required":not args.approximate,
        "process_cpu_note": "RUSAGE_CHILDREN covers each entire witness invocation, including configuration, hashing and IO; it is not projection-only CPU time.",
        "platform": platform.platform(), "machine": platform.machine(),
        "sample_limit": "Only " + str(args.repeats * 4) + " samples per backend/pose; per-pose p99 is not estimated.",
    }
    for tag, name in (("A", "control"), ("B", "candidate")):
        summary[name] = distribution([float(row["projection_us"]) for row in raw if row["tag"] == tag])
        summary[name]["stages"] = {
            field: distribution([float(row[field]) for row in raw if row["tag"] == tag])
            for field in TIMINGS
        }
    (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
