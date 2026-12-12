#!/usr/bin/env python3
"""Exercise package rejection oracles in private archives; no device operations."""
from pathlib import Path
import argparse
import hashlib
import json
import tempfile
import warnings
import zipfile

import package_app


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--repo',type=Path,required=True)
    p.add_argument('--archive',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--scratch-dir',type=Path)
    a=p.parse_args()
    positive=package_app.verify(a.archive,a.repo.resolve())
    with zipfile.ZipFile(a.archive) as archive:
        original={name:archive.read(name) for name in archive.namelist()}
    results=[]
    cases=[('corrupt-app-payload','XOR checksum'),
           ('different-elf','App and ELF differ'),
           ('extra-binary','Package is not app-only'),
           ('changed-source-blob','Source blob mismatch'),
           ('changed-flags','Expanded build flags digest differs'),
           ('duplicate-member','Duplicate ZIP member'),
           ('unsafe-member','Unsafe archive member')]
    source=json.loads(original['SOURCE.json'])
    if 'benchmark_contract' in source:
        cases.append(('changed-protocol','Benchmark protocol is not its pinned Git blob'))
    if 'cavern/mesh_backend.inc' in source['inputs']:
        cases.append(('changed-mesh-include','Source blob mismatch: cavern/mesh_backend.inc'))
    with tempfile.TemporaryDirectory(prefix='roof-lab-package-guards-',dir=a.scratch_dir) as folder:
        for name,expected in cases:
            data=original.copy()
            if name=='corrupt-app-payload':
                binary=bytearray(data['firmware.bin']);binary[0x300]^=1
                data['firmware.bin']=bytes(binary)
            elif name=='different-elf':
                data['diagnostics/firmware.elf']+=b'\0'
            elif name=='extra-binary':
                data['unexpected.bin']=b'negative-control'
            elif name=='changed-source-blob':
                source=json.loads(data['SOURCE.json'])
                source['inputs'][next(iter(source['inputs']))]='0'*64
                data['SOURCE.json']=(json.dumps(source,indent=2)+'\n').encode()
            elif name=='changed-flags':
                receipt=json.loads(data['build-receipt.json'])
                receipt['build_environment']['expanded_definitions'].append('NEGATIVE_CONTROL=1')
                data['build-receipt.json']=(json.dumps(receipt,indent=2)+'\n').encode()
            elif name=='unsafe-member':
                data['../negative-control.txt']=b'not-extracted'
            elif name=='changed-protocol':
                data['BENCHMARK-CONTRACT.md']+=b'\nNegative control: an unreviewed protocol change.\n'
                source=json.loads(data['SOURCE.json'])
                source['benchmark_contract']['sha256']=sha(data['BENCHMARK-CONTRACT.md'])
                data['SOURCE.json']=(json.dumps(source,indent=2)+'\n').encode()
            elif name=='changed-mesh-include':
                source=json.loads(data['SOURCE.json'])
                source['inputs']['cavern/mesh_backend.inc']='0'*64
                data['SOURCE.json']=(json.dumps(source,indent=2)+'\n').encode()
            # Refresh the outer manifest deliberately: structural/image/source
            # checks must reject the change even when ZIP CRC/member hashes agree.
            manifest=json.loads(data.pop('package-manifest.json'))
            manifest['files']={key:{'bytes':len(value),'sha256':sha(value)} for key,value in sorted(data.items())}
            data['package-manifest.json']=(json.dumps(manifest,indent=2)+'\n').encode()
            candidate=Path(folder)/(name+'.zip')
            with warnings.catch_warnings():
                warnings.simplefilter('ignore',UserWarning)
                with zipfile.ZipFile(candidate,'w',zipfile.ZIP_STORED) as archive:
                    for key,value in data.items():archive.writestr(key,value)
                    if name=='duplicate-member':archive.writestr('firmware.bin',data['firmware.bin'])
            try:
                package_app.verify(candidate,a.repo.resolve())
            except RuntimeError as error:
                if expected.lower() not in str(error).lower():
                    raise RuntimeError(f'{name} failed for unexpected reason: {error}') from error
                results.append({'case':name,'expected_rejection':expected,'observed':str(error),'result':'PASS'})
            else:
                raise RuntimeError('Negative package was accepted: '+name)
            candidate.unlink()
    result={'format':1,'result':'PASS','positive_archive_sha256':positive['archive_sha256'],
            'commit':positive['commit'],'environment':positive['environment'],'tests':results,
            'outer_hashes_refreshed':True,'source_checkout_mutated':False,'physical_operations':[]}
    a.out.parent.mkdir(parents=True,exist_ok=True)
    a.out.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))


if __name__=='__main__':main()
