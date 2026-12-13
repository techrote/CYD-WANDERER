#!/usr/bin/env python3
"""Build frozen cores separately and exchange their actual save records."""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys
import zlib

HERE = Path(__file__).resolve().parent
PINS = {p["label"]: p for p in json.loads((HERE / "pins.json").read_text())["sources"]}
SOURCE_LABELS = ("expeditions-002", "frontiers-003", "frontiers-004", "roofed-008", "roofed-009")

def sha(data):
    return hashlib.sha256(data).hexdigest()

def run(command, cwd=None):
    result = subprocess.run(command, cwd=cwd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode:
        raise RuntimeError(f"exit={result.returncode}: {command!r}\n{result.stdout}")
    return result.stdout

def snapshot(repo, commit, prefix, output):
    if not re.fullmatch("[0-9a-f]{40}", commit):
        raise RuntimeError("Only an exact full commit is accepted")
    resolved = run(["git", "-C", str(repo), "rev-parse", commit + "^{commit}"]).strip()
    if resolved != commit:
        raise RuntimeError("Commit resolution disagrees")
    entries = run(["git", "-C", str(repo), "ls-tree", "-r", commit, "--", prefix]).splitlines()
    inputs = {}
    for entry in entries:
        metadata, path = entry.split("\t", 1)
        mode, kind, blob = metadata.split()
        if PurePosixPath(path).suffix not in (".cpp", ".hpp", ".h", ".ini"):
            continue
        relative = PurePosixPath(path).relative_to(prefix)
        if mode not in ("100644", "100755") or kind != "blob" or ".." in relative.parts:
            raise RuntimeError("Unsupported source entry: " + path)
        data = subprocess.check_output(["git", "-C", str(repo), "cat-file", "blob", blob])
        target = output / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open("xb") as out:
            out.write(data)
        inputs[str(relative)] = sha(data)
    if not inputs:
        raise RuntimeError("Empty source scope")
    return {"commit": commit, "tree": run(["git", "-C", str(repo), "rev-parse", commit + "^{tree}"]).strip(), "scope": prefix, "inputs": inputs}

def check_record(data, kind):
    if len(data) != 64 or data[:4] != kind.encode() or data[5] != 64:
        raise RuntimeError("Unexpected record type/length")
    if int.from_bytes(data[60:64], "little") != zlib.crc32(data[:60]):
        raise RuntimeError("Independent standard-library CRC disagrees")

def compatible(before, after, kind):
    check_record(before, kind); check_record(after, kind)
    if kind == "CAV3":
        if before != after:
            raise RuntimeError("CAV3 byte-for-byte roundtrip changed")
    else:
        expected = (int.from_bytes(before[40:44], "little") + 1) & 0xffffffff
        if before[:40] != after[:40] or before[44:60] != after[44:60] or int.from_bytes(after[40:44], "little") != expected:
            raise RuntimeError("VEX2 fields or single revision increment changed")

def execute(args):
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    sources = {label: (PINS[label]["commit"], "experiments/voxel-expeditions-002" if label == "expeditions-002" else "experiments/voxel-frontiers-003") for label in SOURCE_LABELS}
    for item in args.candidate:
        label, sep, commit = item.partition("=")
        if not sep or not re.fullmatch("[a-z][a-z0-9-]{0,50}", label) or label in sources:
            raise RuntimeError("Candidate must be unique-label=full-commit")
        sources[label] = (commit, "experiments/voxel-frontiers-003")
    selected = list(dict.fromkeys(["expeditions-002", "frontiers-003"] + (args.target or list(sources))))
    report = {"schema": 1, "classification": "native witness", "physical": "NOT RUN", "compiler": run([args.cxx, "--version"]).splitlines()[0], "witness_sha256": sha((HERE / "compatibility_witness.cpp").read_bytes()), "sources": {}, "commands": [], "checks": [], "result": "RUNNING"}
    try:
        for label in selected:
            commit, prefix = sources[label]
            source = output / "sources" / label
            report["sources"][label] = snapshot(args.repo.resolve(), commit, prefix, source)
            for kind in ("VEX2", "CAV3"):
                if kind == "CAV3" and not (source / "cavern/session.hpp").is_file():
                    continue
                binary_dir = output / "bin"; binary_dir.mkdir(exist_ok=True)
                executable = binary_dir / f"{label}-{kind}"
                has_clean = "cleanWorld(" in (source / "common/input.hpp").read_text()
                command = [args.cxx, "-std=c++17", "-O2", "-Wall", "-Wextra", "-fno-fast-math", "-ffp-contract=off", "-pthread", "-I"+str(source), "-I"+str(source / "vendor/visions/include"), "-DPROBE_CAVERN="+str(int(kind == "CAV3")), "-DHAS_CLEAN_WORLD="+str(int(has_clean)), str(HERE / "compatibility_witness.cpp")]
                production = ["cavern/cavern.cpp"] if kind == "CAV3" else ["common/engine.cpp", "aviator/aviator.cpp", "sideworld/sideworld.cpp", "isometric/isometric.cpp"]
                command += [str(source / path) for path in production] + ["-o", str(executable)]
                report["commands"].append(command)
                compile_log = run(command)
                logs = output / "logs"; logs.mkdir(exist_ok=True)
                (logs / f"{label}-{kind}-compile.log").write_text(compile_log)
                fixture_dir = output / "records"; fixture_dir.mkdir(exist_ok=True)
                own = fixture_dir / f"{label}-{kind}-export.bin"
                export_command = [str(executable), "export", "-", str(own)]
                report["commands"].append(export_command)
                export_log = run(export_command)
                (logs / f"{label}-{kind}-export.log").write_text(export_log)
                check_record(own.read_bytes(), kind)
                baseline = "expeditions-002" if kind == "VEX2" else "frontiers-003"
                original = fixture_dir / f"{baseline}-{kind}-export.bin"
                imported = fixture_dir / f"{label}-{kind}-import.bin"
                import_command = [str(executable), "import", str(original), str(imported)]
                report["commands"].append(import_command)
                import_log = run(import_command)
                (logs / f"{label}-{kind}-import.log").write_text(import_log)
                compatible(original.read_bytes(), imported.read_bytes(), kind)
                report["checks"].append({"source": label, "core": kind, "baseline": baseline, "export": json.loads(export_log), "import": json.loads(import_log), "binary_sha256": sha(executable.read_bytes()), "export_sha256": sha(own.read_bytes()), "legacy_input_sha256": sha(original.read_bytes()), "import_sha256": sha(imported.read_bytes()), "result": "PASS"})
                print(f"PASS {label} {kind}: legacy import, new roundtrip, ownership and rejection", flush=True)
        report["result"] = "PASS"
    except Exception as error:
        report["result"] = "FAIL"; report["failure"] = str(error)
        raise
    finally:
        (output / "RESULT.json").write_text(json.dumps(report, indent=2)+"\n")
    return report

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=HERE.parents[1])
    parser.add_argument("--output", type=Path, required=True, help="New directory; never overwrites prior evidence")
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--target", action="append", choices=list(SOURCE_LABELS))
    parser.add_argument("--candidate", action="append", default=[], help="Add candidate-label=full-commit using Frontiers scope")
    args = parser.parse_args()
    try:
        report = execute(args)
        print(json.dumps({"result": report["result"], "cases": len(report["checks"]), "report": str(args.output / "RESULT.json")}))
    except (RuntimeError, OSError, KeyError) as error:
        print(str(error), file=sys.stderr); raise SystemExit(1)

if __name__ == "__main__":
    main()
