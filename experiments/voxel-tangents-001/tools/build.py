#!/usr/bin/env python3
"""Build the actual C++17 tangent cores, not a browser reimplementation."""
from __future__ import annotations
import argparse,hashlib,json,os,platform,shlex,shutil,subprocess,sys,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CORE=['common/engine.cpp','aviator/aviator.cpp','sideworld/sideworld.cpp','isometric/isometric.cpp']
def run(args,**kw):
    print('+ '+shlex.join(map(str,args)),flush=True)
    subprocess.run(list(map(str,args)),cwd=ROOT,check=True,**kw)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def source_inputs(target):
    paths=[ROOT/p for p in CORE]
    for folder in ['common','aviator','sideworld','isometric']:
        paths+=list((ROOT/folder).glob('*.hpp'))
    paths+=[Path(__file__)]
    if target=='web':paths+=[ROOT/'platform/web.cpp']+list((ROOT/'web').glob('*'))
    if target=='firmware':paths+=list((ROOT/'platform/esp32').glob('*'))+[ROOT/'platformio.ini']+list((ROOT/'vendor/visions').rglob('*'))
    return {str(p.relative_to(ROOT)):digest(p) for p in sorted(set(paths)) if p.is_file()}
def git_value(*args):
    try:return subprocess.check_output(['git',*args],cwd=ROOT,text=True,stderr=subprocess.DEVNULL).strip()
    except subprocess.CalledProcessError:return 'unavailable'
def receipt(target,out,initial,outputs,compiler):
    current=source_inputs(target)
    if initial!=current:raise RuntimeError('Source changed during build; rebuild before packaging')
    data={'format':1,'target':target,'commit':git_value('rev-parse','HEAD'),'tree':git_value('rev-parse','HEAD^{tree}'),'dirty':bool(git_value('status','--porcelain')),'source_sha256':hashlib.sha256(json.dumps(current,sort_keys=True).encode()).hexdigest(),'inputs':current,'outputs':{str(p.relative_to(out)):digest(p) for p in outputs},'compiler':compiler,'host':platform.platform(),'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())}
    (out/'build-receipt.json').write_text(json.dumps(data,indent=2)+'\n')
def host(args):
    out=ROOT/'build'/('sanitize' if args.sanitize else 'native');out.mkdir(parents=True,exist_ok=True)
    cxx=shlex.split(args.cxx or os.environ.get('CXX','g++'))
    flags=['-std=c++17','-Wall','-Wextra','-Wpedantic','-fno-fast-math','-ffp-contract=off','-pthread','-I.','-Ivendor/visions/include']
    flags+=['-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined,float-cast-overflow'] if args.sanitize else ['-O2']
    tests=[('aviator/test_aviator.cpp',['aviator/aviator.cpp']),('sideworld/qualify.cpp',['sideworld/sideworld.cpp']),('isometric/test_isometric.cpp',['isometric/isometric.cpp'])]
    if (ROOT/'tests/test_engine.cpp').exists():tests.append(('tests/test_engine.cpp',CORE+['vendor/visions/src/pipeline.cpp','vendor/visions/src/byte_order.cpp']))
    for test,sources in tests:
        name=Path(test).parent.name+'-'+Path(test).stem;exe=out/name
        run(cxx+flags+[test,*sources,'-o',str(exe)])
        evidence=out/name;env=os.environ.copy()
        if args.sanitize and args.no_leak_sanitizer:env['ASAN_OPTIONS']='detect_leaks=0:halt_on_error=1'
        if 'aviator' in test:cmd=[exe,str(out/'aviator-captures')]
        elif 'sideworld' in test:cmd=[exe,str(out/'sideworld-evidence')]
        elif 'isometric' in test:cmd=[exe,str(out/'isometric-evidence')]
        else:cmd=[exe]
        with (out/(name+'.log')).open('w') as log:run(cmd,stdout=log,stderr=subprocess.STDOUT,env=env)
        print((out/(name+'.log')).read_text()[-2500:])
    if not args.sanitize and (ROOT/'platform/native.cpp').exists():
        exe=out/'tangent-lab';run(cxx+flags+['platform/native.cpp',*CORE,'-o',str(exe)]);run([exe,str(out/'lab')])
def web(args):
    out=ROOT/'build/web';out.mkdir(parents=True,exist_ok=True)
    emxx=shlex.split(args.emxx or os.environ.get('EMXX','em++'));initial=source_inputs('web')
    shutil.copytree(ROOT/'web',out,dirs_exist_ok=True)
    compiler=subprocess.check_output(emxx+['--version'],text=True).splitlines()[0]
    run(emxx+['-std=c++17','-O3','-fno-fast-math','-ffp-contract=off','-I.','-Ivendor/visions/include',*CORE,'platform/web.cpp','--no-entry','-sMODULARIZE=1','-sEXPORT_NAME=createTangents','-sENVIRONMENT=web','-sFILESYSTEM=0','-sSINGLE_FILE=1','-sALLOW_MEMORY_GROWTH=0','-sINITIAL_MEMORY=16777216','-sSTACK_SIZE=131072',"-sEXPORTED_RUNTIME_METHODS=['cwrap']",'-o',str(out/'tangents.js')])
    outputs=[p for p in out.iterdir() if p.is_file() and p.name!='build-receipt.json']
    receipt('web',out,initial,outputs,compiler)
    print('Offline evaluator: '+str(out/'index.html'))
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('target',choices=['host','web']);p.add_argument('--sanitize',action='store_true');p.add_argument('--no-leak-sanitizer',action='store_true',help='Only for ptrace runtimes where LeakSanitizer itself cannot operate; retain the separate allocation tests');p.add_argument('--cxx');p.add_argument('--emxx');a=p.parse_args();host(a) if a.target=='host' else web(a)
if __name__=='__main__':
    try:main()
    except (RuntimeError,subprocess.CalledProcessError) as e:print('BUILD FAILED: '+str(e),file=sys.stderr);sys.exit(1)
