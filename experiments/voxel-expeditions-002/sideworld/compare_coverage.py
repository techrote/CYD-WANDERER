#!/usr/bin/env python3
"""Compare retained and rolling Balanced kernels from identical source/poses."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import shutil
import statistics
import subprocess
import time

ROOT = Path(__file__).resolve().parent


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def quantile(values, probability):
    ordered = sorted(values)
    return ordered[max(0, math.ceil(probability * len(ordered)) - 1)]


def git_identity():
    return {key: subprocess.check_output(["git", "rev-parse", value], cwd=ROOT, text=True).strip()
            for key, value in (("commit", "HEAD"), ("tree", "HEAD^{tree}"))}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path, default=ROOT.parent / "build" / "benchmarks" / "sideworld-coverage")
    args = parser.parse_args()
    output = args.output.resolve()
    if output.exists() and (not output.is_dir() or any(output.iterdir())):
        raise SystemExit("Output must be empty; preserve previous comparison evidence")
    output.mkdir(parents=True, exist_ok=True)
    owned = [ROOT / p for p in ["sideworld.cpp", "sideworld.hpp", "expedition_world.hpp",
                               "expedition_fixtures.hpp", "qualify_expeditions.cpp", "compare_coverage.py"]]
    owned += [ROOT.parent / "common" / p for p in ["contracts.hpp", "input.hpp"]]
    def sources():
        return {p.relative_to(ROOT.parent).as_posix(): sha(p) for p in sorted(owned)}
    initial_sources = sources()
    initial_git = git_identity()
    flags = ["g++", "-std=c++17", "-O2", "-pthread", "-Wall", "-Wextra", "-Wpedantic",
             "-fno-fast-math", "-ffp-contract=off"]
    source_files = [ROOT / "sideworld.cpp", ROOT / "qualify_expeditions.cpp"]
    executables = {}
    for variant, enabled in [("baseline", 0), ("candidate", 1)]:
        exe = output / ("sideworld-" + variant)
        command = flags + [f"-DSIDEWORLD_ROLLING_COVERAGE={enabled}"] + list(map(str, source_files)) + ["-o", str(exe)]
        with (output / (variant + "-compile.log")).open("w") as log:
            log.write("Command: " + " ".join(command) + "\n")
            log.flush()
            subprocess.run(command, check=True, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
        executables[variant] = exe
    allowed = sorted(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else []
    cpu = allowed[0] if allowed and shutil.which("taskset") else None
    all_rows = []
    run_details = []
    # Each subprocess has the same eight frame warmups and internal ABBA
    # Reference/Balanced order. Across processes, retained/candidate also use ABBA.
    for group in range(4):
        for position, variant in enumerate(["baseline", "candidate", "candidate", "baseline"]):
            directory = output / f"group-{group}-order-{position}-{variant}"
            command = [str(executables[variant]), str(directory), "--benchmark-only"]
            if cpu is not None:
                command = ["taskset", "-c", str(cpu)] + command
            started = time.monotonic()
            result = subprocess.run(command, check=False, cwd=ROOT, capture_output=True, text=True)
            (output / f"run-{group}-{position}.log").write_text("Command: " + " ".join(command) + "\n" + result.stdout + result.stderr)
            result.check_returncode()
            run_details.append({"group": group, "order": position, "variant": variant,
                                "elapsed_seconds": time.monotonic() - started})
            with (directory / "benchmark-raw.csv").open(newline="") as handle:
                rows = list(csv.DictReader(handle))
            if len(rows) != 320:
                raise RuntimeError(f"Incomplete phase sample set: {directory}")
            for row in rows:
                row = dict(row, variant=variant, process_group=group, process_order=position)
                all_rows.append(row)
    with (output / "all-raw-samples.csv").open("w", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(all_rows[0]))
        writer.writeheader()
        writer.writerows(all_rows)
    summaries = []
    for scene in range(3, 8):
        scene_rows = [r for r in all_rows if int(r["scene"]) == scene]
        if len({r["frame_hash"] for r in scene_rows}) != 1:
            raise RuntimeError(f"Retained, rolling and Reference pixels differ for scene {scene}")
        if len({r["mode_bytes"] for r in scene_rows}) != 1:
            raise RuntimeError("The optimization changed resident mode storage")
        groups = {}
        for variant in ("baseline", "candidate"):
            values = [float(r["total_us"]) for r in scene_rows
                      if r["variant"] == variant and int(r["quality"]) == 1]
            if len(values) != 256 or any(v <= 0 for v in values):
                raise RuntimeError("Incomplete/invalid timings; raw data retained")
            groups[variant] = {"samples": len(values), "p50_us": quantile(values,.5),
                               "p95_us": quantile(values,.95), "p99_us": quantile(values,.99),
                               "min_us": min(values), "max_us": max(values)}
        paired = []
        for group in range(4):
            medians = {}
            for variant in ("baseline", "candidate"):
                values = [float(r["total_us"]) for r in scene_rows
                          if int(r["process_group"]) == group and r["variant"] == variant and int(r["quality"]) == 1]
                medians[variant] = statistics.median(values)
            paired.append(medians["baseline"] / medians["candidate"])
        summaries.append({"scene": scene, **groups,
                          "p50_speed_ratio": groups["baseline"]["p50_us"] / groups["candidate"]["p50_us"],
                          "paired_group_ratios": paired, "pixels_equal": True,
                          "frame_hash": scene_rows[0]["frame_hash"], "mode_bytes": int(scene_rows[0]["mode_bytes"])})
    cpu_name = platform.processor()
    cpu_info = Path("/proc/cpuinfo")
    if cpu_info.exists():
        cpu_name = next((line.split(":",1)[1].strip() for line in cpu_info.read_text().splitlines()
                         if line.startswith("model name")), cpu_name)
    receipt = {"format": 1, "status": "PASS", "commit": initial_git["commit"], "tree": initial_git["tree"],
               "sources_unchanged": True, "physical_operations": [], "scope": "host prepare+raster, no LCD or physical frame-rate inference",
               "method": "retained previous Balanced path versus rolling coverage; same source, flags, scene, input-derived pose, 320x240, quality and pixels",
               "ordering": "four process ABBA groups; each process has eight warmups then internal Reference/Balanced ABBA",
               "percentile": "nearest rank; 256 Balanced samples per variant per scene",
               "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
               "git_head": initial_git["commit"],
               "host": platform.platform(), "machine": platform.machine(), "cpu": cpu_name,
               "affinity_cpu": cpu, "allowed_cpu_count": len(allowed),
               "compiler": subprocess.check_output(["g++","--version"],text=True).splitlines()[0],
               "flags": flags, "source_sha256": initial_sources,
               "binary_sha256": {k: sha(v) for k,v in executables.items()},
               "runs": run_details, "scenes": summaries,
               "selection": "No favorable sample filtering; negative ratios remain visible; exactness is independent of timing."}
    lines = ["# Sideworld coverage reuse comparison", "",
             "Exact Reference pixels and mode storage are required independently of timing. Host prepare plus raster; no LCD/SPI transport.",
             "", "| Scene | Retained p50 ms | Rolling p50 ms | Retained / rolling | Rolling p95 ms | Rolling p99 ms |",
             "| --- | ---: | ---: | ---: | ---: | ---: |"]
    for r in summaries:
        lines.append(f'| {r["scene"]} | {r["baseline"]["p50_us"]/1000:.4f} | {r["candidate"]["p50_us"]/1000:.4f} | {r["p50_speed_ratio"]:.3f} | {r["candidate"]["p95_us"]/1000:.4f} | {r["candidate"]["p99_us"]/1000:.4f} |')
    lines += ["", "The raw CSV retains every quality, sample, process order, work bound and frame hash.",
              "A ratio below one is an adverse timing result and is not discarded.",
              "The retained path is selected only for this comparison with SIDEWORLD_ROLLING_COVERAGE=0; ordinary builds use the rolling path."]
    (output / "COMPARISON.md").write_text("\n".join(lines)+"\n")
    receipt["outputs"] = {
        p.relative_to(output).as_posix(): {"sha256": sha(p), "bytes": p.stat().st_size}
        for p in sorted(output.rglob("*"))
        if p.is_file() and p != output / "comparison.json"
    }
    if sources() != initial_sources or git_identity() != initial_git:
        raise RuntimeError("Source or Git identity changed during comparison; raw evidence retained")
    (output / "comparison.json").write_text(json.dumps(receipt,indent=2)+"\n")
    print("SIDEWORLD_COVERAGE_COMPARISON " + json.dumps({"cpu": cpu_name, "affinity_cpu": cpu, "scenes": summaries}))


if __name__ == "__main__":
    main()
