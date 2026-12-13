#!/usr/bin/env python3
"""Read-only exact-source and archive-boundary audit; no firmware is combined."""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
PINS = json.loads((HERE / "pins.json").read_text())["sources"]
SOURCES = {item["label"]: item for item in PINS}
MAIN = SOURCES["main"]["commit"]
PROTECTED = ("src", "platformio.ini", "tests", "direct-visions", "wanderer-003", "wanderer-004",
             "docs/commission-crystal-001.md", "docs/stock-baseline-com14.md")

def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], text=True).strip()

def inventory(repo, ref, prefix):
    lines = git(repo, "ls-tree", "-r", ref, "--", prefix).splitlines()
    return {line.split("\t", 1)[1]: line.split()[2] for line in lines}

def retained(before, after):
    changed = [path for path, blob in before.items() if after.get(path) != blob]
    if not before:
        raise RuntimeError("Empty protected source scope")
    return {"result": "PASS" if not changed else "FAIL", "tracked_files": len(before), "changed_or_missing": changed}

def audit(repo):
    source_data = {}
    for label, item in SOURCES.items():
        commit = item["commit"]
        actual = git(repo, "rev-parse", commit + "^{commit}")
        tree = git(repo, "rev-parse", commit + "^{tree}")
        if actual != commit or tree != item["tree"]:
            raise RuntimeError("Exact source/tree mismatch: " + label)
        base = item["pr_base_sha"]
        source_data[label] = {
            "commit": commit, "tree": tree, "recorded_pr_base": base,
            "merge_base": git(repo, "merge-base", base, commit) if base else None,
            "physical": "NOT RUN by this mission; historical receipts are separate",
        }
    before = {p: b for prefix in PROTECTED for p, b in inventory(repo, MAIN, prefix).items()}
    candidate = git(repo, "rev-parse", "HEAD")
    candidate_tree = git(repo, "rev-parse", "HEAD^{tree}")
    current = {p: b for prefix in PROTECTED for p, b in inventory(repo, candidate, prefix).items()}
    current_boundary = retained(before, current)
    current_boundary["added_paths"] = sorted(set(current) - set(before))
    if current_boundary["added_paths"]:
        current_boundary["result"] = "FAIL"
    boundaries = {"main-protected-to-integration-head": current_boundary}
    for label, item in SOURCES.items():
        if label == "main":
            continue
        after = {p: b for prefix in PROTECTED for p, b in inventory(repo, item["commit"], prefix).items()}
        boundaries["main-protected-to-" + label] = retained(before, after)
    for predecessor, successors, prefix in (
        ("tangents-001", ("expeditions-002", "frontiers-003", "frontiers-004", "roofed-008", "roofed-009"), "experiments/voxel-tangents-001"),
        ("expeditions-002", ("frontiers-003", "frontiers-004", "roofed-008", "roofed-009"), "experiments/voxel-expeditions-002"),
        ("course-005", ("native-011", "native-012"), "wanderer-008"),
        ("native-011", ("native-012",), "wanderer-011"),
    ):
        original = inventory(repo, SOURCES[predecessor]["commit"], prefix)
        for successor in successors:
            boundaries[predecessor + "-archive-to-" + successor] = retained(original, inventory(repo, SOURCES[successor]["commit"], prefix))
    failures = [label for label, result in boundaries.items() if result["result"] != "PASS"]
    return {
        "schema": 1, "repository": "techrote/CYD-WANDERER",
        "pinned_main": MAIN, "main_tree": SOURCES["main"]["tree"],
        "candidate_commit": candidate, "candidate_tree": candidate_tree,
        "scope": "Git object provenance and retained-file boundaries; not CI or physical acceptance",
        "sources": source_data, "preservation": boundaries,
        "result": "PASS" if not failures else "FAIL", "failures": failures,
    }

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, default=HERE.parents[1])
    parser.add_argument("--output", type=Path, required=True, help="New report file; no overwrite")
    args = parser.parse_args()
    result = audit(args.repo.resolve())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    data = (json.dumps(result, indent=2) + "\n").encode()
    with args.output.open("xb") as target:
        target.write(data)
    print(json.dumps({"result": result["result"], "sources": len(result["sources"]), "boundaries": len(result["preservation"]), "sha256": hashlib.sha256(data).hexdigest()}))
    if result["failures"]:
        raise SystemExit(1)

if __name__ == "__main__":
    main()
