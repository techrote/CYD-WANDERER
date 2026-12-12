"""Same-board Crystal Run comparison. Uses COM9 only and never writes flash."""
import argparse
import json
import statistics
import time
from pathlib import Path

import serial

TYPES=("cavern-research-status","cavern-gouraud-profile","cavern-interlace","cavern-raster")
POSE=("x","y","z","heading","pitch","speed")
RASTERS=(("full",b"O",19200,76800,30),("noise",b"D",9600,76800,30),
         ("half-height",b"L",9600,76800,30),("native",b"N",76800,76800,30),
         ("interlace",b"I",9600,38400,60))

def request(s):
    s.write(b"?")
    out={}
    deadline=time.monotonic()+7
    while time.monotonic()<deadline:
        try:
            row=json.loads(s.readline());out[row["type"]]=row
        except (ValueError,KeyError,TypeError,UnicodeError):
            continue
        if all(k in out for k in TYPES):
            return tuple(out[k] for k in TYPES)
    raise RuntimeError("Crystal Run raster telemetry missing")

def clock_check(s):
    s.write(b"8")
    until=time.monotonic()+35
    while time.monotonic()<until:
        try:
            x=json.loads(s.readline())
            if x["type"]=="cavern-spi-probe":
                return x
        except (ValueError,KeyError,TypeError,UnicodeError):
            pass
    raise RuntimeError("Clock probe did not report a result")

def check(status,name,samples,pixels,windows,hz):
    d,g,fields,r=status
    selected=r["presented"]
    assert (selected.startswith("noise-") if name=="noise" else selected==("full" if name=="interlace" else name)), "Requested renderer was not presented"
    assert (fields["last_field"]>=0)==(name=="interlace")
    assert (r["samples"],fields["pixels"],fields["windows"],fields["field_failures"])==(samples,pixels,windows,0)
    assert (g["lcd_hz"],g["geometry_presented"],g["draw_cells_presented"],g["surface_last_present"])==(hz,3,64,32)
    assert d["vertex_light_last_present"]
    assert tuple(d[k] for k in ("x","y","z","speed"))==(62.5,1.0,14.5,0.0)
    return d,fields,r

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out",type=Path,default=Path("com9-020-raster-ab.json"))
    ap.add_argument("--try-80",action="store_true")
    a=ap.parse_args()
    if a.out.exists():
        ap.error("choose a fresh evidence path")
    s=serial.Serial();s.port="COM9";s.baudrate=115200;s.timeout=.18;s.dtr=s.rts=False
    s.open();report={"rows":[]};admitted=False
    try:
        request(s);admitted=True
        for hz in (40000000,80000000) if a.try_80 else (40000000,):
            if hz==40000000:
                s.write(b"4")
            else:
                probe=clock_check(s);report["spi_probe"]=probe;print(json.dumps(probe),flush=True)
                if probe["active_hz"]!=hz:
                    break
            s.write(b"H6J")
            for name,cmd,samples,pixels,windows in RASTERS:
                s.write(cmd); time.sleep(1.55 if name=="native" else .45)
                d,_,r=check(request(s),name,samples,pixels,windows,hz)
                t=time.monotonic();time.sleep(2.1 if name=="native" else 1.15)
                e,f,q=check(request(s),name,samples,pixels,windows,hz)
                dt=time.monotonic()-t
                assert tuple(d[k] for k in POSE)==tuple(e[k] for k in POSE)
                n=e["frames"]-d["frames"];assert n>0
                row=dict(mode=name,hz=hz,frames=n,seconds=round(dt,6),presents_s=round(n/dt,3),
                         per_pixel_update_s=round(n/dt/(2 if name in ("noise","interlace") else 1),3),
                         samples=samples,pixels=pixels,windows=windows,ray_steps=e["frame_ray_steps"],
                         projection_us=q["projection_us"],conversion_us=q["conversion_us"],
                         submit_us=q["submit_us"],dma_wait_us=q["dma_wait_us"],
                         spi_ownership_us=q["spi_ownership_us"],input_drops=e["input_drops"]-d["input_drops"])
                report["rows"].append(row);print(json.dumps(row),flush=True)
    finally:
        try:
            if admitted:
                s.write(b"4AD");time.sleep(.35) # Hand back at spawn, with the noise audition on at known 40 MHz.
        finally:
            s.close()
            a.out.write_text(json.dumps(report,indent=2)+"\n")

if __name__=="__main__":
    main()
