#!/usr/bin/env python3
"""Build source-pinned native controls and the exact empty-prefix contender.

Every reported result is host-only. Equality uses named pipes with bounded
buffers. The script performs no hardware, network, flash or save-file action.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
PROJECT = Path("experiments/voxel-frontiers-003")
LAB = Path("experiments/roofed-rendering-lab-001")
# Published scalar 1e579c6 + lab native exposure gate. These four blobs are also
# identical to the independently compiled b2a9100 parent control used in evidence.
BASE = "9344e104967882f08976e9a2a2b9a05f20f3897a"
CANDIDATE = "657a3ad390a6bc6463f3f8cbefd3db369e7b24c4"
PINNED_HASHES = {
    PROJECT / "cavern/cavern.cpp": "092dccec273162c9faeab38a2ab8fc96a439cb3ada4d9ab580fefab091a4d148",
    PROJECT / "cavern/cavern.hpp": "14e37a85339cdb6244d19b1c43b16221fccaa98836feab900304496db0c43970",
    LAB / "shared/workloads.hpp": "0bb948764f291f9814a54012257c3f118e6d2687830dbb339bdafa204a1158e0",
    LAB / "shared/witness.cpp": "9b647450efbb2e4cdc7cb0dcba9abd09b04dbe89eed484b8448bffb1f685ea07",
}
SCENES = {
    "crystal": ["CAVERN_NIGHT_FOREST", "CAVERN_NIGHTWOOD_LONG", "CAVERN_SHAPE_LAB", "CAVERN_CRYSTAL_RUN"],
    "atlas": [],
    "nightwood": ["CAVERN_NIGHT_FOREST", "CAVERN_NIGHTWOOD_LONG"],
    "nightwood-short": ["CAVERN_NIGHT_FOREST"],
    "nightwood-shapes": ["CAVERN_NIGHT_FOREST", "CAVERN_NIGHTWOOD_LONG", "CAVERN_SHAPE_LAB"],
}


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(argv, **kwargs):
    return subprocess.run([str(item) for item in argv], cwd=ROOT, check=True, **kwargs)


def git(*args: str) -> bytes:
    return subprocess.check_output(["git", *args], cwd=ROOT)


def stage_control(out: Path) -> tuple[Path, list[dict[str, str]]]:
    staged = out / "pinned-control"
    names = git("ls-tree", "-r", "--name-only", BASE, "--", str(PROJECT), str(LAB / "shared")).decode().splitlines()
    paths = [Path(name) for name in names if Path(name).suffix in (".cpp", ".hpp", ".h", ".inc")]
    inventory = []
    for relative in paths:
        destination = staged / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(git("show", BASE + ":" + str(relative)))
        inventory.append({"path": str(relative), "sha256": sha(destination)})
    for relative, expected in PINNED_HASHES.items():
        if sha(staged / relative) != expected:
            raise RuntimeError("Pinned source hash mismatch: " + str(relative))
    return staged, inventory


def assert_candidate_runtime() -> dict[str, str]:
    expected = {}
    for relative in PINNED_HASHES:
        value = hashlib.sha256(git("show", CANDIDATE + ":" + str(relative))).hexdigest()
        if sha(ROOT / relative) != value:
            raise RuntimeError("Candidate runtime differs from frozen source: " + str(relative))
        expected[str(relative)] = value
    return expected


def qualify(scene: str, out: Path, staged: Path, source_inventory, args) -> None:
    out.mkdir()
    flags = [
        "-O2", "-std=c++17", "-fno-fast-math", "-ffp-contract=off",
        "-fno-access-control", "-DCAVERN_LAB_NATIVE=1", "-DCAVERN_SCALAR_DDA=1",
        *["-D" + name + "=1" for name in SCENES[scene]],
    ]
    commands = {}
    for label, source, extra in (
        ("reference", staged, []),
        ("candidate", ROOT, ["-DCAVERN_EMPTY_BRICKS=1"]),
    ):
        command = [
            args.cxx, *flags, *extra,
            "-I" + str(source / PROJECT),
            "-I" + str(source / PROJECT / "vendor/visions/include"),
            source / PROJECT / "cavern/cavern.cpp",
            source / LAB / "shared/witness.cpp", "-o", out / label,
        ]
        commands[label] = [str(item) for item in command]
        run(command)
    candidate_inventory = []
    for item in source_inventory:
        relative = Path(item["path"])
        if (ROOT / relative).exists():
            candidate_inventory.append({"path": str(relative), "sha256": sha(ROOT / relative)})
    receipt = {
        "host_only": True, "physical_run": False, "scene": scene,
        "reference_commit": BASE,
        "frozen_candidate_runtime_commit": CANDIDATE,
        "frozen_candidate_runtime_hashes": args.candidate_hashes,
        "candidate_commit": git("rev-parse", "HEAD").decode().strip(),
        "candidate_tree": git("rev-parse", "HEAD^{tree}").decode().strip(),
        "candidate_worktree_status": git("status", "--porcelain").decode(),
        "compiler": subprocess.check_output([args.cxx, "--version"], text=True),
        "platform": platform.platform(),
        "affinity_available": sorted(os.sched_getaffinity(0)),
        "commands": commands,
        "reference_source_inputs": source_inventory,
        "candidate_source_inputs": candidate_inventory,
        "executables": {
            label: {"bytes": (out / label).stat().st_size, "sha256": sha(out / label)}
            for label in ("reference", "candidate")
        },
    }
    (out / "build-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    common = [
        sys.executable, ROOT / LAB / "tools/compare_streams.py",
        "--reference", out / "reference", "--candidate", out / "candidate",
    ]
    run([*common, "--output", out / "equality", *(["--smoke"] if args.smoke else [])])
    for kind in ("pixel", "hit"):
        run([*common, "--output", out / ("negative-" + kind), "--smoke", "--negative", kind])
    if args.adversarial:
        command = [
            args.cxx, *flags, "-DCAVERN_EMPTY_BRICKS=1", "-DCAVERN_LAB_FORCE_EMPTY=1",
            "-I" + str(ROOT / PROJECT), "-I" + str(ROOT / PROJECT / "vendor/visions/include"),
            ROOT / PROJECT / "cavern/cavern.cpp", ROOT / LAB / "lane-a/adversarial.cpp",
            "-o", out / "adversarial",
        ]
        run(command)
        with (out / "adversarial.json").open("w") as output:
            run([out / "adversarial"], stdout=output, timeout=120)
    if args.threads:
        command = [
            args.cxx, *flags, "-pthread", "-DCAVERN_EMPTY_BRICKS=1",
            "-I" + str(ROOT / PROJECT), "-I" + str(ROOT / PROJECT / "vendor/visions/include"),
            ROOT / PROJECT / "cavern/cavern.cpp", ROOT / LAB / "lane-a/threaded-witness.cpp",
            "-o", out / "threaded-witness",
        ]
        run(command)
        with (out / "threaded-witness.json").open("w") as output:
            run([out / "threaded-witness"], stdout=output, timeout=120)
    supplementary = {}
    for name, source_name in (("adversarial", "adversarial.cpp"), ("threaded-witness", "threaded-witness.cpp")):
        if (out / name).exists():
            supplementary[name] = {
                "executable_sha256": sha(out / name),
                "test_source": str(LAB / "lane-a" / source_name),
                "test_source_sha256": sha(ROOT / LAB / "lane-a" / source_name),
            }
    receipt["supplementary_host_checks"] = supplementary
    (out / "build-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    if args.timing:
        comparison = json.loads((out / "equality/comparison.json").read_text())
        run([
            sys.executable, ROOT / LAB / "lane-a/compare-paired.py",
            "--control", out / "reference", "--candidate", out / "candidate",
            "--out", out / "timing", "--cpu", args.cpu,
            "--cases", comparison["frames"], *([] if args.smoke else ["--full"]),
        ])
    print(json.dumps({"result_directory": str(out), "reference_commit": BASE, "host_only": True}))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scene", choices=["all", *SCENES], default="crystal")
    parser.add_argument("--out", type=Path, required=True, help="new directory for receipts and results")
    parser.add_argument("--smoke", action="store_true", help="use the small initial population")
    parser.add_argument("--adversarial", action="store_true", help="add independent two-million-ray checks")
    parser.add_argument("--threads", action="store_true", help="add actual joined-worker native smoke parity at 4/8-row quanta")
    parser.add_argument("--timing", action="store_true", help="after equality, run matched ABBA+BAAB projection timings")
    parser.add_argument("--cpu", type=int, default=2, help="one available host CPU for optional timing")
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    if args.threads and len(os.sched_getaffinity(0)) < 2:
        parser.error("--threads requires at least two available host CPU slots for observed overlap")
    if args.timing and args.cpu not in os.sched_getaffinity(0):
        parser.error("--cpu must be available in the current affinity set")
    args.candidate_hashes = assert_candidate_runtime()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    staged, inventory = stage_control(out)
    scenes = ["crystal", "atlas", "nightwood"] if args.scene == "all" else [args.scene]
    for scene in scenes:
        qualify(scene, out / scene, staged, inventory, args)


if __name__ == "__main__":
    main()
