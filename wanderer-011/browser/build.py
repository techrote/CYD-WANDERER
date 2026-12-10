#!/usr/bin/env python3
"""Compile the actual donor+011 C++ core as an offline SINGLE_FILE evaluator."""
import argparse, hashlib, json, pathlib, subprocess
HERE=pathlib.Path(__file__).resolve().parent
def inputs(source):
    records={}
    for part in ('include','src'):
        for f in sorted((source/part).rglob('*')):
            if f.is_file():records[f.relative_to(source).as_posix()]=hashlib.sha256(f.read_bytes()).hexdigest()
    records['browser/core.cpp']=hashlib.sha256((HERE/'core.cpp').read_bytes()).hexdigest()
    return hashlib.sha256(json.dumps(records,sort_keys=True,separators=(',',':')).encode()).hexdigest()
def main():
    p=argparse.ArgumentParser();p.add_argument('--source',type=pathlib.Path,required=True);p.add_argument('--emxx',default='em++');a=p.parse_args();sources=[]
    for part in ('app','kernels','kernel_scenes','population','display'):
        sources.extend(x for x in (a.source/'src'/part).glob('*.cpp') if x.name not in ('esp32.cpp','native_rows.cpp'))
    cmd=[a.emxx,'-std=c++17','-O2','-fno-fast-math','-ffp-contract=off','-ffile-prefix-map='+str(a.source.resolve())+'=/visions','-ffile-prefix-map='+str(HERE)+'=/wanderer011-browser','-I'+str(a.source/'include'),str(HERE/'core.cpp'),*map(str,sources),'-sMODULARIZE=1','-sEXPORT_NAME=createWanderer','-sSINGLE_FILE=1','-sALLOW_MEMORY_GROWTH=0','-sINITIAL_MEMORY=16777216','-sENVIRONMENT=web,node','-sEXPORTED_RUNTIME_METHODS=["UTF8ToString","HEAPU8"]','-sFILESYSTEM=0','-o',str(HERE/'wanderer.js')]
    before=inputs(a.source);subprocess.run(cmd,check=True);assert before==inputs(a.source),'Source changed during compilation'
    receipt={'source_inputs_sha256':before,'javascript_sha256':hashlib.sha256((HERE/'wanderer.js').read_bytes()).hexdigest(),'toolchain':subprocess.check_output([a.emxx,'--version'],text=True).splitlines()[0],'implementation':'same C++ App and scene core; browser-onlyRGBA output buffer','physical':'NOT-RUN'}
    (HERE/'build-receipt.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt))
if __name__=='__main__':main()
