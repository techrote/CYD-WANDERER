#!/usr/bin/env python3
"""Recompile two exact translation units for stack metadata; never relink firmware."""
import argparse
import hashlib
import json
from pathlib import Path
import shlex
import subprocess

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,required=True)
    parser.add_argument('--database',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    root=args.source.resolve(); out=args.output.resolve(); out.mkdir(parents=True,exist_ok=True)
    database=args.database.resolve()
    records=json.loads(database.read_text()); selected=[]
    for item in records:
        path=Path(item['file'])
        if not path.is_absolute():path=Path(item['directory'])/path
        path=path.resolve()
        if path not in (root/'cavern/cavern.cpp',root/'platform/cavern_esp32/main.cpp'):continue
        command=item.get('arguments') or shlex.split(item['command'])
        command=list(command)
        label='cavern' if path.name=='cavern.cpp' else 'adapter'
        object_path=out/(label+'.o')
        if '-o' not in command:raise RuntimeError('Compilation database has no explicit output')
        command[command.index('-o')+1]=str(object_path)
        if '-fstack-usage' not in command:command.append('-fstack-usage')
        with (out/(label+'-compile.log')).open('w') as log:
            subprocess.run(command,cwd=item['directory'],stdout=log,stderr=subprocess.STDOUT,check=True)
        stack=out/(label+'.su')
        if not stack.is_file():raise RuntimeError('Compiler did not emit expected stack metadata')
        selected.append({'translation_unit':str(path.relative_to(root)),'source_sha256':hashlib.sha256(path.read_bytes()).hexdigest(),
                         'exact_production_command_plus_stack_metadata':command,'stack_frames':stack.read_text().splitlines(),
                         'stack_file_sha256':hashlib.sha256(stack.read_bytes()).hexdigest()})
    if len(selected)!=2:raise RuntimeError('Expected exactly the cave and actual adapter translation units')
    receipt={'schema':1,'result':'PASS','commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),
             'tree':subprocess.check_output(['git','rev-parse','HEAD^{tree}'],cwd=root,text=True).strip(),
             'database_sha256':hashlib.sha256(database.read_bytes()).hexdigest(),'translation_units':selected,
             'scope':'Static per-function Xtensa compiler stack estimates with production flags plus -fstack-usage; does not sum transitive call depth.',
             'physical_stack_highwater':'NOT MEASURED','physical_status':'PHYSICAL NOT RUN','physical_operations':[]}
    (out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
    print(json.dumps({'result':'PASS','commit':receipt['commit'],'translation_units':[x['translation_unit'] for x in selected]},indent=2))

if __name__=='__main__':
    main()
