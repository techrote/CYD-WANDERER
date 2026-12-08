#!/usr/bin/env python3
"""Host qualification of the real ESP32 adapter; never connects to hardware."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
parser.add_argument("--sanitizers", action="store_true")
parser.add_argument("--xtensa-cxx", help="Optional pinned Xtensa compiler for static .su inspection")
parser.add_argument("--output", type=Path, default=ROOT / "build/esp32-review")
args = parser.parse_args()
output = args.output.resolve()
output.mkdir(parents=True, exist_ok=True)
sources = ["tests/esp32_review_test.cpp", "common/engine.cpp", "aviator/aviator.cpp", "vendor/visions/src/pipeline.cpp"]
for descriptor in sorted((ROOT / "platform/esp32").glob("resource*descriptor.cpp")):
    sources.append(str(descriptor.relative_to(ROOT)))
tracked = set(sources + ["tests/run_esp32_review.py", "platform/esp32/main.cpp", "platform/esp32/board.hpp"])
for directory in ["common", "aviator", "sideworld", "isometric", "vendor/visions/include"]:
    tracked.update(str(p.relative_to(ROOT)) for p in (ROOT / directory).rglob("*") if p.is_file() and p.suffix in (".h", ".hpp"))
tracked.update(str(p.relative_to(ROOT)) for p in (ROOT / "tests/esp32_review_mocks").rglob("*") if p.is_file())
tracked.update(str(p.relative_to(ROOT)) for p in (ROOT / "platform/esp32").glob("resource*descriptor.*"))
if args.xtensa_cxx:
    tracked.update(f"{mode}/{mode}.cpp" for mode in ("aviator", "sideworld", "isometric"))
def source_hashes():
    return {name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest() for name in sorted(tracked)}
before = source_hashes()
flags = ["-std=c++17", "-Wall", "-Wextra", "-DTANGENT_ONLY=0", "-DTANGENTS_LCD_HZ=40000000", "-DTANGENTS_PARALLEL_ROWS=1", "-Itests/esp32_review_mocks", "-Ivendor/visions/include"]
flags += ["-O1", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if args.sanitizers else ["-O2"]
binary = output / ("esp32-review-asan" if args.sanitizers else "esp32-review")
command = [args.cxx, *flags, *sources, "-o", str(binary)]
subprocess.run(command, cwd=ROOT, check=True)
environment = dict(os.environ)
if args.sanitizers:
    environment["ASAN_OPTIONS"] = "detect_leaks=0"
run = subprocess.run([str(binary)], cwd=ROOT, env=environment, text=True, capture_output=True)
stem = "asan" if args.sanitizers else "native"
(output / (stem + ".stderr")).write_text(run.stderr)
(output / (stem + ".json")).write_text(run.stdout)
run.check_returncode()
result = json.loads(run.stdout)
result["compiler"] = subprocess.check_output([args.cxx, "--version"], text=True).splitlines()[0]
result["compile_command"] = command
result["sanitizers"] = "ASan+UBSan; LSan disabled for ptrace environment" if args.sanitizers else "none"
result["source_sha256"] = before
if args.xtensa_cxx:
    stack = output / "stack"
    stack.mkdir(exist_ok=True)
    result["xtensa_compiler"] = subprocess.check_output([args.xtensa_cxx, "--version"], text=True).splitlines()[0]
    result["stack_compile_commands"] = []
    for index, mode in enumerate(["aviator", "sideworld", "isometric"]):
        for source, name in [(f"{mode}/{mode}.cpp", mode), ("common/engine.cpp", "engine-" + mode)]:
            cmd = [args.xtensa_cxx, "-std=gnu++17", "-O2", "-fno-fast-math", "-ffp-contract=off", "-mlongcalls", "-fstack-usage", "-Ivendor/visions/include", f"-DTANGENT_ONLY={index}", "-c", source, "-o", str(stack / (name + ".o"))]
            subprocess.run(cmd, cwd=ROOT, check=True)
            result["stack_compile_commands"].append(cmd)
    result["stack_scope"] = "Target-compiler static function frames only; excludes framework, libraries, interrupts and runtime high-water. Not a hardware acceptance result."
if source_hashes() != before:
    raise SystemExit("Source changed during compilation/qualification; rerun against a frozen checkout.")
(output / (stem + "-receipt.json")).write_text(json.dumps(result, indent=2) + "\n")
print(json.dumps({"result": result["result"], "checks": result["checks"], "receipt": str(output / (stem + "-receipt.json")), "physical_hardware": False}))
