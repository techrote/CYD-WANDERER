"""Quiet matched range checks. Tests existing Nightwood firmware; never flashes."""
import argparse
import json
import time
from collections import defaultdict
from pathlib import Path
from statistics import median

import serial

CAPS = {48: b"0", 32: b"1", 24: b"2", 18: b"3", 12: b"5", 64: b"6", 96: b"9", 128: b"7"}
CORE = ("cavern-research-status", "cavern-gouraud-profile", "cavern-strip-profile")
POSE_FIELDS = ("x", "y", "z", "heading", "pitch", "speed")
VIEWS = {"A": (3.5, 16.5, 1.571, 0.03), "B": (11.5, 16.5, 0, 0.1),
         "C": (24.5, 16.5, 1.571, 0.18), "E": (4.5, 4.5, 0.7854, 0.06), "F": (52.5, 16.5, 1.571, 0.03), "G": (84.5, 14.5, 3.1416, -0.06)}

def request(s):
    s.reset_input_buffer()
    s.write(b"?")
    out = {}
    deadline = time.monotonic() + 3
    while time.monotonic() < deadline:
        try:
            row = json.loads(s.readline())
            out[row["type"]] = row
        except (UnicodeError, ValueError, KeyError, TypeError):
            continue
        if all(k in out for k in CORE):
            return tuple(out[k] for k in CORE)
    raise RuntimeError("Nightwood status did not arrive")

def check_modes(d, g, p, cap):
    return (d["vertex_light_last_present"], d["projection_parallel_last_present"],
            p["projection_banded_last_present"], g["corner_cache"], g["job_rows"],
            g["surface_last_present"], g["lcd_hz"], g["draw_cells_presented"]) == (
                True, True, True, True, 4, 32, 40_000_000, cap)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="Serial port already running Nightwood firmware")
    parser.add_argument("--view", choices=list(VIEWS), action="append")
    parser.add_argument("--cap", choices=[128, 96, 64, 32, 24, 18, 12], type=int, action="append")
    parser.add_argument("--seconds", type=float, default=3)
    parser.add_argument("--out", type=Path, default=Path("nightwood-range.json"))
    args = parser.parse_args()
    if not 1 <= args.seconds <= 60 or args.out.exists():
        parser.error("require 1–60 second windows and a new output path")
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = args.port, 115200, .12
    s.dtr = s.rts = False
    s.open()
    rows = []
    ready = False
    try:
        d, g, p = request(s)
        if not g.get("nightwood") or not check_modes(d, g, p, g.get("draw_cells_presented")):
            raise RuntimeError("Start the Nightwood target with its default renderer; no mode changes made")
        # Cap is ephemeral. Repositioning is constrained to authored diagnostic views.
        ready = True
        for view in args.view or ["A", "B", "C", "E"]:
            s.write(view.encode())
            time.sleep(.4)
            reference = None
            for cap in args.cap or [32, 24, 18, 12]:
                for mode in (48, cap, cap, 48):
                    s.write(CAPS[mode])
                    time.sleep(.4)
                    a, ag, ap = request(s)
                    start = time.monotonic()
                    time.sleep(args.seconds)
                    b, bg, bp = request(s)
                    elapsed = time.monotonic() - start
                    pose = tuple(a[k] for k in POSE_FIELDS)
                    if reference is None:
                        reference = pose
                    listed = VIEWS[view]
                    close = all(abs(pose[i] - value) <= .003 for i, value in zip((0, 2, 3, 4), listed))
                    matched = (close and reference == pose == tuple(b[k] for k in POSE_FIELDS)
                               and pose[-1] == 0 and b["frame_ray_steps"] == a["frame_ray_steps"]
                               and check_modes(a, ag, ap, mode) and check_modes(b, bg, bp, mode))
                    row = dict(view=view, pair=cap, distance=mode, pose=pose, matched=matched,
                               elapsed=elapsed, frames=b["frames"]-a["frames"],
                               fps=(b["frames"]-a["frames"])/elapsed, ray_steps=b["frame_ray_steps"],
                               projection_us=b["projection_us"], last_interval_us=b["completed_interval_us"],
                               dma_wait_us=b["display_transfer_wait_us"],
                               input_drops=b["input_drops"]-a["input_drops"])
                    rows.append(row)
                    print(json.dumps(row), flush=True)
                    if not matched:
                        raise RuntimeError(f"Unmatched view or mode in {view}/{mode}; stop and keep the evidence")
    finally:
        try:
            if ready:
                s.write(b"0")
                time.sleep(.25)
        finally:
            s.close()
            groups = defaultdict(list)
            for row in rows:
                if row["matched"]:
                    groups[(row["view"], row["pair"], row["distance"])].append(row["fps"])
            summary = [{"view": view, "pair": pair, "distance": distance, "windows": len(values),
                        "median_fps": median(values)} for (view, pair, distance), values in groups.items()]
            with args.out.open("x", encoding="utf-8") as f:
                json.dump(dict(windows=rows, summary=summary), f, indent=2)

if __name__ == "__main__":
    main()
