#!/usr/bin/env python3
"""Compare retained 002 and 003 at identical ordinary-input flight states.

This is hosted CPU evidence. It neither measures nor estimates ESP32 FPS.
The comparator verifies every RGB565 pixel, work counter and simulation hash
before summarising separate preparation and row-conversion measurements.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path
import platform
import shlex
import statistics
import subprocess

ROOT = Path(__file__).resolve().parents[1]
RETAINED = ROOT.parent / "voxel-expeditions-002"
RETAINED_COMMIT = "af09c3a8910d68a6d1b41f305efc4a26929e0617"


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def percentile(values: list[float], fraction: float) -> float:
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(len(ordered) * fraction))]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--output", type=Path, default=ROOT / "build/stripe-comparison")
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    cxx = shlex.split(args.cxx)
    commands = []
    inputs = {}
    for relative in ("aviator/aviator.cpp", "aviator/aviator.hpp", "common/contracts.hpp"):
        data = (RETAINED / relative).read_bytes()
        expected = subprocess.check_output(["git", "show", f"{RETAINED_COMMIT}:experiments/voxel-expeditions-002/{relative}"], cwd=ROOT)
        if data != expected:
            raise RuntimeError("Retained source changed: " + relative)
        inputs["retained002/" + relative] = hashlib.sha256(data).hexdigest()
    for relative in ("aviator/aviator.cpp", "aviator/aviator.hpp", "aviator/stripe_band.hpp", "aviator/fixture.hpp", "aviator/compare_stripes.cpp", "aviator/run_stripe_comparison.py", "common/contracts.hpp"):
        inputs["candidate/" + relative] = digest(ROOT / relative)

    # GCC can coalesce identical pragma-once files. These declaration-only
    # copies have distinct identities; old executable definitions are compiled
    # directly from the retained source with only its namespace renamed.
    (out / "retained002-contracts.hpp").write_text("// Retained 002 declaration identity.\n" + (RETAINED / "common/contracts.hpp").read_text())
    (out / "retained002-aviator.hpp").write_text("// Retained 002 declaration identity.\n" + (RETAINED / "aviator/aviator.hpp").read_text().replace('"../common/contracts.hpp"', '"retained002-contracts.hpp"'))
    flags = ["-std=c++17", "-O2", "-fno-fast-math", "-ffp-contract=off"]

    def run(command: list[str]) -> None:
        commands.append(command)
        subprocess.run(command, cwd=ROOT, check=True)

    run(cxx + flags + ["-Dtangents=retained002", "-c", str(RETAINED / "aviator/aviator.cpp"), "-o", str(out / "retained002.o")])
    run(cxx + flags + ["-c", str(ROOT / "aviator/aviator.cpp"), "-o", str(out / "candidate.o")])
    executable = out / "compare-stripes"
    run(cxx + flags + ["-I" + str(out), "-I" + str(ROOT / "aviator"), str(ROOT / "aviator/compare_stripes.cpp"), str(out / "retained002.o"), str(out / "candidate.o"), "-o", str(executable)])
    raw = out / "abba.csv"
    command = [str(executable), str(raw)]
    commands.append(command)
    result = json.loads(subprocess.check_output(command, cwd=ROOT, text=True))
    rows = list(csv.DictReader(raw.open()))
    samples = []
    for scene in range(8):
        for cohort in ("all", "travel", "stationary"):
            selected = [r for r in rows if int(r["scene"]) == scene and
                        (cohort == "all" or (float(r["travel_cells"]) > 0) == (cohort == "travel"))]
            if not selected:
                continue
            item = {"scene": scene, "cohort": cohort, "frames": len(selected) // 4}
            for phase in ("prepare_us", "rows_us", "total_us"):
                old = [float(r[phase]) for r in selected if r["implementation"] == "retained002"]
                new = [float(r[phase]) for r in selected if r["implementation"] == "candidate"]
                item[phase] = {"old_p50": statistics.median(old), "new_p50": statistics.median(new),
                               "p50_ratio": statistics.median(new) / statistics.median(old),
                               "old_p95": percentile(old, .95), "new_p95": percentile(new, .95),
                               "old_p99": percentile(old, .99), "new_p99": percentile(new, .99)}
            samples.append(item)
    source_status = subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=all"], cwd=ROOT, text=True)
    base_commit = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    report = {"schema": 1, "status": "PASS", "retained_commit": RETAINED_COMMIT,
              "candidate_base_commit": base_commit,
              "candidate_commit": base_commit if not source_status.strip() else None,
              "candidate_worktree_clean": not bool(source_status.strip()),
              "source_identity": "File hashes below identify compiled inputs; a dirty-worktree run is development evidence, not qualification of its base commit.",
              "source_inputs": inputs, "compiler": subprocess.check_output(cxx + ["--version"], text=True).splitlines()[0],
              "host": platform.platform(), "commands": commands, "comparison": result,
              "raw_csv_sha256": digest(raw), "samples": samples,
              "scope": "Same scene, seed, ordinary input, pose, pixels and work; alternating ABBA/BAAB; timings exclude ticks, hashing, I/O, display transfer and synchronization.",
              "timing_limits": "Shared-host timings; adverse tails are retained. No physical timing or universal speedup claim.",
              "physical_timing": False}
    (out / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(result))


if __name__ == "__main__":
    main()
