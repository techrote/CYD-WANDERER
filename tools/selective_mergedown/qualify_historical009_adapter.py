#!/usr/bin/env python3
"""Qualify frozen009 actual adapter with separately bound incomplete-mock repair."""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import shlex
import subprocess
import sys
import time

FROZEN='7c60facb13d1e231f5d9c6dae0314ba02574874e'
TREE='674923b134238fd92a7559b88b1d6932c645901c'
DRIVER=Path(__file__).resolve()
OVERLAY=DRIVER.parent/'roofed009_mocks'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def git(root,*args):
    return subprocess.check_output(['git',*args],cwd=root,text=True).strip()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--cxx',default='g++')
    args=parser.parse_args()
    repo=args.source.resolve();root=repo/'experiments/voxel-frontiers-003'
    assert git(repo,'rev-parse','HEAD')==FROZEN and git(repo,'rev-parse','HEAD^{tree}')==TREE
    assert not git(repo,'status','--porcelain'), 'Frozen app checkout must stay clean'
    sys.path.insert(0,str(root/'tools'))
    import cavern_identity
    source_inputs=cavern_identity.inputs()
    for name in ('cavern_esp32_test.cpp','cavern_progress_test.cpp','cavern_service_budget_test.cpp'):
        path=root/'tests'/name;source_inputs[str(path.relative_to(root))]=sha(path)
    for folder in ('tests/cavern_esp32_mocks','tests/esp32_review_mocks'):
        for path in sorted((root/folder).rglob('*')):
            if path.is_file():source_inputs[str(path.relative_to(root))]=sha(path)
    out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    cxx=shlex.split(args.cxx)
    flags=['-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-fno-fast-math','-ffp-contract=off','-pthread',
           '-I'+str(OVERLAY),'-Itests/cavern_esp32_mocks','-Itests/esp32_review_mocks','-I.','-Ivendor/visions/include',
           '-DTANGENTS_LCD_HZ=40000000','-DTANGENTS_PARALLEL_ROWS=1']
    cases=[('service-budget',['tests/cavern_service_budget_test.cpp']),
           ('progress',['tests/cavern_progress_test.cpp','cavern/cavern.cpp']),
           ('adapter',['tests/cavern_esp32_test.cpp','cavern/cavern.cpp','vendor/visions/src/pipeline.cpp',
                       'platform/cavern_esp32/resource_descriptor.cpp'])]
    commands=[];results=[]
    for label,sources in cases:
        binary=out/label;command=cxx+flags+sources+['-o',str(binary)];commands.append(command)
        with (out/(label+'-compile.log')).open('w') as log:
            subprocess.run(command,cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
        result=subprocess.run([str(binary)],cwd=root,text=True,capture_output=True)
        (out/(label+'.log')).write_text(result.stdout+result.stderr)
        if result.returncode:raise RuntimeError(label+' failed: '+result.stdout+result.stderr)
        value=json.loads(result.stdout.strip().splitlines()[-1]);assert value['result']=='PASS';results.append(value)
    for relative,digest in source_inputs.items():assert sha(root/relative)==digest
    assert not git(repo,'status','--porcelain'), 'Historical source changed'
    receipt={'schema':1,'result':'PASS','source_commit':FROZEN,'source_tree':TREE,
             'harness_commit':git(DRIVER.parents[2],'rev-parse','HEAD'),
             'harness_tree':git(DRIVER.parents[2],'rev-parse','HEAD^{tree}'),
             'harness_sha256':sha(DRIVER),'overlay_sha256':sha(OVERLAY/'LovyanGFX.hpp'),
             'retained_original_mock_sha256':sha(root/'tests/esp32_review_mocks/LovyanGFX.hpp'),
             'source_inputs':source_inputs,'compiler':subprocess.check_output(cxx+['--version'],text=True).splitlines()[0],
             'commands':commands,'results':results,'source_unchanged':True,'physical_operations':[],
             'physical_status':'PHYSICAL NOT RUN',
             'boundary':'Frozen actual adapter and original tests with separate Lovyan mock declarations; setClock, waitDMA and readRect abort if invoked.',
             'unmodeled_operations':['physical clock qualification','panel GRAM readback','SPI DMA timing','touch hardware timing'],
             'prior_failure':{'run':48900557152,'job':150390195483,'artifact':16584020368,
                              'artifact_sha256':'1b209749f61a9167b43cbe556a5fbb8a5dfd33b182dde340f129a73f4a83e06e'},
             'host':platform.platform(),'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())}
    (out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
    print(json.dumps({k:receipt[k] for k in ('result','source_commit','source_tree','results','source_unchanged','physical_status')},indent=2))

if __name__=='__main__':
    main()
