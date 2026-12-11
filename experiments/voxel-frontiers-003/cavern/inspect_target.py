#!/usr/bin/env python3
"""Compile real Xtensa cave objects; never label them a linked firmware image."""
import argparse,hashlib,json,os,struct,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--toolchain',type=Path,default=Path(os.environ.get('PLATFORMIO_CORE_DIR',Path.home()/'.platformio'))/'packages/toolchain-xtensa-esp32/bin');p.add_argument('--output',type=Path,default=ROOT/'build/cavern-target');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT,text=True).strip()
inputs={str(p.relative_to(ROOT)):digest(p) for p in [ROOT/'cavern/cavern.cpp',ROOT/'cavern/cavern.hpp',ROOT/'cavern/session.hpp',ROOT/'cavern/target_sizes.cpp',ROOT/'cavern/inspect_target.py',ROOT/'vendor/visions/include/visions/compute.h',*sorted((ROOT/'common').glob('*.hpp'))]}
compiler=a.toolchain/'xtensa-esp32-elf-g++';version=subprocess.check_output([str(compiler),'--version'],text=True).splitlines()[0]
if '8.4.0' not in version:raise ValueError('Expected pinned Xtensa GCC 8.4.0')
commands=[]
for source in ('cavern.cpp','target_sizes.cpp'):
 command=[str(compiler),'-std=gnu++17','-Os','-mlongcalls','-fno-exceptions','-fno-rtti','-fstack-usage','-I'+str(ROOT/'vendor/visions/include'),'-fno-fast-math','-ffp-contract=off','-c',str(ROOT/'cavern'/source),'-o',str(out/(source+'.o'))];commands.append(command);subprocess.run(command,check=True,cwd=ROOT)
raw=out/'descriptor.bin';command=[str(a.toolchain/'xtensa-esp32-elf-objcopy'),'-j','.rodata','-O','binary',str(out/'target_sizes.cpp.o'),str(raw)];commands.append(command);subprocess.run(command,check=True)
values=struct.unpack('<6I',raw.read_bytes());assert values[-1]==0x003ca7e0 and values[2:5]==(6144,19200,64)
for name,sha in inputs.items():assert digest(ROOT/name)==sha
outputs={p.name:{'sha256':digest(p),'bytes':p.stat().st_size} for p in sorted(out.iterdir()) if p.is_file() and p.name!='receipt.json'}
report={'status':'PASS','scope':'Actual compiled Xtensa objects only; no linked cave firmware, display transfer, device FPS or runtime free-heap claim','commit':git('rev-parse','HEAD'),'tree':git('rev-parse','HEAD^{tree}'),'dirty':bool(git('status','--porcelain','--','.')),'compiler':version,'commands':commands,'inputs':inputs,'outputs':outputs,'sizes':dict(zip(('mode','session','occupancy','indexed_image','journal'),values[:5])),'physical_operations':[]}
(out/'receipt.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
