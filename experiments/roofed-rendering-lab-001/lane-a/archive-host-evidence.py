#!/usr/bin/env python3
"""Package retained host evidence and exact runnable binaries with member hashes."""
from __future__ import annotations
import argparse
import csv
import hashlib
import io
import json
import time
import zipfile
from pathlib import Path

LANE = Path(__file__).resolve().parent
LAB = LANE.parent
SOURCE = "657a3ad390a6bc6463f3f8cbefd3db369e7b24c4"
TREE = "50991902c508d845012bf085b117b309df6a78c0"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--host-build", type=Path, default=LANE / "scratch/final-host")
    args = parser.parse_args()
    if args.out.exists():
        parser.error("--out must be a new file")
    args.out.parent.mkdir(parents=True, exist_ok=True)
    members = {}
    for path in sorted((LANE / "evidence").rglob("*")):
        if path.is_file() and path.name != "host-artifact-manifest.json":
            members[str(path.relative_to(LANE))] = (path.read_bytes(), False)
    for scene, expected_samples in (("crystal", 19488), ("atlas", 6816), ("nightwood", 6240)):
        name = "evidence/paired-pinned-full-" + scene + "/raw.csv"
        actual_samples = sum(1 for row in csv.DictReader(io.StringIO(members[name][0].decode())))
        if actual_samples != expected_samples:
            raise RuntimeError("Archive is missing raw timing samples for " + scene)
    for name in ("evidence/summary/scene-summaries.json", "evidence/visuals/registered-native-pairs.png", "evidence/selected-tail-recheck/raw.csv"):
        if name not in members:
            raise RuntimeError("Missing mandatory archive evidence: " + name)
    for name in ("RESULTS.md", "DECISION-MATRIX.md", "EXACTNESS.md", "TARGET-AUDIT.md"):
        members[name] = ((LANE / name).read_bytes(), False)
    for name in ("compare-paired.py", "summarize-results.py", "make-visuals.py"):
        members["tools/" + name] = ((LANE / name).read_bytes(), True)
    members["tools/compare_streams.py"] = ((LAB / "tools/compare_streams.py").read_bytes(), True)
    for scene in ("crystal", "atlas", "nightwood"):
        for name in ("reference", "candidate", "adversarial"):
            path = args.host_build / scene / name
            members["host-bin/" + scene + "/" + name] = (path.read_bytes(), True)
        threaded = LANE / "scratch" / ("threaded-" + scene)
        if threaded.exists():
            members["host-bin/" + scene + "/threaded-witness"] = (threaded.read_bytes(), True)
    readme = """# Exact empty-prefix host evidence — Draft/HOLD

Frozen runtime source: {source}
Tree: {tree}
Reference renderer/witness source: 9344e104967882f08976e9a2a2b9a05f20f3897a.

This archive contains exact x86-64 Linux host executables and all retained raw
trials, including failed/slower cases. It contains no ESP32 firmware and grants
no permission to flash anything. No device timing or emulator fidelity is
claimed. `MANIFEST.json` hashes every other member. ZIP timestamps are fixed for
stable artifact identity; source/run receipts carry their own provenance.

The prebuilt executables were qualified on Linux x86-64 with glibc 2.41 and the
GCC 14.2 libstdc++/libgcc runtime libraries. That is the supported archived-binary
environment, not a claim that their minimum symbol-version requirement was
established. Rebuild for other hosts using the commands below.

Run from the unpacked directory on that compatible Linux runtime:

```sh
python3 tools/compare_streams.py --reference host-bin/crystal/reference --candidate host-bin/crystal/candidate --output new-crystal-equality
python3 tools/compare_streams.py --reference host-bin/atlas/reference --candidate host-bin/atlas/candidate --output new-atlas-equality
python3 tools/compare_streams.py --reference host-bin/nightwood/reference --candidate host-bin/nightwood/candidate --output new-nightwood-equality
python3 tools/compare_streams.py --reference host-bin/crystal/reference --candidate host-bin/crystal/candidate --output new-pixel-negative --smoke --negative pixel
python3 tools/compare-paired.py --control host-bin/crystal/reference --candidate host-bin/crystal/candidate --out new-crystal-timing --cpu 2 --cases 812 --full
python3 tools/summarize-results.py --evidence evidence --out new-summary --plot
```

Select an available CPU for timing. Summaries/plots require matplotlib; the
stream comparator and timing runner use the Python standard library. The
already-generated figures are included. First-hit equality uses bounded FIFOs,
not giant transcript files. All result directories must be new.

For another host runtime, compile from the public candidate branch:

```sh
git clone https://github.com/techrote/CYD-WANDERER.git rooflab-exact
cd rooflab-exact
git checkout research/roofed-lab001-exact
python3 experiments/roofed-rendering-lab-001/lane-a/run-host.py --scene all --out /tmp/rooflab-exact --adversarial --threads
```

The runner asserts the frozen runtime source and pins the scalar reference.
It requires Git, GCC, Python 3 and a Linux host; select an available CPU for any
optional timing. The branch README documents the small smoke population.
The authoritative populations are 812 Crystal, 284 Atlas and 260 plain Longwood
poses. Their scene results remain separate. Selected tail repeats and early
counter-augmented OFF/ON trials remain separate from those full populations.
""".format(source=SOURCE, tree=TREE)
    members["README.md"] = (readme.encode(), False)
    manifest = {
        "format": 1, "runtime_source": SOURCE, "runtime_tree": TREE,
        "host_only": True, "physical_run": False,
        "members": {name: {"bytes": len(data), "sha256": sha(data), "executable": executable} for name, (data, executable) in sorted(members.items())},
    }
    members["MANIFEST.json"] = ((json.dumps(manifest, indent=2) + "\n").encode(), False)
    with zipfile.ZipFile(args.out, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, (data, executable) in sorted(members.items()):
            info = zipfile.ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = ((0o100755 if executable else 0o100644) << 16)
            info.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(info, data, compresslevel=9)
    with zipfile.ZipFile(args.out) as archive:
        if archive.testzip() is not None:
            raise RuntimeError("ZIP CRC failed")
        for name, record in manifest["members"].items():
            data = archive.read(name)
            if len(data) != record["bytes"] or sha(data) != record["sha256"]:
                raise RuntimeError("Archive member identity failed: " + name)
    receipt = {
        "file": args.out.name, "bytes": args.out.stat().st_size,
        "sha256": sha(args.out.read_bytes()), "members": len(members),
        "runtime_source": SOURCE, "runtime_tree": TREE,
        "archive_checks": "ZIP CRC and every member SHA-256/size verified",
        "host_only": True, "physical_run": False,
        "created_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "full_timing_samples_retained": 32544,
        "timing_samples_by_scene": {"crystal": 19488, "atlas": 6816, "nightwood": 6240},
        "separate_tail_repeat_samples": 960,
    }
    (LANE / "evidence/host-artifact-manifest.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print(json.dumps(receipt, indent=2))


if __name__ == "__main__":
    main()
