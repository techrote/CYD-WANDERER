"""Capture/validate the Roofed Atlas A/B path on a running CYD (no flash/reset)."""
import argparse
import json
import math
from pathlib import Path
from statistics import median
import time


def validate(lines):
    results = {}
    headers = {}
    for line in lines:
        p = line.split()
        if p[:2] == ["ROUTE", "PASS"]:
            _, _, i, orientation, hz, drops, aborts = p
            assert i not in headers, p
            headers[i] = (orientation, int(hz), int(drops), int(aborts))
        elif p[:1] == ["R"] and len(p) == 10:
            _, run, frame, state, rays, steps, projection, present, interval, collisions = p
            d = results.setdefault(run, {})
            assert int(frame) not in d, p
            d[int(frame)] = dict(state=state, rays=int(rays), steps=int(steps),
                                 projection=int(projection), present=int(present),
                                 interval=int(interval), collisions=int(collisions))
    assert set(headers) == set(results) == set("0123"), (headers, results.keys())
    assert [headers[k] for k in "0123"] == [(x, 80000000, 0, 0) for x in "PLLP"], headers
    poses = set()
    for i in range(70):
        group = [results[k][i] for k in "0123"]
        assert len({(v["state"], v["rays"], v["collisions"]) for v in group}) == 1, (i, group)
        poses.add(group[0]["state"])
        assert all(r["present"] > 0 and r["projection"] > 0 and (i == 0 or r["interval"] > 0)
                   for r in group)
    assert len(poses) == 70
    assert all(len(results[k]) == 70 for k in "0123")
    assert {v["rays"] for v in results["0"].values()} == {76800, 19200, 8560}
    summary = {}
    for ori, runs in [("portrait", "03"), ("landscape", "12")]:
        summary[ori] = {}
        for tier, rays in [("native", 76800), ("half", 19200), ("third", 8560), ("mixed", None)]:
            rows = [v for k in runs for i, v in results[k].items()
                    if i and (rays is None or v["rays"] == rays)]
            def stats(m):
                x = sorted(v[m] for v in rows)
                return {"p50_ms": median(x) / 1000, "p95_ms": x[math.ceil(len(x) * .95)-1] / 1000}
            times = stats("interval")
            summary[ori][tier] = dict(n=len(rows), interval=times, projection=stats("projection"),
                                      present=stats("present"), fps=1_000_000/(
                                          sum(v["interval"] for v in rows)/len(rows)),
                                      mean_steps=sum(v["steps"] for v in rows)/len(rows))
    out = {"summary": summary, "collisions": results["0"][69]["collisions"], "headers": headers}
    return out


def capture(port, dest):
    import serial
    with serial.Serial(port=None, baudrate=115200, timeout=.2, write_timeout=1) as ser:
        ser.dtr = ser.rts = False
        ser.port = port
        ser.open()
        ser.reset_input_buffer()
        ser.write(b"Q")
        deadline = time.monotonic() + 115
        with dest.open("w", encoding="utf-8") as log:
            while time.monotonic() < deadline:
                line = ser.readline().decode("utf-8", "replace").strip()
                if not line:
                    continue
                log.write(line + "\n")
                log.flush()
                if line == "ROUTE DONE":
                    return
                if line == "ROUTE CANCELLED":
                    raise RuntimeError("Device cancelled the route")
        raise TimeoutError("The orientation route did not finish")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port")
    ap.add_argument("--log", type=Path, required=True)
    ap.add_argument("--json", type=Path)
    a = ap.parse_args()
    if a.port:
        capture(a.port, a.log)
    lines = a.log.read_text(encoding="utf-8-sig").splitlines()
    assert "ROUTE DONE" in lines, "Missing route completion marker"
    p = json.dumps(validate(lines), indent=2) + "\n"
    if a.json:
        a.json.write_text(p, encoding="utf-8")
    print(p, end="")


if __name__ == "__main__":
    main()

