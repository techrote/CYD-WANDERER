#!/usr/bin/env python3
"""Owner-local bounded capture and offline byte verification, never flash/reset.

Python 3.10+. All commands except explicitly confirmed capture are offline.
Raw flash dumps stay local. Receipt provenance is owner-attested, not remotely
authenticated. Capture sends only '?' to a single explicitly chosen serial port.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import math
import re
import statistics
import struct
import sys
import time
import zipfile
from pathlib import Path, PurePosixPath

REPO = "techrote/CYD-WANDERER"
COMMIT = "ef91b4449745d3366a6ba6ab213474d2aff6b970"
TREE = "2fbf423d816f70c12178334fe83c131468c37512"
KIT_SHA = "ba1a2822da4a410fa4002123a2ed4d0a09b2d48a0af6d9e60873d33f5a0cdf3c"
SOURCE_SHA = "aef9f485029f5f66b7d25d07e230312e6f46bf845eda5ad5880d5ee25e37a553"
TABLE_SHA = "148b959cbff1c38aa8e1d5c0ba9d612c54997b945e56a63f41223eef650653a1"
BOOT_SHA = "3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8"
OLD_SPAN_SHA = "9e5787d706d9222c00b2d55ead67a2ad5f3f0bf1798d02acbb38912d1bae763b"
OLD_APP_SHA = "81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0"
FLASH_BYTES, SLOT, SLOT_BYTES = 0x400000, 0x10000, 0x140000
SELECTED = {"crystal-run": "combined", "atlas": "combined-ablation", "nightwood": "combined-ablation"}
ARMS = {
 "crystal-run": ("scalar", "empty", "u-table", "combined", "combined-ablation"),
 "atlas": ("scalar", "empty", "mixed-dda", "combined", "combined-ablation"),
 "nightwood": ("scalar", "empty", "u-table", "combined", "combined-ablation"),
}
APP_HASH = {
 ("crystal-run","empty"): "ac0ab79fee13c3deb66a087e6a05d5758967bc25232df51293d08e2e029bcd65",
 ("crystal-run","combined"): "11e736b47c9c00040e4bda6edb543f69aa8d9ab232d147c8007de51aa20853d8",
 ("atlas","empty"): "c2540b933bedcb3839a74c569048263b6ee28528a5dda8f09bcc06d917160aac",
 ("atlas","combined-ablation"): "a602c538eff6ce9c5d8d4ea15b86c4fb25608177a472b66a3565059f28803fc2",
 ("nightwood","empty"): "5faa2e2569fb99a526350f8e26e3ca1368a8ac1dbc542e2721b6d0ba07dc3c33",
 ("nightwood","combined-ablation"): "68530d9e8fbc575b363e5841cfd068292a6a13d99d8267c545851de4b5934dee",
}
# Order x, feet, z, heading, pitch, speed. Atlas reset pose; named forest
# viewpoints elsewhere. Atlas supports neither range64/128 nor A/H commands.
CASES = {
 "crystal-run": {"A64": (64,(4.5,1,14.5,1.5708,.12,0)),
                 "H64": (64,(62.5,1,14.5,1.2881,.14,0)),
                 "A128":(128,(4.5,1,14.5,1.5708,.12,0)),
                 "H128":(128,(62.5,1,14.5,1.2881,.14,0))},
 "atlas": {"spawn24":(24,(4.5,1,4.5,1.5708,0,0)),
           "spawn48":(48,(4.5,1,4.5,1.5708,0,0))},
 "nightwood": {"A64":(64,(3.5,1,16.5,1.5708,.03,0)),
               "G96":(96,(84.5,1,14.5,3.1416,-.06,0))},
}
POSE_KEYS = ("x","y","z","heading","pitch","speed")
WARMUPS, RETAINED, QUIET = 3, 20, 2.8
REQUIRED = {"cavern-research-status","cavern-gouraud-profile","cavern-strip-profile",
 "cavern-raster","cavern-research-save","roofed-lab-stages","roofed-lab-memory"}
METRICS = ("projection_us","conversion_us","present_us","completed_interval_us",
 "display_transfer_wait_us","submit_us","dma_wait_us","spi_ownership_us",
 "row_worker_join_us","projection_worker_join_us","job_wall_us_max",
 "input_gap_ms_max","input_drops","dropped_ticks","internal_free","internal_min_free",
 "internal_largest","dma_free","dma_min_free","dma_largest","loop_stack_highwater_bytes",
 "worker_stack_highwater_bytes","frame_ray_steps","max_ray_steps","shape_checks")

def require(ok, reason):
    if not ok: raise ValueError(reason)
def sha(b): return hashlib.sha256(b).hexdigest()
def fingerprint(obj): return sha(json.dumps(obj,sort_keys=True).encode())
def no_duplicates(pairs):
    out={}
    for k,v in pairs:
        require(k not in out,"duplicate JSON key "+k);out[k]=v
    return out
def decode_json(s):
    return json.loads(s,object_pairs_hook=no_duplicates,parse_constant=lambda x: (_ for _ in ()).throw(ValueError("nonfinite "+x)))
def load(p): return decode_json(Path(p).read_text(encoding="utf-8"))
def save(p,value):
    p=Path(p)
    # No overwrites of evidence, even failed sessions.
    with p.open("x",encoding="utf-8") as f: json.dump(value,f,indent=2,allow_nan=False);f.write("\n")
def number(v): return type(v) in (int,float) and math.isfinite(v)
def whole(v): return type(v) is int and v>=0
def environment(scene,arm): return "cyd-cavern-"+scene+"-lab-"+arm

def image_extent(b,offset=0):
    h=b[offset:offset+24]
    require(len(h)==24 and h[0]==0xe9 and 1<=h[1]<=16,"bad ESP image header")
    require(struct.unpack_from("<H",h,12)[0]==0,"not classic ESP32 image")
    require(h[23] in (0,1),"unsupported appended-hash flag")
    pos=offset+24;cs=0xef
    for _ in range(h[1]):
        require(pos+8<=len(b),"truncated segment header")
        _,n=struct.unpack_from("<II",b,pos);pos+=8
        require(n%4==0 and pos+n<=len(b),"invalid segment extent")
        for x in b[pos:pos+n]:cs^=x
        pos+=n
    end=offset+((pos-offset)|15)
    require(end<len(b) and b[end]==cs,"ESP checksum mismatch")
    if h[23]:
        require(end+33<=len(b) and sha(b[offset:end+1])==b[end+1:end+33].hex(),"appended SHA mismatch")
        end+=32
    return end+1-offset

def kit(path):
    raw=Path(path).read_bytes()
    require(sha(raw)==KIT_SHA,"not the frozen official app-only ZIP; no substituted rebuilds")
    out={}
    with zipfile.ZipFile(path) as z:
        names=z.namelist()
        require(len(names)==len(set(names)) and len(names)==106 and z.testzip() is None,"ZIP inventory/CRC")
        for n in names:
            p=PurePosixPath(n);require(not p.is_absolute() and ".." not in p.parts and "\\" not in n,"unsafe archive member")
        for scene,arms in ARMS.items():
            for arm in arms:
                env=environment(scene,arm);p="app-only-matched/"+env+"/"
                b=z.read(p+"firmware.bin");r=decode_json(z.read(p+"build-receipt.json"))
                i=decode_json(z.read(p+"identity.json"));res_raw=z.read(p+"resources.json");res=decode_json(res_raw)
                require(r["commit"]==COMMIT and r["tree"]==TREE and r["dirty"] is False and r["environment"]==env,"source/tree/arm mismatch")
                require(r["source_sha256"]==SOURCE_SHA==fingerprint(r["inputs"]) and SOURCE_SHA.encode() in b,"source fingerprint mismatch")
                require(r["installed_source_inputs_sha256"]==fingerprint(r["installed_source_inputs"]),"dependency fingerprint mismatch")
                require(r["build_environment_sha256"]==fingerprint(r["build_environment"]),"flags fingerprint mismatch")
                require(i["environment"]==env and i["linked_output_hashes"]["firmware.bin"]==sha(b)==r["outputs"]["firmware.bin"] and i["app_bytes"]==len(b),"app receipt mismatch")
                require(r["outputs"]["partitions.bin"]==TABLE_SHA and r["outputs"]["bootloader.bin"]==BOOT_SHA,"different linked layout")
                require(sha(res_raw)==r["outputs"]["resources.json"] and res["elf_sha256"]==r["outputs"]["firmware.elf"],"resource receipt mismatch")
                require(res["render_dimensions"]==[320,240] and res["fresh_default_world_samples"]==76800 and res["compiler_sizeof"]["dma_strip_bytes"]==5120,"wrong render target")
                require(r["qualification"]["physical_operations"]==[] and not r["qualification"]["psram_required"],"wrong qualification scope")
                require(len(b)<SLOT_BYTES and image_extent(b)==len(b),"invalid app extent")
                require(("CAVERN_LAB_NATIVE_DEFAULT=1" in r["build_environment"]["expanded_definitions"]) and r["qualification"]["cpu_hz"]==240000000 and r["qualification"]["lcd_spi_hz"]==40000000,"wrong clocks/native default")
                if (scene,arm) in APP_HASH:require(sha(b)==APP_HASH[scene,arm],"selected app hash differs")
                out[scene,arm]=(b,r,res)
        require(len(out)==15 and len({sha(v[0]) for v in out.values()})==15,"arm identities not unique")
    return out

def full_dump(path):
    b=Path(path).read_bytes()
    require(len(b)==FLASH_BYTES,"need exact 4MiB full flash readback, not an app-only dump")
    return b
def protected_hash(b): return sha(b[:SLOT]+b[SLOT+SLOT_BYTES:])
def verify_layout(b):
    # ESP-IDF default gen_esp32part.py output is 0xC00; digest from every
    # linked build receipt, not guessed from the historic address.
    require(sha(b[0x8000:0x8c00])==TABLE_SHA,"installed partition bytes differ; HOLD")
    rows=[]
    for p in range(0x8000,0x8c00,32):
        tag,typ,sub,off,size,label,flags=struct.unpack_from("<HBBII16sI",b,p)
        if tag==0xebeb:
            require(b[p+16:p+32]==hashlib.md5(b[0x8000:p]).digest(),"partition MD5 mismatch")
            break
        require(tag==0x50aa and off+size<=FLASH_BYTES and size>0,"partition record invalid")
        rows.append((typ,sub,off,size,label.split(b"\0",1)[0].decode("ascii"),flags))
    require((0,0x10,SLOT,SLOT_BYTES,"app0",0) in rows,"app0 layout mismatch")
    n=image_extent(b,0x1000)
    # Exact known bootloader bytes only. A different compatible bootloader
    # is NOT proved incompatible, but needs a separate compatibility review.
    require(sha(b[0x1000:0x1000+n])==BOOT_SHA,"installed bootloader hash differs; separate review required")
    require(image_extent(b,SLOT)<=SLOT_BYTES,"prior app exceeds slot")
    return rows

def boot_evidence(path,expect_source=None):
    raw=Path(path).read_bytes()
    text=raw.decode("utf-8",errors="replace")
    # Only the latest observed boot epoch is eligible. An earlier app0 line
    # cannot prove the slot after a subsequent reset or app1 selection.
    last_slot=None;sources=[]
    for line in text.splitlines():
        if re.search(r"rst:0x|Guru Meditation|Brownout|watchdog reset",line,re.I):
            last_slot=None;sources=[]
        match=re.search(r"Loaded app from partition at offset\s+(0x[0-9a-f]+)\b",line,re.I)
        if match:last_slot=int(match.group(1),16);sources=[]
        if line.startswith('{"type":"cavern-source"'):
            sources.append(decode_json(line)["sha256"])
    require(last_slot==SLOT,"no app0 selection in latest observed boot epoch")
    if expect_source:require(sources and sources[-1]==expect_source,"current boot source fingerprint missing or wrong")
    return sha(raw)

def preflight(archive,before,repeat,boot,mac,port,role,old_span=None):
    kit(archive);b=full_dump(before);b2=full_dump(repeat)
    require(b==b2,"two full pre-test dumps are not byte-identical")
    verify_layout(b)
    require(re.fullmatch(r"(?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}",mac),"explicit owner-observed ROM MAC required")
    require(port and not any(c.isspace() for c in port),"explicit verified port required")
    old=None
    if role=="historical":
        require(old_span is not None,"historical board: exact outstanding pre-lab rollback bytes required")
        old=Path(old_span).read_bytes()
        require(0<len(old)<=SLOT_BYTES and sha(old)==OLD_SPAN_SHA,"wrong historical rollback span")
        require(b[SLOT:SLOT+len(old)]==old,"historic rollback has not been restored and verified")
        n=image_extent(b,SLOT)
        require(sha(b[SLOT:SLOT+n])==OLD_APP_SHA,"historical rollback app identity differs")
    else: require(role=="separate" and old_span is None,"separate board must be explicitly identified")
    return {"format":1,"kind":"local-preflight","physical_run":False,"owner_attested":True,
     "board":"ESP32-2432S028R","board_token":sha(mac.lower().encode()),"port":port,
     "role":role,"historical_rollback_verified":role=="historical","boot_log_sha256":boot_evidence(boot),
     "full_before_sha256":sha(b),"slot_before_sha256":sha(b[SLOT:SLOT+SLOT_BYTES]),
     "protected_sha256":protected_hash(b),"kit_sha256":KIT_SHA,
     "source_commit":COMMIT,"source_tree":TREE,
     "note":"Verifies supplied bytes only. Local operator attests ROM identity, boot log and provenance. No actual restore/write performed by this tool."}

def arm_check(archive,lease,before,readback,boot,scene,arm):
    require(lease["kind"]=="local-preflight" and lease["kit_sha256"]==KIT_SHA,"missing local preflight")
    require(lease["role"]=="separate" or lease["historical_rollback_verified"] is True,"unresolved historic rollback")
    a=full_dump(before);b=full_dump(readback);require(sha(a)==lease["full_before_sha256"],"wrong pre-test snapshot")
    verify_layout(a);verify_layout(b)
    require(protected_hash(a)==protected_hash(b)==lease["protected_sha256"],"non-app flash bytes changed; HOLD")
    # Do not accept a matching embedded source SHA as proof of arm.
    app,receipt,res=kit(archive)[scene,arm]
    require(b[SLOT:SLOT+len(app)]==app,"installed app readback differs from exact selected arm")
    require(image_extent(b,SLOT)==len(app),"installed image length differs")
    return {"format":1,"kind":"local-arm-readback","physical_run":False,"owner_attested":True,
     "board_token":lease["board_token"],"port":lease["port"],"scene":scene,"arm":arm,"app_sha256":sha(app),
     "readback_sha256":sha(b),"full_before_sha256":sha(a),"protected_sha256":protected_hash(a),
     "boot_log_sha256":boot_evidence(boot,SOURCE_SHA),"kit_sha256":KIT_SHA,"source_sha256":SOURCE_SHA}

def validate_snapshot(rows,scene,arm,case):
    require(REQUIRED<=set(rows),"incomplete status group")
    s=rows["cavern-research-status"];g=rows["cavern-gouraud-profile"];r=rows["cavern-raster"]
    p=rows["cavern-strip-profile"];m=rows["roofed-lab-memory"];w=rows["roofed-lab-stages"];sv=rows["cavern-research-save"]
    range_,pose=CASES[scene][case]
    exact=[(r,"requested","native"),(r,"presented","native"),(r,"samples",76800),(r,"adaptive",False),(r,"edge_rays",0),
     (s,"flat_shading_last_present",False),(s,"vertex_light_last_present",True),(s,"hudless_last_present",True),
     (s,"projection_parallel_requested",True),(s,"projection_parallel_last_present",True),(s,"row_parallel",True),
     (s,"worker_ready",True),(s,"projection_jobs_last_present",60),(s,"projection_service_legacy",False),
     (g,"corner_cache",True),(g,"job_rows",4),(g,"surface_requested",32),(g,"surface_last_present",32),
     (g,"scan_span_pixels",0),(g,"geometry_requested",3 if scene=="crystal-run" else 0),
     (g,"geometry_presented",3 if scene=="crystal-run" else 0),(g,"draw_cells_requested",range_),
     (g,"draw_cells_presented",range_),(g,"lcd_hz",40000000),(g,"nightwood",scene!="atlas"),
     (g,"shape_lab",scene=="crystal-run"),(m,"cpu_hz",240000000),(m,"display_hz",40000000),
     (p,"projection_banded_last_present",True),(p,"present_includes_projection",True),(p,"projection_strips",30),
     (w,"projection_worker_jobs",60)]
    for obj,k,v in exact:require(type(obj[k]) is type(v) and obj[k]==v,"profile mismatch "+k+": "+repr(obj[k]))
    if scene=="crystal-run":
        f=rows["cavern-interlace"];require(f["last_field"]==-1 and f["requested"] is False and f["pixels"]==76800,"interlaced or incomplete frame")
    coords=tuple(s[k] for k in POSE_KEYS)
    require(all(number(v) for v in coords) and all(abs(v-t)<=.0002 for v,t in zip(coords,pose)),"stationary pose mismatch")
    require(s["projection_us"]==r["projection_us"],"mixed-frame status projection time")
    require(s["worker_stack_highwater"]==m["worker_stack_highwater_bytes"],"mixed-frame worker report")
    merged={**s,**g,**r,**p,**w,**m}
    for k in METRICS:require(whole(merged[k]),"invalid metric "+k)
    for k in ("projection_us","present_us","completed_interval_us"):require(merged[k]>0,"no completed timing "+k)
    require(whole(s["frames"]) and whole(s["ticks"]) and s["frames"]>0,"bad completed frame identity")
    for obj,k in [(s,"complete"),(sv,"ready"),(sv,"pending"),(sv,"restored")]:require(type(obj[k]) is bool,"bad status field "+k)
    require(whole(sv["verified_writes"]) and whole(sv["error"]),"invalid save status")
    if arm!="scalar":
        pref=rows["cavern-empty-prefix"]
        require(whole(pref["prefix_events"]) and pref["logical_events"]==s["frame_ray_steps"] and pref["prefix_events"]+pref["scalar_events"]==pref["logical_events"],"prefix witness mismatch")
    else:require("cavern-empty-prefix" not in rows,"scalar arm reports prefix")
    return {"frame":s["frames"],"ticks":s["ticks"],"pose":coords,"complete":s["complete"],
      "native_aborts":r["native_aborts"],"field_failures":rows.get("cavern-interlace",{}).get("field_failures",0),
      "save_writes":sv["verified_writes"],"save_error":sv["error"],"save_pending":sv["pending"],
      "prefix_events":rows.get("cavern-empty-prefix",{}).get("prefix_events",0),
      **{k:merged[k] for k in METRICS}}

def validate_sequence(items,scene,arm,case,strict=True):
    require(len(items)==WARMUPS+RETAINED,"wrong warmup/retained population")
    rows=[validate_snapshot(x["status"],scene,arm,case) for x in items]
    for a,b in zip(rows,rows[1:]):
        require(b["frame"]>a["frame"] and b["ticks"]>=a["ticks"],"duplicate/decreasing frames or reset")
        for key in ("dropped_ticks","input_drops","native_aborts","field_failures","save_writes"):
            require(b[key]>=a[key],"counter reset "+key)
        for key in ("frame_ray_steps","max_ray_steps","shape_checks","complete"):
            require(b[key]==a[key],"stationary workload changed "+key)
    for item in items:
        require(number(item["query_s"]) and number(item["received_s"]) and 0<=item["received_s"]-item["query_s"]<=13,"invalid bounded query interval")
    for a,b in zip(items,items[1:]):
        require(b["query_s"]-a["received_s"]>=QUIET-.01,"quiet interval violated")
    return rows[WARMUPS:]

def capture_window(query,scene,arm,case,clock=time.monotonic,sleep=time.sleep):
    # One status query at a time, quiet *after complete response*, including
    # the first warmup. No retries on malformed response/reset; preserve logs.
    items=[]
    for _ in range(WARMUPS+RETAINED):
        sleep(QUIET);t=clock();rows,raw=query();received=clock()
        item={"query_s":t,"received_s":received,"status":rows,"raw":raw};items.append(item)
        validate_snapshot(rows,scene,arm,case)
        if len(items)>1:
            require(rows["cavern-research-status"]["frames"]>items[-2]["status"]["cavern-research-status"]["frames"],"duplicate/decreasing frame ID")
    validate_sequence(items,scene,arm,case)
    return items

def read_group(ser,raw,deadline):
    rows={};buf=bytearray()
    while time.monotonic()<deadline:
        byte=ser.read(1)
        if not byte:continue
        buf+=byte
        require(len(buf)<=8192 and len(raw)<128,"oversized status response")
        if byte!=b"\n":continue
        line=bytes(buf).decode("utf-8",errors="replace").strip();buf.clear();raw.append(line)
        if not line:continue
        require(not re.search(r"rst:0x|Guru Meditation|watchdog|Brownout|CYD-CAVERN ERROR",line,re.I),"reset or fault while collecting")
        if not line.startswith("{"):raise ValueError("unexpected console line during quiet status")
        obj=decode_json(line);kind=obj["type"]
        require(kind not in rows,"duplicate status record "+kind)
        rows[kind]=obj
        if kind=="roofed-lab-memory":
            require(REQUIRED<=set(rows),"incomplete or stale status group")
            return rows
    raise TimeoutError("bounded status deadline expired")

def collect(args):
    lease=load(args.lease);scene=args.scene;case=args.case
    require(case in CASES[scene],"unsupported case for scene")
    order=args.order;arm="empty" if order[args.block]=="A" else SELECTED[scene]
    proof=arm_check(args.kit,lease,args.before,args.readback,args.boot_log,scene,arm)
    require(args.port==lease["port"]==proof["port"],"port differs from lease")
    require(not Path(args.out).exists(),"refusing to overwrite prior capture")
    print("Owner-local query-only capture:",scene,case,"block",args.block+1,order[args.block],arm)
    print("Actual readback bytes verified offline. Operator must confirm current connection is the same board/app, active slot app0, and pose prepared. Port open may pulse DTR/RTS on some drivers. No flash/reset commands will be sent.")
    if input("Type CAPTURE "+args.port+" to open that port: ").strip()!="CAPTURE "+args.port:
        raise ValueError("capture cancelled")
    import serial
    raw=[];items=[];record={"format":1,"kind":"owner-local-sampled-status","scene":scene,"case":case,"order":order,
      "block":args.block,"arm":arm,"arm_proof":proof,"warmups":WARMUPS,"retained":RETAINED,"quiet_seconds":QUIET,
      "physical_provenance":"operator-attested; supplied readbacks and logs checked","capture_complete":False}
    ser=serial.Serial(port=None,baudrate=115200,timeout=.2,write_timeout=1,rtscts=False,dsrdtr=False,xonxoff=False)
    ser.dtr=False;ser.rts=False;ser.port=args.port
    try:
        ser.open()
        # Drain only stale startup/status text before the first query; no
        # render commands, reset, bootloader or flashing operation.
        ser.reset_input_buffer()
        for _ in range(WARMUPS+RETAINED):
            time.sleep(QUIET)
            q=time.monotonic()
            require(ser.write(b"?")==1,"status request not written")
            local=[]
            try:rows=read_group(ser,local,q+12)
            finally:raw.extend(local)
            item={"query_s":q,"received_s":time.monotonic(),"status":rows,"raw":local}
            items.append(item);validate_snapshot(rows,scene,arm,case)
            if len(items)>1:require(rows["cavern-research-status"]["frames"]>items[-2]["status"]["cavern-research-status"]["frames"],"duplicate/decreasing frames")
        validate_sequence(items,scene,arm,case)
        record["capture_complete"]=True
    except BaseException as e:
        record["failure"]=type(e).__name__+": "+str(e);raise
    finally:
        ser.close();record["items"]=items;record["serial_lines"]=raw
        save(args.out,record)
    print("Saved quiet observed presents (not consecutive optical frames):",args.out)

def dist(a):
    a=sorted(a)
    q=lambda p:a[max(0,math.ceil(len(a)*p)-1)]
    return {"n":len(a),"p50":statistics.median(a),"observed_p95":q(.95),"observed_p99":q(.99),"max":max(a),"min":min(a)}
def analyze(records):
    require(len(records)==4 and sorted(x["block"] for x in records)==list(range(4)),"require all four ABBA/BAAB blocks")
    records=sorted(records,key=lambda x:x["block"]);first=records[0];scene=first["scene"];case=first["case"];order=first["order"]
    require(order in ("ABBA","BAAB"),"unbalanced arm order")
    groups={"A":[],"B":[]};blocks=[]
    identity_fields=("board_token","port","full_before_sha256","protected_sha256","kit_sha256","source_sha256")
    for i,x in enumerate(records):
        require(x["kind"]=="owner-local-sampled-status" and x["capture_complete"] is True and (x["scene"],x["case"],x["order"])==(scene,case,order),"wrong or incomplete capture")
        require((x["warmups"],x["retained"],x["quiet_seconds"])==(WARMUPS,RETAINED,QUIET),"changed timing contract")
        arm="empty" if order[i]=="A" else SELECTED[scene];p=x["arm_proof"]
        require(x["arm"]==arm and p["scene"]==scene and p["arm"]==arm and p["app_sha256"]==APP_HASH[scene,arm],"wrong app arm")
        require(all(p[k]==first["arm_proof"][k] for k in identity_fields),"board/backup/source mismatch")
        rs=validate_sequence(x["items"],scene,arm,case)
        groups[order[i]].extend(rs)
        a,b=rs[0],rs[-1];seconds=x["items"][-1]["received_s"]-x["items"][WARMUPS]["received_s"]
        blocks.append({"block":i,"arm":order[i],"observed":len(rs),"skipped_frame_ids":b["frame"]-a["frame"]-(len(rs)-1),
          "observation_span_s":seconds,"projection":dist([v["projection_us"] for v in rs]),
          "interval":dist([v["completed_interval_us"] for v in rs]),
          "input_drop_delta":b["input_drops"]-a["input_drops"],"dropped_tick_delta":b["dropped_ticks"]-a["dropped_ticks"],
          "dropped_ticks_per_observed_second":(b["dropped_ticks"]-a["dropped_ticks"])/seconds,
          "max_input_gap_ms_lifetime":max(v["input_gap_ms_max"] for v in rs),
          "native_abort_delta":b["native_aborts"]-a["native_aborts"],"field_failure_delta":b["field_failures"]-a["field_failures"],
          "save_write_delta":b["save_writes"]-a["save_writes"],"save_errors":sorted({v["save_error"] for v in rs}),
          "save_pending_seen":any(v["save_pending"] for v in rs)})
    witnesses={(r["pose"],r["frame_ray_steps"],r["max_ray_steps"],r["shape_checks"],r["complete"]) for rs in groups.values() for r in rs}
    require(len(witnesses)==1,"cross-arm stationary workload differs")
    summary={k:{m:dist([r[m] for r in rs]) for m in METRICS} for k,rs in groups.items()}
    ratio=lambda metric,stat:summary["B"][metric][stat]/summary["A"][metric][stat]
    ratios={m:{q:ratio(m,q) for q in ("p50","observed_p95","max")} for m in ("projection_us","completed_interval_us")}
    # Conservative stationarity screen, not physical release/admission.
    gate=ratios["projection_us"]["p50"]<=.99 and ratios["projection_us"]["observed_p95"]<=1.05 and ratios["projection_us"]["max"]<=1.10 and ratios["completed_interval_us"]["p50"]<=1 and ratios["completed_interval_us"]["observed_p95"]<=1.05
    adverse=any(b[k]>0 for b in blocks for k in ("input_drop_delta","native_abort_delta","field_failure_delta","save_write_delta")) or any(b["save_pending_seen"] or any(b["save_errors"]) for b in blocks)
    return {"format":1,"kind":"quiet-sampled-stationary-comparison","scene":scene,"case":case,"order":order,
      "scope":"Operator-attested physical input files; sampled last completed firmware presents, not continuous cadence, optical FPS or input-to-photon. Observed p99 with 40 samples is effectively a maximum, not a qualified tail.",
      "samples_per_arm":len(groups["A"]),"ratios_B_over_A":ratios,"metrics":summary,"blocks":blocks,
      "stationary_performance_screen": "PASS" if gate and not adverse else "HOLD",
      "physical_admission":"HOLD: separate visual, moving route, dynamic margin, rollback and inherited runtime gates remain",
      "note":"Lifetime heap minimum/stack high-water and input maximum are cumulative; do not subtract or assign per-pose distributions. Preserve drops, resets, save outcomes and timing tails."}

def historical(root):
    root=Path(root);clock=load(root/"clock-low-rate.json");ab=load(root/"native-scalar-vs-empty-prefix.json")
    q={}
    for w in clock:
        if "case" not in w:continue
        rs=w["rows"][1:]
        require(len({v["frame"] for v in rs})==len(rs)==5,"historical distinct frames")
        q[w["case"]]={"projection_us":statistics.median(v["projection_us"] for v in rs),"period_us":statistics.median(v["period_us"] for v in rs)}
    require(q["quiet40-a"]=={"projection_us":341869,"period_us":354000} and q["quiet40-b"]==q["quiet40-a"],"historical medians changed")
    require(ab["b"]["proof"]["rollback_sha256"]==OLD_SPAN_SHA and ab["b"]["proof"]["restored_full_span"] is False,"historical rollback record changed")
    return {"historical_only":True,"physical_run":False,"quiet_replay":q,"old_rollback_restored":False,
      "matched_windows":[{"pose":a["pose"],"range":a["range"],"scalar_projection_us":a["projection_us_p50"],"prefix_projection_us":b["projection_us_p50"]} for a,b in zip(ab["a"]["windows"],ab["b"]["windows"])]}

def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest="cmd",required=True)
    k=sub.add_parser("verify-kit");k.add_argument("--kit",required=True);k.add_argument("--out",required=True)
    f=sub.add_parser("preflight");f.add_argument("--kit",required=True);f.add_argument("--before",required=True);f.add_argument("--repeat",required=True);f.add_argument("--boot-log",required=True);f.add_argument("--mac",required=True);f.add_argument("--port",required=True);f.add_argument("--role",choices=("historical","separate"),required=True);f.add_argument("--historical-rollback");f.add_argument("--out",required=True)
    for name in ("verify-arm","capture"):
        c=sub.add_parser(name)
        for arg in ("kit","lease","before","readback","boot-log","out"):c.add_argument("--"+arg,required=True)
        c.add_argument("--scene",choices=SELECTED,required=True)
        if name=="verify-arm":c.add_argument("--arm",required=True)
        else:c.add_argument("--case",required=True);c.add_argument("--order",choices=("ABBA","BAAB"),default="ABBA");c.add_argument("--block",type=int,choices=range(4),required=True);c.add_argument("--port",required=True)
    a=sub.add_parser("analyze");a.add_argument("captures",nargs=4);a.add_argument("--out",required=True)
    q=sub.add_parser("verify-restore");q.add_argument("--lease",required=True);q.add_argument("--before",required=True);q.add_argument("--after",required=True);q.add_argument("--out",required=True)
    h=sub.add_parser("historical-replay");h.add_argument("--root",required=True);h.add_argument("--out",required=True)
    args=p.parse_args(argv)
    if args.cmd=="capture":collect(args);return 0
    if args.cmd=="verify-kit":
        rows=kit(args.kit);v={"physical_run":False,"kit_sha256":KIT_SHA,"profiles_verified":len(rows),"commit":COMMIT,"tree":TREE,"selected":[{"scene":s,"arm":arm,"bytes":len(rows[s,arm][0]),"app_sha256":sha(rows[s,arm][0])} for s,arm in SELECTED.items()],"partition_sha256":TABLE_SHA}
    elif args.cmd=="preflight":v=preflight(args.kit,args.before,args.repeat,args.boot_log,args.mac,args.port,args.role,args.historical_rollback)
    elif args.cmd=="verify-arm":v=arm_check(args.kit,load(args.lease),args.before,args.readback,args.boot_log,args.scene,args.arm)
    elif args.cmd=="analyze":v=analyze([load(x) for x in args.captures])
    elif args.cmd=="verify-restore":
        lease=load(args.lease);before=full_dump(args.before);after=full_dump(args.after)
        require(sha(before)==lease["full_before_sha256"] and before==after,"exact full flash restore readback differs; HOLD")
        v={"physical_run":False,"kind":"offline-restore-byte-comparison","exact_full_dump_equal":True,"full_sha256":sha(before),"board_token":lease["board_token"],"scope":"supplied byte equality; separately verify actual board boot and controls"}
    else:v=historical(args.root)
    save(args.out,v);print(json.dumps(v,indent=2));return 0
if __name__=="__main__":
    try:raise SystemExit(main())
    except (ValueError,KeyError,IndexError,OSError,TimeoutError,zipfile.BadZipFile) as e:
        print("STOP/HOLD:",e,file=sys.stderr);raise SystemExit(1)
