#!/usr/bin/env python3
"""Build/audit/package a clean published target, without opening any device."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time


def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--repo',type=Path,required=True)
    p.add_argument('--environment',required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--pio',default='pio')
    p.add_argument('--compiler-cpus',default='7,8')
    p.add_argument('--jobs',type=int,default=2)
    p.add_argument('--libdeps',type=Path)
    p.add_argument('--classification',required=True)
    p.add_argument('--label',required=True)
    p.add_argument('--expect-resource-block',action='store_true')
    p.add_argument('--archive-name',default='APP-ONLY.zip')
    p.add_argument('--prune-reproducible-build',action='store_true',help='After complete output preservation, remove only this environment\'s .pio/build directory')
    a=p.parse_args();repo=a.repo.resolve();engine=repo/'experiments/voxel-frontiers-003'
    if Path(a.archive_name).name!=a.archive_name or not a.archive_name.endswith('.zip'):
        raise ValueError('--archive-name must be a plain ZIP filename')
    out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
    scripts=Path(__file__).resolve().parent
    def git(*args):return subprocess.check_output(['git','-C',str(repo),*args],text=True).strip()
    if git('status','--porcelain','--untracked-files=all'):raise RuntimeError('Checkout must be clean before building')
    commit,tree=git('rev-parse','HEAD'),git('rev-parse','HEAD^{tree}')
    env=os.environ.copy()
    if a.libdeps:env['PLATFORMIO_LIBDEPS_DIR']=str(a.libdeps.resolve())
    commands=[]
    def run(name,cmd):
        commands.append(cmd);started=time.monotonic()
        with (out/(name+'.log')).open('w') as stream:
            result=subprocess.run(cmd,cwd=repo,env=env,stdout=stream,stderr=subprocess.STDOUT)
        print(f'{name}: exit {result.returncode}, {time.monotonic()-started:.2f}s',flush=True)
        return result.returncode
    base=['taskset','-c',a.compiler_cpus,a.pio,'run','-d',str(engine),'-e',a.environment,'-j',str(a.jobs)]
    database=engine/'compile_commands.json'
    if database.exists():raise RuntimeError('Do not overwrite an existing compilation database')
    if run('compiledb',base+['-t','compiledb']):raise RuntimeError('Compilation database generation failed')
    shutil.copy2(database,out/'compile_commands.json')
    if sha(database)!=sha(out/'compile_commands.json'):raise RuntimeError('Compilation database copy failed')
    database.unlink() # This generated file is untracked; remove before the clean-source receipt.
    if git('status','--porcelain','--untracked-files=all'):raise RuntimeError('Generated database left a dirty checkout')
    code=run('target-build',base)
    build=engine/'.pio/build'/a.environment
    for path in build.iterdir():
        if path.is_file() and path.suffix in ('.bin','.elf','.map','.json'):
            shutil.copy2(path,out/path.name)
    if git('rev-parse','HEAD')!=commit or git('status','--porcelain','--untracked-files=all'):
        raise RuntimeError('Source changed during target build')
    if code:
        text=(out/'target-build.log').read_text()
        if not a.expect_resource_block or 'Expected the separate bounded cave research descriptor' not in text:
            raise RuntimeError('Target build failed; retain the raw log')
        result={'result':'BLOCKED','reason':'Post-link mode storage exceeds the predeclared lab mesh 98,304-byte admission budget; this is not the original renderer budget or a measured hardware allocation ceiling',
                'commit':commit,'tree':tree,'environment':a.environment,'commands':commands,
                'compiled_app_exists':(out/'firmware.bin').exists(),'owner_runnable_package':False,
                'runtime_allocation_or_boot_tested':False,'physical_operations':[]}
    else:
        if a.expect_resource_block:raise RuntimeError('Expected resource block did not occur; inspect before packaging')
        audit=[sys.executable,str(scripts/'audit_elf.py'),'--repo',str(repo),'--build',str(out),'--compile-db',str(out/'compile_commands.json'),'--out',str(out/'audit')]
        if run('target-audit',audit):raise RuntimeError('Target audit failed')
        package=[sys.executable,str(scripts/'package_app.py'),'--repo',str(repo),'--build',str(out),'--environment',a.environment,
                 '--label',a.label,'--classification',a.classification,'--out',str(out/a.archive_name)]
        if run('package',package):raise RuntimeError('Package validation failed')
        result=json.loads((out/'package.log').read_text())
        result['commands']=commands
    result['outputs']={p.name:{'bytes':p.stat().st_size,'sha256':sha(p)} for p in sorted(out.iterdir()) if p.is_file() and p.name!='delivery-receipt.json'}
    result['source_checkout']=str(repo)
    result['reproducible_build_directory_pruned']=False
    if a.prune_reproducible_build:
        if build.resolve().parent!=(engine/'.pio/build').resolve():raise RuntimeError('Unexpected build path')
        shutil.rmtree(build)
        result['reproducible_build_directory_pruned']=True
    (out/'delivery-receipt.json').write_text(json.dumps(result,indent=2)+'\n')
    print(out/'delivery-receipt.json',flush=True)


if __name__=='__main__':main()
