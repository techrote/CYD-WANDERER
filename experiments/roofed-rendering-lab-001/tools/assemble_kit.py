import argparse,hashlib,json,subprocess,zipfile
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--root',type=Path,required=True);p.add_argument('--targets',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--lane-a',type=Path,required=True);p.add_argument('--lane-b',type=Path,required=True);p.add_argument('--lane-c',type=Path,required=True);a=p.parse_args()
def sha(x):return hashlib.sha256(x).hexdigest()
repo=a.root/'cyd-wanderer';lab=repo/'experiments/roofed-rendering-lab-001';deliver=a.root/'deliverables'
manifest=json.loads(a.targets.read_text());assert len(manifest['targets'])==13
items={}
def add(path,data):
 assert path not in items and not path.startswith('/') and '..' not in Path(path).parts
 items[path]=data
for row in manifest['targets']:
 data=(a.targets.parent/row['package_relative_path']).read_bytes();assert sha(data)==row['package_sha256']
 scene={'Crystal Run 023':'Crystal-Run','Roofed Atlas':'Roofed-Atlas','plain Longwood Nightwood':'Plain-Longwood'}[row['scene']]
 add('apps/'+scene+'/'+row['package_filename'],data)
for name in ['RESULTS.md','BUILD-MATRIX.md','OWNER-EVALUATION.md','BENCHMARK-CONTRACT.md','EVIDENCE-REVIEW.md','SOURCE-PINS.json','EVIDENCE-PINS.json']:
 add(name,(lab/name).read_bytes())
for f in sorted((lab/'evidence').rglob('*')):
 if f.is_file() and '__pycache__' not in f.parts:add('evidence/'+f.relative_to(lab/'evidence').as_posix(),f.read_bytes())
for name in ['CYD-Roofed-Lab001-Visual-Review.html','CYD-Roofed-Lab001-Visual-Review.manifest.json','CYD-Roofed-Lab001-Exact-Host-Results.png','CYD-Roofed-Lab001-Exact-Host-Results.manifest.json','CYD-Roofed-Lab001-Crystal-Boundary-Comparison.png','CYD-Roofed-Lab001-Atlas-Overlap-Comparison.png']:
 add('visuals/'+name,(deliver/name).read_bytes())
for lane,path in [('A-exact-culling',a.lane_a),('B-surface-mesh',a.lane_b),('C-transport-target',a.lane_c)]:
 data=path.read_bytes()
 with zipfile.ZipFile(path) as z:assert z.testzip() is None
 add('host-evidence/'+lane+'/'+path.name,data)
old=a.root/'retained-baselines/Crystal-Run-023-APP-ONLY.zip';assert sha(old.read_bytes())=='81496991758c085fd866bed4fa37f112f33def05939684c793c940f610807300'
add('retained-controls/Crystal-Run-023-APP-ONLY.zip',old.read_bytes())
# Keep the physically compared scalar bytes separate from every new control.
ref='c7af9f5b601f19f51c353febbefbe0ec21aebfb6';prefix='experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0245Z/'
def blob(path):return subprocess.check_output(['git','show',ref+':'+prefix+path],cwd=repo)
scalar=blob('scalar-app.bin');assert sha(scalar)=='81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0'
add('retained-controls/Scalar-DDA-023/firmware.bin',scalar)
add('retained-controls/Scalar-DDA-023/build-receipt.json',blob('build-receipt.json'))
add('retained-controls/Scalar-DDA-023/COM9-historical-record.md',blob('COM9.md'))
add('retained-controls/README.md',b'''# Retained original controls\n\nThese are authenticated historical app bytes, not new builds. Original 023 SHA-256 a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56. Physical scalar SHA-256 81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0, source 1e579c617395fd44cb869ee819696d10527cc40b. The original ZIP is retained byte-for-byte; its old guide describes its own defaults. The scalar app is copied verbatim from the pinned public evidence tree, with its original build receipt and historical physical record.\n\nNo bootloader, partition, OTA selector or NVS bytes are supplied. App0 assumption is 0x10000; verify the actual board and active partition before any later authorized procedure. No flash was performed. These files do not establish what is installed on a board now. Keep the old sampling/default controls separate from the new lab native/HUDless defaults.\n''')
start='''# CYD-WANDERER — Roofed Rendering Lab001\n\n**Draft/HOLD.13 independently built application packages. No physical board, flash, merge or promotion.**\n\nStart with RESULTS.md for the findings, BUILD-MATRIX.md for exact source/app identities, and OWNER-EVALUATION.md for a later matched comparison. The inherited worker/LCD/touch foreground waits remain unbounded; mandatory fault-recovery qualification is NOT SATISFIED. Runtime heap, largest block, stack high-water, physical boot and board performance are NOT MEASURED.\n\n## Choose an isolated comparison\n\n- apps/Crystal-Run: six separate app-only ZIPs — new reference, scalar, empty prefix, serial mesh, joined mesh, wire palette.\n- apps/Roofed-Atlas: five separate app-only ZIPs — new reference, scalar, empty prefix, serial mesh, joined mesh.\n- apps/Plain-Longwood: scalar and empty-prefix ZIPs. The large mesh failed its predeclared lab storage budget; its runnable Linux host artifact and failure evidence are retained.\n\nEach nested ZIP has exactly one firmware.bin, its matching target/partition assumptions, source/compiler receipts, ELF/map, disassembly and static stack/resource audit. Select one image for a later authorized evaluation; this is not a combined firmware. No replacement bootloader, partition table, OTA selector or NVS is included.\n\n## Read and reproduce\n\n- visuals/CYD-Roofed-Lab001-Visual-Review.html is an offline22-pose registered viewer with RGB differences, two depth counterexamples, four real Atlas poses and a10fps illustrative host walkthrough. It makes no device-FPS claim.\n- host-evidence contains all three sealed raw/runnable lane archives. Linux x86-64 binaries require the recorded runtime; rebuild commands are supplied for other hosts. No hardware emulator result is used as device evidence.\n- retained-controls contains the exact historical original rollback ZIP and physically compared scalar app; keep them distinct from the new native controls.\n- SOURCE-PINS.json identifies immutable runtime/build sources. EVIDENCE-PINS.json identifies later evidence-only branch commits. Source/rebuild commands assume a checkout of the linked Git repository; this kit is not a duplicate repository.\n\nThe complete raw matrix is evidence/FINAL-DELIVERY-MANIFEST.json. Earlier checkpoint receipts remain historical and do not override this final inventory. The parent independently checked every package against Git, build flags, source fingerprint, image checksums, ELF binding, full native profiles and the strict benchmark protocol. PACKAGE-CONTENTS.json binds each kit member.\n\nThe initial later diagnostic pair is Crystal scalar versus exact empty prefix at40MHz, native320x240, matching settings and both HUD states. Current host evidence does not recommend any candidate as a generally faster default. Compare serial mesh only against a serial control, and joined mesh against a joined control. Atlas serial improves on the host; its equally joined cohort regresses. Do not infer board FPS from desktop ratios.\n\nDraft PR: https://github.com/techrote/CYD-WANDERER/pull/19\n'''
for old,new in [('HOLD.13','HOLD. 13'),('Lab001','Lab 001'),('offline22','offline 22'),('a10fps','a 10 fps'),('at40MHz','at 40 MHz'),('native320x240','native 320×240')]:start=start.replace(old,new)
add('START-HERE.md',start.encode())
listing={name:{'bytes':len(data),'sha256':sha(data)} for name,data in sorted(items.items())}
add('PACKAGE-CONTENTS.json',(json.dumps({'format':1,'kind':'isolated-roof-lab-test-kit','status':'DRAFT/HOLD','physical_operations':[],'files':listing},indent=2)+'\n').encode())
a.out.parent.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(a.out,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for name,data in sorted(items.items()):
  info=zipfile.ZipInfo('CYD-Roofed-Lab001/'+name,(2026,12,12,6,0,0));info.external_attr=0o100644<<16
  info.compress_type=zipfile.ZIP_STORED if name.endswith('.zip') else zipfile.ZIP_DEFLATED
  z.writestr(info,data)
with zipfile.ZipFile(a.out) as z:
 assert z.testzip() is None
 for name,data in items.items():assert z.read('CYD-Roofed-Lab001/'+name)==data
r={'format':1,'archive':a.out.name,'bytes':a.out.stat().st_size,'sha256':sha(a.out.read_bytes()),'members':len(items),'app_packages':13,'historical_apps':2,'physical_operations':[],'checks':'ZIP CRC and every kit-member byte string verified after creation'}
a.out.with_suffix('.manifest.json').write_text(json.dumps(r,indent=2)+'\n');print(json.dumps(r))
