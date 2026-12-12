#!/usr/bin/env python3
"""Summarize an already captured roof-lab serial log. Never opens a device.

Every parsed status is retained in snapshots.json. Repeated polls of the same
completed frame are counted once statistically and remain visible as duplicates.
Unobserved frame IDs are sampling gaps, not assumed rendering failures.
"""
from __future__ import annotations
import argparse
import bisect
import collections
import hashlib
import json
import math
import statistics
from pathlib import Path

PROFILE_TYPES = {
    "cavern-gouraud-profile": "gouraud",
    "cavern-strip-profile": "strip",
    "cavern-raster": "raster",
    "cavern-interlace": "interlace",
    "cavern-research-save": "save",
    "roofed-lab-stages": "stages",
    "roofed-lab-memory": "memory",
    "roofed-lab-mesh": "mesh",
    "cavern-empty-prefix": "empty",
}
STAGES = {
    "projection_us": ("raster", "projection_us"),
    "conversion_us": ("raster", "conversion_us"),
    "completed_interval_us": (None, "completed_interval_us"),
    "projection_worker_join_us": ("stages", "projection_worker_join_us"),
    "row_worker_join_us": ("stages", "row_worker_join_us"),
    "lcd_submit_us": ("raster", "submit_us"),
    "lcd_wait_us": ("raster", "dma_wait_us"),
    "transaction_ownership_us": ("raster", "spi_ownership_us"),
    "mesh_build_us": ("mesh", "build_us"),
    "mesh_clip_us": ("mesh", "clip_us"),
    "mesh_raster_us": ("mesh", "raster_us"),
    "mesh_shade_us": ("mesh", "shade_us"),
    "present_service_gap_us": ("strip", "present_service_gap_us"),
    "input_service_gap_highwater_ms": (None, "input_gap_ms_max"),
}

def parse(text):
    snapshots, malformed, source = [], [], {}
    current = None
    session = 0
    previous_frame = None
    for line_number, line in enumerate(text.splitlines(), 1):
        start = line.find("{")
        if start < 0:
            continue
        try:
            record = json.loads(line[start:])
        except json.JSONDecodeError:
            malformed.append({"line": line_number, "text": line})
            continue
        if not isinstance(record, dict):
            continue
        kind = record.get("type")
        if kind == "cavern-source":
            if current is not None:
                current = None
            source = record
            session += 1
            previous_frame = None
        elif kind == "cavern-research-status":
            frame = record.get("frames")
            if not isinstance(frame, int) or frame < 0:
                malformed.append({"line": line_number, "text": line,
                                  "reason": "missing or invalid frame ID"})
                current = None
                continue
            if previous_frame is not None and frame < previous_frame:
                session += 1
            current = {"line": line_number, "session": session, "source": dict(source),
                       "status": record, "profiles": {}}
            snapshots.append(current)
            previous_frame = frame
        elif kind in PROFILE_TYPES and current is not None:
            name = PROFILE_TYPES[kind]
            if name in current["profiles"]:
                current.setdefault("repeated_profile_lines", []).append(line_number)
            current["profiles"][name] = record
    return snapshots, malformed

def field(snapshot, profile, key):
    record = snapshot["profiles"].get(profile, {}) if profile else snapshot["status"]
    value = record.get(key)
    return value if isinstance(value, (int, float)) and not isinstance(value, bool) else None

def distribution(values):
    finite = sorted(v for v in values if v is not None and math.isfinite(v))
    if not finite:
        return {"n": 0, "unavailable": len(values)}
    n = len(finite)
    result = {"n": n, "unavailable": len(values)-n, "min": finite[0],
              "p50": statistics.median(finite), "max": finite[-1]}
    if n >= 100:
        result.update({"p95": finite[math.ceil(.95*n)-1], "p99": finite[math.ceil(.99*n)-1],
                       "tail_method": "nearest rank of retained observed samples; not a confidence bound"})
    else:
        result["tail_limit"] = "Fewer than 100 observed samples; report range, no p95/p99 population claim."
    return result

def signature(snapshot):
    p, s = snapshot["profiles"], snapshot["status"]
    g, r, memory = p.get("gouraud", {}), p.get("raster", {}), p.get("memory", {})
    return {"source_fingerprint": snapshot["source"].get("sha256"),
            "session": snapshot["session"], "raster": r.get("presented"),
            "samples": r.get("samples"), "geometry": g.get("geometry_presented"),
            "range": g.get("draw_cells_presented"), "surface": g.get("surface_last_present"),
            "lcd_hz": g.get("lcd_hz"), "cpu_hz": memory.get("cpu_hz"),
            "hudless": s.get("hudless_last_present"), "job_rows": g.get("job_rows"),
            "projection_parallel": s.get("projection_parallel_last_present"),
            "field": p.get("interlace", {}).get("last_field", -1)}

def summarize(snapshots, warmup, expected_samples):
    # Do not choose the last duplicate retrospectively. The first complete
    # status poll supplies the statistical sample; all later polls stay raw.
    seen, distinct, duplicates, conflicts = {}, [], 0, 0
    for snapshot in snapshots:
        key = snapshot["session"], snapshot["status"]["frames"]
        if key in seen:
            duplicates += 1
            prior = seen[key]
            if any(field(prior, *path) != field(snapshot, *path) for path in STAGES.values()):
                conflicts += 1
            snapshot["statistical_role"] = "duplicate poll"
        else:
            seen[key] = snapshot
            snapshot["statistical_role"] = "distinct observed frame"
            distinct.append(snapshot)
    groups = collections.defaultdict(list)
    known_frames = collections.defaultdict(list)
    for snapshot in distinct:
        groups[json.dumps(signature(snapshot), sort_keys=True)].append(snapshot)
        known_frames[snapshot["session"]].append(snapshot["status"]["frames"])
    for frames in known_frames.values():
        frames.sort()
    output = []
    for key, rows in groups.items():
        contract = json.loads(key)
        completed = [r for r in rows if r["status"]["frames"] > 0]
        selected = completed[warmup:]
        for r in completed[:warmup]:
            r["statistical_role"] = "declared observed warm-up"
        for r in rows:
            if r["status"]["frames"] == 0:
                r["statistical_role"] = "initial status; no completed present"
        ids = [r["status"]["frames"] for r in completed]
        known = known_frames[contract["session"]]
        other_settings = sum(bisect.bisect_left(known, b)-bisect.bisect_right(known, a)
                             for a, b in zip(ids, ids[1:]))
        gaps = sum(max(0, b-a-1) for a, b in zip(ids, ids[1:]))-other_settings
        fresh = (contract["raster"] == "native" and contract["samples"] == 76800
                 and contract["field"] == -1)
        counters = {}
        for name in ("input_drops", "dropped_ticks"):
            values = [r["status"].get(name) for r in completed]
            if values and all(isinstance(v, int) for v in values):
                counters[name] = {"first": values[0], "last": values[-1],
                                  "delta": values[-1]-values[0],
                                  "counter_decreased": any(b<a for a,b in zip(values,values[1:]))}
        stages = {name: distribution([field(r, *path) for r in selected])
                  for name, path in STAGES.items()}
        work = {name: distribution([field(r, profile, name) for r in selected])
                for profile, names in (
                    ("empty", ("logical_events", "scalar_events", "prefix_events",
                               "material_queries_avoided", "fp_additions_avoided",
                               "certificate_material_queries", "certificate_cells")),
                    ("mesh", ("faces", "visible_faces", "tested_faces", "triangles",
                              "fragments", "depth_wins", "boundary_tests", "shaded_samples",
                              "scalar_fallbacks", "build_overflow")),
                    ("memory", ("internal_free", "internal_min_free", "internal_largest",
                                "dma_free", "dma_min_free", "dma_largest",
                                "loop_stack_highwater_bytes", "worker_stack_highwater_bytes")))
                for name in names}
        intervals = [field(r, None, "completed_interval_us") for r in selected]
        output.append({"contract": contract, "fresh_native": fresh,
                       "initial_statuses": len(rows)-len(completed),
                       "observed_completed_frames": len(completed),
                       "declared_observed_warmup": min(warmup, len(completed)),
                       "retained_statistical_samples": len(selected),
                       "unobserved_frame_ids": gaps,
                       "intervening_observed_frames_with_other_settings": other_settings,
                       "counters": counters,
                       "zero_or_missing_completion_intervals": sum(v is None or v<=0 for v in intervals),
                       "stages": stages, "work_and_resources": work,
                       "poses": [{k:r["status"].get(k) for k in
                                  ("frames", "x", "y", "z", "heading", "pitch", "speed")}
                                 for r in completed]})
    observed = sum(g["retained_statistical_samples"] for g in output)
    return {"parsed_status_polls": len(snapshots), "duplicate_polls": duplicates,
            "conflicting_duplicate_polls": conflicts, "distinct_frame_ids": len(distinct),
            "declared_expected_samples": expected_samples,
            "shortfall_against_declared_samples": None if expected_samples is None else max(0, expected_samples-observed),
            "groups": output,
            "limits": ["No device access or new physical measurement is performed by this parser.",
                       "Sparse polls do not recover missed frame timings; unobserved IDs are not discarded failures.",
                       "Counter deltas, input-service high-water and sparse completion intervals are distinct quantities.",
                       "No field/half/edge raster is labelled a fresh 320x240 frame.",
                       "Transaction ownership is not wire occupancy; no optical or input-to-photon result.",
                       "Stage timers overlap; do not sum them to reconstruct completion interval.",
                       "Clock, pose, source and settings still require a matched A/B capture contract."]}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("log", type=Path)
    p.add_argument("--out", required=True, type=Path)
    p.add_argument("--warmup-observed", type=int, default=0,
                   help="Predeclared distinct observed warm-up samples per settings group")
    p.add_argument("--expected-samples", type=int)
    args = p.parse_args()
    if args.warmup_observed < 0 or (args.expected_samples is not None and args.expected_samples < 0):
        p.error("counts must be nonnegative")
    raw = args.log.read_bytes()
    snapshots, malformed = parse(raw.decode("utf-8", errors="replace"))
    report = summarize(snapshots, args.warmup_observed, args.expected_samples)
    report.update({"input_file": args.log.name, "input_sha256": hashlib.sha256(raw).hexdigest(),
                   "malformed_json_or_status_lines": malformed})
    args.out.mkdir(parents=True, exist_ok=False)
    (args.out/"snapshots.json").write_text(json.dumps(snapshots, indent=2)+"\n")
    (args.out/"summary.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps({"groups":len(report["groups"]), "polls":len(snapshots),
                      "duplicates":report["duplicate_polls"], "malformed":len(malformed),
                      "device_operations":[]}))

if __name__ == "__main__":
    main()
