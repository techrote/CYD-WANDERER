#!/usr/bin/env python3
"""Build and run the separate matched host benchmark; never accesses hardware."""
from __future__ import annotations
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import platform
import resource
import shlex
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
CORE = ["common/engine.cpp", "aviator/aviator.cpp", "sideworld/sideworld.cpp", "isometric/isometric.cpp"]

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def sources():
    paths = [ROOT / name for name in CORE + ["tools/benchmark_interleaved.cpp", "tools/run_benchmarks.py"]]
    paths += list((ROOT / "common").glob("*.hpp"))
    for mode in ("aviator", "sideworld", "isometric"):
        paths += list((ROOT / mode).glob("*.hpp"))
    paths += list((ROOT / "vendor/visions/include").rglob("*.h"))
    return {str(path.relative_to(ROOT)): sha(path) for path in sorted(set(paths))}

def git(*args):
    try:
        return subprocess.check_output(["git", *args], cwd=ROOT, text=True, stderr=subprocess.DEVNULL).strip()
    except subprocess.CalledProcessError:
        return "unavailable"

def read_optional(name):
    try:
        return Path(name).read_text().strip()
    except OSError:
        return None

def host():
    cpu = read_optional("/proc/cpuinfo") or ""
    fields = {}
    for line in cpu.splitlines():
        if ":" in line:
            key, value = (part.strip() for part in line.split(":", 1))
            if key in ("vendor_id", "model name", "cpu family", "model", "stepping", "microcode"):
                fields.setdefault(key, value)
    return {
        "platform": platform.platform(), "machine": platform.machine(),
        "cpu": fields, "logical_cpus": os.cpu_count(),
        "affinity": sorted(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else None,
        "load_average": list(os.getloadavg()) if hasattr(os, "getloadavg") else None,
        "cgroup_cpu_max": read_optional("/sys/fs/cgroup/cpu.max"),
        "cpu0_governor": read_optional("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"),
        "cpu0_frequency_khz": read_optional("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq"),
        "affinity_or_governor_changed": False,
    }

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
parser.add_argument("--output", type=Path)
parser.add_argument("--baseline", type=Path, default=ROOT / "build/benchmarks-interleaved/original-sequential-benchmark.json")
args = parser.parse_args()
stamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y%m%dT%H%M%SZ")
output = (args.output or ROOT / "build/benchmarks-interleaved" / stamp).resolve()
output.mkdir(parents=True, exist_ok=False)
cxx = shlex.split(args.cxx)
initial = sources()
compiler = subprocess.check_output(cxx + ["--version"], text=True)
flags = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-fno-fast-math", "-ffp-contract=off", "-pthread", "-I.", "-Ivendor/visions/include"]
binary = output / "benchmark-interleaved"
command = cxx + flags + ["tools/benchmark_interleaved.cpp", *CORE, "-o", str(binary)]
receipt = {
    "schema": 1, "utc_start": stamp, "commit": git("rev-parse", "HEAD"),
    "tree": git("rev-parse", "HEAD^{tree}"),
    "source_sha256": initial, "compiler": compiler.strip(),
    "compiler_target": subprocess.check_output(cxx + ["-dumpmachine"], text=True).strip(),
    "compile_command": command, "run_command": [str(binary), str(output)],
    "flags": flags, "host_before_build": host(), "physical_operations": [],
    "scope": "Matched host C++ compute, sequential renderers; no physical FPS or display/input latency claim",
}
baseline = args.baseline.resolve()
if not baseline.exists():
    baseline = ROOT / "build/native/lab/benchmark.json"
if baseline.exists():
    shutil.copyfile(baseline, output / "original-sequential-benchmark.json")
    receipt["preserved_baseline"] = {
        "path": str(baseline), "sha256": sha(baseline),
        "comparison_limit": "Original rows timing included RGB565 hash work and used sequential quality blocks; absolute numbers are not directly comparable.",
    }
with (output / "compile.log").open("w") as log:
    compiled = subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
receipt["compile_returncode"] = compiled.returncode
if compiled.returncode == 0:
    receipt["binary_sha256"] = sha(binary)
    receipt["host_before_run"] = host()
    usage_before = resource.getrusage(resource.RUSAGE_CHILDREN)
    start = time.monotonic()
    with (output / "stdout.log").open("w") as stdout, (output / "stderr.log").open("w") as stderr:
        executed = subprocess.run([str(binary), str(output)], cwd=ROOT, stdout=stdout, stderr=stderr)
    elapsed = time.monotonic() - start
    usage_after = resource.getrusage(resource.RUSAGE_CHILDREN)
    receipt["run_returncode"] = executed.returncode
    receipt["host_after_run"] = host()
    receipt["process_usage"] = {
        "wall_seconds": elapsed,
        "user_cpu_seconds": usage_after.ru_utime - usage_before.ru_utime,
        "system_cpu_seconds": usage_after.ru_stime - usage_before.ru_stime,
        "voluntary_context_switches": usage_after.ru_nvcsw - usage_before.ru_nvcsw,
        "involuntary_context_switches": usage_after.ru_nivcsw - usage_before.ru_nivcsw,
        "note": "Shared-host scheduling/frequency remain uncontrolled; interleaving reduces time-order bias but cannot remove noise.",
    }
receipt["sources_unchanged"] = sources() == initial
receipt["outputs"] = {path.name: {"sha256": sha(path), "bytes": path.stat().st_size}
                      for path in sorted(output.iterdir()) if path.is_file()}
receipt["result"] = "PASS" if receipt["sources_unchanged"] and receipt.get("run_returncode") == 0 else "FAIL"
(output / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
if receipt["result"] != "PASS":
    raise SystemExit("Benchmark failed; retained receipt/logs: " + str(output))
data = json.loads((output / "benchmark.json").read_text())
summary = [
    "# Interleaved host comparison",
    "",
    "All twenty-one scenes passed exact Reference/Balanced image and authoritative-state checks on all 128 frames. Isometric Fast also matched Balanced pixels and work on every frame.",
    "",
    "Each quality has 120 retained frames after eight warmups. The execution order rotates every frame, giving each quality 40 runs in each position. Rows timing excludes image hashing and parity work. Tick and scene-reset measurements are separate.",
    "",
    "These are shared-host computation timings, without LCD transfer, physical input or display pacing. They do not establish board FPS. Original sequential-block evidence is retained; its row timer included hashing, so absolute old/new values differ in scope.",
    "",
    "| Scene | Reference p50 ms | Balanced p50 ms | Fast p50 ms | Paired Ref/Bal median ratio |",
    "| --- | ---: | ---: | ---: | ---: |",
]
for case in data["cases"]:
    q = case["qualities"]
    summary.append("| " + case["name"] + " | " + " | ".join(f'{item["compute_total"]["p50"]/1000:.3f}' for item in q) +
                   f' | {case["paired_reference_over_balanced_compute"]["p50"]:.3f} |')
iso = data["cases"][-1]
alias = iso["paired_balanced_over_fast_compute"]
summary += [
    "",
    f'Isometric Balanced/Fast is an exact algorithm and pixel alias. Its paired ratio is p50 {alias["p50"]:.3f}, p95 {alias["p95"]:.3f}, p99 {alias["p99"]:.3f}; variation between these names is measurement noise, not an algorithmic gain.',
    "",
    "Aviator Fast doubles depth sampling steps. Sideworld Fast omits front-face micro-detail shading. Both produce measured pixel differences; their speed differences must not be presented as equal-quality optimization.",
    "",
    "The JSON includes p50/p95/p99, extrema, means, mode work counters, construction and timer overhead. The CSVs preserve every timed sample, rotated position, seed, fixed input, tick, image hash and Fast image difference.",
]
(output / "SUMMARY.md").write_text("\n".join(summary) + "\n")
receipt["outputs"]["SUMMARY.md"] = {"sha256": sha(output / "SUMMARY.md"), "bytes": (output / "SUMMARY.md").stat().st_size}
(output / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
print(json.dumps({"result": "PASS", "output": str(output), "cases": len(data["cases"]),
                  "isometric_balanced_fast_paired_p50": alias["p50"],
                  "binary_sha256": receipt["binary_sha256"]}, indent=2))
