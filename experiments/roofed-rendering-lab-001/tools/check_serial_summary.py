#!/usr/bin/env python3
"""Check offline statistics against retained evidence and adverse capture cases."""
import json
import re
import subprocess
from pathlib import Path
import summarize_serial as parser

ROOT = Path(__file__).resolve().parents[3]
record = subprocess.check_output([
    "git", "show", "e9c9f45b07d10bc32d5d0d95e6067de0f0896fdd:"
    "experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0245Z/COM9.md"
], cwd=ROOT, text=True)
physical = json.loads(re.search(r"```json\s*(.*?)\s*```", record, re.S).group(1))
lines = [json.dumps({"type":"cavern-source",
                    "sha256":"43baf9b01f11a0741c4adecc2dcd35ef0e704816e164585f09ea2934c84c7426"})]
for row in physical["candidate"]["windows"][0]["rows"]:
    status = {k:v for k,v in row.items() if k not in ("raster","gouraud","pose","frame")}
    status.update({"type":"cavern-research-status", "frames":row["frame"]})
    status.update(zip(("x","y","z","heading","pitch","speed"), row["pose"]))
    for _ in range(2):
        lines.extend(map(json.dumps, (status,row["gouraud"],row["raster"])))
snapshots, malformed = parser.parse("\n".join(lines))
result = parser.summarize(snapshots, 0, 7)
assert not malformed and result["duplicate_polls"] == 7
assert result["distinct_frame_ids"] == 7
group = result["groups"][0]
assert group["stages"]["projection_us"]["p50"] == 418676
assert group["counters"]["dropped_ticks"]["delta"] == 241
assert "p99" not in group["stages"]["projection_us"]

# Distinguish a temporally sampled presentation, observed settings changes,
# actual sampling gaps, malformed input and a predeclared sample shortfall.
adverse = []
for frame, raster in ((1,"native"),(2,"noise-even"),(3,"native"),(5,"native")):
    adverse.append(json.dumps({"type":"cavern-research-status", "frames":frame,
                              "completed_interval_us":1000,
                              "input_drops":frame-1, "dropped_ticks":frame}))
    adverse.append(json.dumps({"type":"cavern-raster", "presented":raster,
                              "samples":76800 if raster == "native" else 38400,
                              "projection_us":100}))
adverse.append("{broken")
snapshots2, malformed2 = parser.parse("\n".join(adverse))
result2 = parser.summarize(snapshots2, 0, 6)
native = next(g for g in result2["groups"] if g["contract"]["raster"] == "native")
field = next(g for g in result2["groups"] if g["contract"]["raster"] != "native")
assert native["unobserved_frame_ids"] == 1
assert native["intervening_observed_frames_with_other_settings"] == 1
assert not field["fresh_native"] and len(malformed2) == 1
assert result2["shortfall_against_declared_samples"] == 2

out = ROOT/"experiments/roofed-rendering-lab-001/evidence/serial-parser-qualification.json"
out.write_text(json.dumps({"result":"PASS",
    "input":"Re-serialized seven retained COM9 range64 records, each polled twice; not a new physical run.",
    "historical_result":result, "adverse_control_result":result2,
    "malformed_control_lines":len(malformed2), "device_operations":[]}, indent=2)+"\n")
print(json.dumps({"result":"PASS", "repeated_polls":14, "distinct_frames":7,
                  "projection_median_us":418676, "simulation_drop_delta":241,
                  "field_and_gap_negative_controls":"PASS", "physical_operations":[]}))
