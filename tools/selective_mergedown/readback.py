#!/usr/bin/env python3
"""Independently authenticate a downloaded compatibility artifact against Git."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
from zipfile import ZipFile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--sha256", required=True)
    parser.add_argument("--bytes", type=int, required=True)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    data = args.archive.read_bytes()
    check(len(data) == args.bytes and digest(data) == args.sha256, "downloaded artifact identity mismatch")
    with ZipFile(args.archive) as archive:
        check(archive.testzip() is None, "ZIP CRC failure")
        check(len(archive.namelist()) == len(set(archive.namelist())), "duplicate archive members")
        context = json.loads(archive.read("context.json"))
        check(context["source_commit"] == args.source_commit, "wrong workflow product source")
        expected_tree = subprocess.check_output(["git", "-C", str(args.repo), "rev-parse", args.source_commit + "^{tree}"], text=True).strip()
        check(context["source_tree"] == expected_tree, "workflow product tree mismatch")
        check(not context["dirty_before_checks"], "dirty workflow source")
        report = json.loads(archive.read("compatibility/RESULT.json"))
        check(report["result"] == "PASS", "compatibility was not successful")
        witness = subprocess.check_output(["git", "-C", str(args.repo), "show", args.source_commit + ":tools/selective_mergedown/compatibility_witness.cpp"])
        check(digest(witness) == report["witness_sha256"], "compiled witness differs from workflow source")
        checked_sources = 0
        for label, source in report["sources"].items():
            source_tree = subprocess.check_output(["git", "-C", str(args.repo), "rev-parse", source["commit"] + "^{tree}"], text=True).strip()
            check(source_tree == source["tree"], "snapshot tree mismatch: " + label)
            for path, expected in source["inputs"].items():
                archived = archive.read("compatibility/sources/" + label + "/" + path)
                committed = subprocess.check_output(["git", "-C", str(args.repo), "show", source["commit"] + ":" + source["scope"] + "/" + path])
                check(digest(archived) == expected and committed == archived, "archived input differs from exact Git source: " + path)
                checked_sources += 1
        for item in report["checks"]:
            name = item["source"] + "-" + item["core"]
            for member, field in (("bin/" + name, "binary_sha256"), ("records/" + name + "-export.bin", "export_sha256"), ("records/" + name + "-import.bin", "import_sha256")):
                check(digest(archive.read("compatibility/" + member)) == item[field], "recorded output identity mismatch: " + member)
            legacy = "compatibility/records/" + item["baseline"] + "-" + item["core"] + "-export.bin"
            check(digest(archive.read(legacy)) == item["legacy_input_sha256"], "legacy input identity mismatch")
        result = {
            "schema": 1, "result": "PASS", "context": context,
            "archive_bytes": len(data), "archive_sha256": digest(data),
            "compiler": report["compiler"], "git_source_files_checked": checked_sources,
            "source_core_cases": len(report["checks"]),
            "witness_assertions": sum(c["export"]["checks"] + c["import"]["checks"] for c in report["checks"]),
            "classification": "artifact and exact Git source readback", "physical": "NOT RUN",
        }
    with args.output.open("x") as output:
        output.write(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result))


if __name__ == "__main__":
    main()
