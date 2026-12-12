#!/usr/bin/env python3
"""Parent's read-only audit of the sealed multi-branch delivery inventory."""
import argparse
import collections
import hashlib
import importlib.util
import json
import subprocess
import zipfile
from pathlib import Path, PurePosixPath

def sha(data): return hashlib.sha256(data).hexdigest()
def require(condition, message):
    if not condition: raise RuntimeError(message)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest',type=Path,required=True)
    parser.add_argument('--repo',type=Path,required=True)
    parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args()
    root=args.repo.resolve()
    def git(*words): return subprocess.check_output(['git',*words],cwd=root)
    pins=json.loads((root/'experiments/roofed-rendering-lab-001/SOURCE-PINS.json').read_text())
    allowed={r['sha']:r['tree'] for r in pins['build_sources'].values()}
    prefix='experiments/voxel-frontiers-003/'
    image_tool=root/(prefix+'tools/verify_packages.py')
    require(image_tool.read_bytes()==git('show',pins['build_sources']['control']['sha']+':'+prefix+'tools/verify_packages.py'),
            'Image parser differs from the pinned control source')
    spec=importlib.util.spec_from_file_location('pinned_image_parser',image_tool)
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    original=args.manifest.read_bytes();manifest=json.loads(original)
    require(manifest['status']=='DRAFT/HOLD' and manifest['physical_operations']==[], 'Unsupported delivery disposition')
    require(len(manifest['targets'])==13,'Unexpected target population')
    results=[]
    for target in manifest['targets']:
        archive=args.manifest.parent/target['package_relative_path']
        content=archive.read_bytes()
        require(sha(content)==target['package_sha256'] and len(content)==target['package_bytes'],'Sealed archive changed')
        with zipfile.ZipFile(archive) as z:
            names=z.namelist()
            require(z.testzip() is None and len(names)==len(set(n.casefold() for n in names)),'Archive CRC/name collision')
            for n in names:
                rel=PurePosixPath(n)
                require(not rel.is_absolute() and '..' not in rel.parts and '\\' not in n,'Unsafe archive name')
            require([n for n in names if n.lower().endswith('.bin')]==['firmware.bin'],'Not an isolated app-only package')
            files={n:z.read(n) for n in names}
        listed=json.loads(files.pop('package-manifest.json'))
        actual={n:{'bytes':len(v),'sha256':sha(v)} for n,v in sorted(files.items())}
        require(listed['files']==actual,'Archive manifest/member mismatch')
        source=json.loads(files['SOURCE.json']);receipt=json.loads(files['build-receipt.json'])
        resources=json.loads(files['resources.json'])
        commit=source['commit'];tree=source['tree']
        require(commit in allowed and allowed[commit]==tree,'Unapproved source pin')
        require(git('rev-parse',commit+'^{tree}').decode().strip()==tree,'Git tree mismatch')
        require(receipt['dirty'] is False,'Dirty source receipt')
        require(commit==receipt['commit']==listed['commit']==target['commit'],'Commit identities differ')
        require(tree==receipt['tree']==listed['tree']==target['tree'],'Tree identities differ')
        require(source['environment']==receipt['environment']==target['environment'],'Target mismatch')
        require(source['inputs']==receipt['inputs'],'Source input inventories differ')
        for path,digest in source['inputs'].items():
            require(sha(git('show',commit+':'+prefix+path))==digest,'Git input changed: '+path)
        fingerprint=sha(json.dumps(source['inputs'],sort_keys=True).encode())
        require(fingerprint==source['source_sha256']==receipt['source_sha256']==target['source_sha256'],'Source fingerprint mismatch')
        environment=receipt['build_environment']
        require(sha(json.dumps(environment,sort_keys=True).encode())==receipt['build_environment_sha256']==target['build_flags_sha256'],'Flag digest mismatch')
        require(environment['expanded_definitions']==target['definitions'],'Definitions differ from final matrix')
        defs={x.split('=',1)[0]:x.split('=',1)[1] if '=' in x else '1' for x in target['definitions']}
        for key,value in [('CAVERN_LAB_NATIVE','1'),('CAVERN_LAB_NATIVE_DEFAULT','1'),('F_CPU','240000000L'),('TANGENTS_LCD_HZ','40000000')]:
            require(defs.get(key)==value,'Unexpected native/clock profile: '+key)
        selected=[key for key in ('CAVERN_EMPTY_BRICKS','CAVERN_SURFACE_MESH','CAVERN_WIRE_PALETTE') if defs.get(key)=='1']
        require(len(selected)<=1,'Experimental backends combined in one app')
        if target['scene']=='plain Longwood Nightwood':
            require('CAVERN_SHAPE_LAB' not in defs and 'CAVERN_CRYSTAL_RUN' not in defs,'Plain Longwood replaced by shaped/Crystal scene')
        if target['scene']=='Roofed Atlas':require('CAVERN_NIGHT_FOREST' not in defs,'Atlas replaced by another world')
        image=files['firmware.bin'];elf=files['diagnostics/firmware.elf']
        inspected=module.inspect_image(image,target['id'])
        require(sha(image)==target['app_sha256'] and len(image)==target['app_bytes'],'App identity mismatch')
        require(sha(elf)==target['elf_sha256'] and image[0xb0:0xd0]==hashlib.sha256(elf).digest(),'App/ELF binding mismatch')
        require(fingerprint.encode() in image,'Embedded source fingerprint absent')
        for key,member in [('firmware.bin','firmware.bin'),('firmware.elf','diagnostics/firmware.elf'),('firmware.map','diagnostics/firmware.map'),('resources.json','resources.json')]:
            require(sha(files[member])==receipt['outputs'][key],'Build output receipt mismatch: '+key)
        require(source['app_offset']==0x10000 and source['app_partition_bytes']==0x140000 and len(image)<=0x140000,'App partition assumption mismatch')
        protocol=target['protocol'];protocol_bytes=git('show',protocol['commit']+':'+protocol['path'])
        require(files['BENCHMARK-CONTRACT.md']==protocol_bytes and sha(protocol_bytes)==protocol['sha256'],'Protocol source mismatch')
        require(source['physical_operations']==[] and source['physical_acceptance']=='NOT RUN','Unsupported physical claim')
        require(resources['fresh_default_world_samples']==76800 and resources['render_dimensions']==[320,240],'Reduced native sampling')
        require(resources['compiler_sizeof']==target['compiler_sizeof'],'Linked storage descriptor mismatch')
        require(resources['compiler_sizeof']['mode_storage_bytes']<=resources['storage_admission_limit_bytes'],'Admitted image exceeds declared storage budget')
        require('NOT SATISFIED' in files['START-HERE.md'].decode() and 'NOT SATISFIED' in target['no_unbounded_waits_gate'],'Missing mandatory wait HOLD')
        results.append({'id':target['id'],'environment':target['environment'],'scene':target['scene'],'commit':commit,'tree':tree,
                        'app_sha256':sha(image),'app_bytes':len(image),'package_sha256':sha(content),'package_bytes':len(content),
                        'source_input_count':len(source['inputs']),'image_checksum':'PASS','elf_binding':'PASS','protocol_git_bytes':'PASS',
                        'experimental_backends':selected,'session_bytes':resources['compiler_sizeof']['engine_bytes'],'physical_boot':'NOT RUN'})
    counts=dict(collections.Counter(r['scene'] for r in results))
    require(counts=={'Crystal Run 023':6,'Roofed Atlas':5,'plain Longwood Nightwood':2},'Unexpected scene matrix')
    output={'format':1,'result':'PASS for artifact custody and declared build admission only','manifest_sha256':sha(original),
            'packages':len(results),'scene_counts':counts,'physical_operations':[],'physical_boot':'NOT RUN',
            'no_unbounded_waits_gate':'NOT SATISFIED; mandatory HOLD','targets':results}
    args.out.parent.mkdir(parents=True,exist_ok=True);args.out.write_text(json.dumps(output,indent=2)+'\n')
    print(json.dumps({'result':output['result'],'packages':len(results),'scene_counts':counts,'manifest_sha256':sha(original),'physical_run':False}))

if __name__=='__main__':main()
