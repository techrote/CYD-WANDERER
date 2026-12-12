"""Bench the three geometric paths on the already-flashed Shape Lab, no writes to flash."""
import argparse
import json
import time
from pathlib import Path

from nightwood_range_bench import CAPS, POSE_FIELDS, check_modes, request, serial

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--cap", type=int, choices=[48, 64, 96, 128], default=64)
    parser.add_argument("--seconds", type=float, default=3)
    parser.add_argument("--out", type=Path, default=Path("shape-bench.json"))
    a = parser.parse_args()
    if not 1 <= a.seconds <= 30 or a.out.exists():
        parser.error("use a new output path and a 1–30 second sampling window")
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = a.port, 115200, .12
    s.dtr = s.rts = False
    s.open()
    rows = []
    ready = False
    try:
        d, g, p = request(s)
        if not g.get("shape_lab") or not check_modes(d, g, p, g.get("draw_cells_presented")):
            raise RuntimeError("Not the expected Shape Lab firmware or renderer settings; nothing changed")
        ready = True
        s.write(b"H" + CAPS[a.cap])
        time.sleep(.5)
        ref = None
        for command, mode in [(b"K",0),(b"V",1),(b"M",2),(b"M",2),(b"V",1),(b"K",0)]:
            s.write(command)
            time.sleep(.5)
            x, xg, xp = request(s)
            start = time.monotonic()
            time.sleep(a.seconds)
            y, yg, yp = request(s)
            elapsed = time.monotonic() - start
            pose = tuple(x[k] for k in POSE_FIELDS)
            if ref is None:
                ref = pose
            exact = (abs(pose[0]-55.5)<.004 and abs(pose[2]-15.7)<.004 and abs(pose[4]-.04)<.004
                     and ref==pose==tuple(y[k] for k in POSE_FIELDS) and pose[-1]==0
                     and xg["geometry_presented"]==yg["geometry_presented"]==mode
                     and (yg["shape_checks"]>0)==bool(mode)
                     and check_modes(x,xg,xp,a.cap) and check_modes(y,yg,yp,a.cap))
            row = dict(mode=mode, range=a.cap, matched=exact, pose=pose, elapsed=elapsed,
                       fps=(y["frames"]-x["frames"])/elapsed,
                       ray_steps=y["frame_ray_steps"], shape_checks=yg["shape_checks"],
                       projection_us=y["projection_us"], dma_wait_us=y["display_transfer_wait_us"],
                       input_drops=y["input_drops"]-x["input_drops"])
            rows.append(row)
            print(json.dumps(row), flush=True)
            if not exact:
                raise RuntimeError("Camera or rendering changed; discard this paired comparison")
    finally:
        try:
            if ready:
                s.write(b"HK0")
                time.sleep(.3)
        finally:
            s.close()
            with a.out.open("x", encoding="utf-8") as f:
                json.dump(rows, f, indent=2)

if __name__ == "__main__":
    main()
