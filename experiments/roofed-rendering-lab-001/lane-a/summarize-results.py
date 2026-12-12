#!/usr/bin/env python3
"""Summarize retained raw host trials; preserve every sample and slow pose."""
from __future__ import annotations
import argparse
import csv
import hashlib
import json
import statistics
from pathlib import Path


def rows(path):
    with path.open() as source:
        return list(csv.DictReader(source))


def distribution(values):
    ordered = sorted(values)
    return {"p50": statistics.median(ordered), "p95": ordered[int((len(ordered)-1)*.95)], "p99": ordered[int((len(ordered)-1)*.99)], "maximum": max(ordered)}


def other_scene_summary(evidence, scene):
    """Keep each scene's work and timing population separate."""
    paths = {
        "paired": evidence / ("paired-pinned-full-" + scene) / "paired.csv",
        "raw": evidence / ("paired-pinned-full-" + scene) / "raw.csv",
        "work": evidence / ("work-full-" + scene + ".csv"),
    }
    paired, raw, work = rows(paths["paired"]), rows(paths["raw"]), rows(paths["work"])
    by_case = {row["case"]: row for row in work}
    expected = {}
    identities = ("case", "name", "scene", "fixture", "geometry", "range", "hud", "ticks", "state", "scene_hash", "save_hash", "rgb_hash", "samples", "services", "logical_steps", "max_steps", "shape_checks", "x", "feet", "z", "heading", "pitch", "speed")
    for row in raw:
        identity = tuple(row[key] for key in identities)
        if row["case"] in expected and identity != expected[row["case"]]:
            raise RuntimeError("Unmatched raw identity: " + scene + ":" + row["case"])
        expected[row["case"]] = identity
    for row in paired:
        row["ratio"] = float(row["ratio"])
        row["empty_skipped"] = int(by_case[row["case"]]["empty_skipped"])
        row["fraction_removed"] = row["empty_skipped"] / int(by_case[row["case"]]["logical_steps"])
    result = {
        "scene": scene, "host_only": True, "physical_run": False,
        "cases": len(paired), "measured_samples_both_backends": len(raw),
        "median_per_pose_ratio": statistics.median(row["ratio"] for row in paired),
        "per_pose_ratio_distribution": distribution([row["ratio"] for row in paired]),
        "slower_poses": sum(row["ratio"] > 1 for row in paired),
        "identity_columns_rechecked_each_sample": True,
        "missing_samples": sum(int(row["control_samples"]) != 12 or int(row["candidate_samples"]) != 12 for row in paired),
        "sample_limit": "12 measured samples per backend/pose; per-pose p99 not estimated",
        "all_slow_samples_retained": True,
        "work": {
            "logical_steps": sum(int(row["logical_steps"]) for row in work),
            "prefix_events": sum(int(row["empty_skipped"]) for row in work),
            "fp_additions_removed": 0,
            "maximum_certificate_queries": max(int(row["box_build_material_queries"]) for row in work),
            "maximum_certificate_cells": max(int(row["box_cells"]) for row in work),
            "frame_setup_host_us": distribution([float(row["box_build_us"]) for row in work]),
            "frame_setup_scope": "single host samples of beginBandedFrame, including certificate and other frame setup; not target touch latency",
        },
        "slowest_poses": sorted(paired, key=lambda row: row["ratio"], reverse=True)[:12],
        "stages_us": {
            name: {field: distribution([float(row[field]) for row in raw if row["tag"] == tag]) for field in ("projection_us", "conversion_us", "host_service_gap_us", "setup_us")}
            for tag, name in (("A", "control"), ("B", "candidate"))
        },
        "inputs": {name: {"path": str(path), "sha256": hashlib.sha256(path.read_bytes()).hexdigest()} for name, path in paths.items()},
    }
    result["work"]["fraction_events_removed"] = result["work"]["prefix_events"] / result["work"]["logical_steps"]
    for label, selected in (("gate_enabled", [row for row in paired if row["empty_skipped"]]), ("zero_prefix", [row for row in paired if not row["empty_skipped"]])):
        result[label] = {"cases": len(selected), "median_ratio": statistics.median(row["ratio"] for row in selected), "slower_poses": sum(row["ratio"] > 1 for row in selected)}
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", type=Path, default=Path(__file__).parent / "evidence")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--plot", action="store_true", help="requires matplotlib")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=False)
    paths = {
        "paired": args.evidence / "paired-pinned-full-crystal/paired.csv",
        "raw": args.evidence / "paired-pinned-full-crystal/raw.csv",
        "work": args.evidence / "work-full-crystal.csv",
        "recheck_paired": args.evidence / "selected-tail-recheck/paired.csv",
        "recheck_raw": args.evidence / "selected-tail-recheck/raw.csv",
        "recheck_invocations": args.evidence / "selected-tail-recheck/invocations.csv",
    }
    paired, raw, work = rows(paths["paired"]), rows(paths["raw"]), rows(paths["work"])
    by_case = {row["case"]: row for row in work}
    expected = {}
    identities = ("case", "name", "scene", "fixture", "geometry", "range", "hud", "ticks", "state", "scene_hash", "save_hash", "rgb_hash", "samples", "services", "logical_steps", "max_steps", "shape_checks", "x", "feet", "z", "heading", "pitch", "speed")
    for row in raw:
        identity = tuple(row[key] for key in identities)
        if row["case"] in expected and identity != expected[row["case"]]:
            raise RuntimeError("Unmatched raw identity: " + row["case"])
        expected[row["case"]] = identity
    for row in paired:
        row["ratio"] = float(row["ratio"])
        row["empty_skipped"] = int(by_case[row["case"]]["empty_skipped"])
        row["fraction_removed"] = row["empty_skipped"] / int(by_case[row["case"]]["logical_steps"])
    summary = {
        "host_only": True, "physical_run": False,
        "classification": "exact rendering; variable host performance, not a device-speed claim",
        "cases": len(paired), "measured_samples_both_backends": len(raw),
        "median_per_pose_ratio": statistics.median(row["ratio"] for row in paired),
        "per_pose_ratio_distribution": distribution([row["ratio"] for row in paired]),
        "slower_poses": sum(row["ratio"] > 1 for row in paired),
        "identity_columns_rechecked_each_sample": True,
        "missing_samples": sum(int(row["control_samples"]) != 12 or int(row["candidate_samples"]) != 12 for row in paired),
        "percentile_method": "sorted order statistic floor((N-1)*q); median is statistics.median",
        "sample_limit": "12 measured samples per backend/pose; per-pose p99 not estimated",
        "all_slow_samples_retained": True,
        "work": {
            "logical_steps": sum(int(row["logical_steps"]) for row in work),
            "prefix_events": sum(int(row["empty_skipped"]) for row in work),
            "fp_additions_removed": 0,
            "maximum_certificate_queries": max(int(row["box_build_material_queries"]) for row in work),
            "maximum_certificate_cells": max(int(row["box_cells"]) for row in work),
            "frame_setup_host_us": distribution([float(row["box_build_us"]) for row in work]),
            "frame_setup_scope": "single host samples of beginBandedFrame, including certificate and other frame setup; not target touch latency",
        },
        "slowest_poses": sorted(paired, key=lambda row: row["ratio"], reverse=True)[:12],
    }
    summary["work"]["fraction_events_removed"] = summary["work"]["prefix_events"] / summary["work"]["logical_steps"]
    for label, selected in (("gate_enabled", [row for row in paired if row["empty_skipped"]]), ("zero_prefix", [row for row in paired if not row["empty_skipped"]])):
        summary[label] = {"cases": len(selected), "median_ratio": statistics.median(row["ratio"] for row in selected), "slower_poses": sum(row["ratio"] > 1 for row in selected)}
    summary["stages_us"] = {
        name: {field: distribution([float(row[field]) for row in raw if row["tag"] == tag]) for field in ("projection_us", "conversion_us", "host_service_gap_us", "setup_us")}
        for tag, name in (("A", "control"), ("B", "candidate"))
    }
    recheck = rows(paths["recheck_paired"])
    invocations = rows(paths["recheck_invocations"])
    summary["case319_recheck"] = {
        "paired": next(row for row in recheck if row["case"] == "319"),
        "cpu_over_wall": [
            {"tag": row["tag"], "order": int(row["order"]), "ratio": (float(row["process_user_seconds"])+float(row["process_system_seconds"]))/float(row["wall_seconds"])}
            for row in invocations if row["case"] == "319"
        ],
        "note": "separate 48-sample/backend repeat; never replaces the original worst result; whole-process CPU includes setup, hashes and IO",
    }
    summary["inputs"] = {name: {"path": str(path), "sha256": hashlib.sha256(path.read_bytes()).hexdigest()} for name, path in paths.items()}
    (args.out / "host-summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    scenes = {"crystal": summary}
    for scene in ("atlas", "nightwood"):
        if (args.evidence / ("paired-pinned-full-" + scene) / "summary.json").exists():
            scenes[scene] = other_scene_summary(args.evidence, scene)
    (args.out / "scene-summaries.json").write_text(json.dumps(scenes, indent=2) + "\n")
    if args.plot:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        fig, axes = plt.subplots(1, 2, figsize=(13, 4.8), layout="constrained")
        ax = axes[0]
        for enabled, color, label in ((False, "#bd6b23", "Zero prefix (348 poses)"), (True, "#176b9a", "Prefix active (464 poses)")):
            selected = [row for row in paired if bool(row["empty_skipped"]) == enabled]
            ax.scatter([row["fraction_removed"]*100 for row in selected], [row["ratio"] for row in selected], s=13, alpha=.55, color=color, label=label)
        ax.axhline(1, color="#333333", linestyle="--", linewidth=1)
        worst = next(row for row in paired if row["case"] == "319")
        ax.annotate("Case 319: 1.81868×", xy=(worst["fraction_removed"]*100, worst["ratio"]), xytext=(5, 1.65), arrowprops={"arrowstyle": "->", "color": "#333333"}, fontsize=9)
        ax.set(xlabel="Logical cell events handled by exact prefix (%)", ylabel="Candidate / pinned scalar projection time", title="All 812 poses; 12 samples per backend/pose")
        ax.legend(loc="upper right", fontsize=8)
        ax.grid(alpha=.18)
        ax = axes[1]
        pathological = [row for row in raw if row["case"] == "319"]
        for tag, color, label in (("A", "#176b9a", "Scalar A"), ("B", "#bd6b23", "Exact prefix B")):
            selected = [(i, row) for i, row in enumerate(pathological) if row["tag"] == tag]
            ax.plot([i for i, row in selected], [float(row["projection_us"])/1000 for i, row in selected], "o", color=color, label=label)
        ax.set(xlabel="Measured sample order in original ABBA + BAAB", ylabel="Host projection wall time (ms)", title="Worst ratio: abrupt host timing variation")
        ax.set_xticks([1,4,7,10,13,16,19,22], ["A0","B1","B2","A3","B4","A5","A6","B7"])
        ax.legend(fontsize=8)
        ax.grid(alpha=.18)
        fig.suptitle("Exact empty-prefix host evidence — every slow sample retained; no ESP32 FPS inference", fontsize=12)
        fig.savefig(args.out / "host-work-and-variation.png", dpi=170)
        fig.savefig(args.out / "host-work-and-variation.svg")
        plt.close(fig)
    print(json.dumps({"out": str(args.out), "cases": len(paired), "median_per_pose_ratio": summary["median_per_pose_ratio"], "slower_poses": summary["slower_poses"]}))


if __name__ == "__main__":
    main()
