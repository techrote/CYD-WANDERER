#!/usr/bin/env python3
"""Package exact linked Crystal Run arithmetic/table images with actual resource receipts."""
from pathlib import Path
import hashlib,json,re,struct,subprocess,sys,zipfile
ROOT=Path(__file__).resolve().parents[1]
def git(*a):return subprocess.check_output(["git","-C",str(ROOT),*a],text=True).strip()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
env=sys.argv[1];out=Path(sys.argv[2]).resolve()
assert env in ("cyd-cavern-crystal-run","cyd-cavern-crystal-run-utable","cyd-cavern-crystal-run-scalar")
table=env.endswith("-utable");scalar=env.endswith("-scalar");build=ROOT/".pio/build"/env
r=json.loads((build/"build-receipt.json").read_text())
assert not git("status","--porcelain")
assert r["commit"]==git("rev-parse","HEAD") and r["tree"]==git("rev-parse","HEAD^{tree}") and not r["dirty"]
assert r["environment"]==env and r["projection_u_table"]==table and r["scalar_dda"]==scalar
for rel,h in r["inputs"].items():assert sha(ROOT/rel)==h,rel
for rel,h in r["outputs"].items():assert sha(build/rel)==h,rel
app=(build/"firmware.bin").read_bytes()
assert app[0]==0xe9 and r["source_sha256"].encode() in app
assert (b'{"type":"cavern-utable","enabled":true}' if table else b'{"type":"cavern-utable","enabled":false}') in app
assert (b'{"type":"cavern-scalar-dda","enabled":true}' if scalar else b'{"type":"cavern-scalar-dda","enabled":false}') in app
part=(build/"partitions.bin").read_bytes()
slots=[]
for i in range(0,len(part)-31,32):
 magic,kind,subtype,start,size,label,flags=struct.unpack_from("<HBBII16sI",part,i)
 if magic in (0xffff,0xebeb):break
 assert magic==0x50aa
 if kind==0 and start==0x10000:slots.append(size)
assert slots==[1310720] and len(app)<=slots[0]
nm=Path.home()/".platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-nm"
symbols=subprocess.check_output([str(nm),"-C","-S","--defined-only",str(build/"firmware.elf")],text=True)
u=[l for l in symbols.splitlines() if "ScreenU" in l and "makeScreenU" not in l]
assert (len(u)==1 if table else not u),u
if table:
 fields=u[0].split()
 assert int(fields[1],16)==640 and 0x3f400000<=int(fields[0],16)<0x3f800000,u
forbid=re.compile(r"tangents::(?:aviator|sideworld|isometric|Engine)\b|(?:Plasma|Spectral|Warp)Scene|DebugConsole")
assert not [l for l in symbols.splitlines() if forbid.search(l)]
resources=json.loads((build/"resources.json").read_text())
assert resources["save_namespace"] is None and resources["packed_volume_bytes"]==12096
out.mkdir(parents=True,exist_ok=True)
identity={"result":"PASS","source":r["commit"],"tree":r["tree"],"environment":env,"u_table":table,"scalar_dda":scalar,"table_symbols":u,"app_bytes":len(app),"app_sha256":sha(build/"firmware.bin"),"app_partition_bytes":slots[0],"source_sha256":r["source_sha256"],"resources":resources,"physical_status":"PHYSICAL NOT RUN","physical_operations":[]}
(out/"IDENTITY.json").write_text(json.dumps(identity,indent=2)+"\n")
(out/"symbols.txt").write_text(symbols)
files={n:build/n for n in ("firmware.bin","firmware.elf","firmware.map","bootloader.bin","partitions.bin","build-receipt.json","resources.json")}
files.update({"source/"+p:ROOT/p for p in r["inputs"]})
files.update({"IDENTITY.json":out/"IDENTITY.json","symbols.txt":out/"symbols.txt","START-HERE.md":ROOT/("CRYSTAL-RUN-021-SCALAR-DDA.md" if scalar else "CRYSTAL-RUN-020-AB.md")})
manifest={n:{"bytes":p.stat().st_size,"sha256":sha(p)} for n,p in files.items()}
archive=out/(("CYD-Crystal-Run-021-scalar-" if scalar else "CYD-Crystal-Run-020-"+("table" if table else "arithmetic")+"-")+r["commit"][:12]+".zip")
with zipfile.ZipFile(archive,"w",zipfile.ZIP_DEFLATED) as z:
 for n,p in files.items():z.write(p,n)
 z.writestr("MANIFEST.json",json.dumps(manifest,indent=2)+"\n")
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None and set(z.namelist())==set(manifest)|{"MANIFEST.json"}
 for n,m in manifest.items():
  data=z.read(n);assert len(data)==m["bytes"] and hashlib.sha256(data).hexdigest()==m["sha256"],n
print(json.dumps(identity,indent=2))
(out/"PACKAGE-RECEIPT.json").write_text(json.dumps({"archive":archive.name,"bytes":archive.stat().st_size,"sha256":sha(archive),"manifest_members":len(manifest),"physical_status":"PHYSICAL NOT RUN"},indent=2)+"\n")
