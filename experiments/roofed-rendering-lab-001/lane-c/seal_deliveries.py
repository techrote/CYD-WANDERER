#!/usr/bin/env python3
"""Seal completed cloud builds with uniform diagnostics/protocol; never opens devices."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import subprocess
import sys
import time
import zipfile


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--matrix',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--cpu',default='6')
    a=p.parse_args()
    if a.out.exists():raise RuntimeError('A sealed manifest is immutable; choose a new output for another revision')
    matrix=json.loads(a.matrix.read_text())
    if not matrix.get('finished_utc'):raise RuntimeError('Build matrix is still running')
    if any(v['state']!='PASS' for v in matrix['targets'].values()):raise RuntimeError('Unresolved build failure in matrix')
    scripts=Path(__file__).resolve().parent
    targets=[];blocked=[];normalizations=[]
    def run(command,log):
        with log.open('w') as stream:
            code=subprocess.run(['taskset','-c',a.cpu,*command],stdout=stream,stderr=subprocess.STDOUT).returncode
        if code:raise RuntimeError('Failed metadata audit; see '+str(log))
    for key,item in matrix['targets'].items():
        build=Path(item['output']);repo=Path(item['delivery']['source_checkout'])
        delivery=json.loads((build/'delivery-receipt.json').read_text())
        if delivery['result']=='BLOCKED':
            blocked.append({'id':key,**delivery});continue
        archives=list(build.glob('*.zip'))
        if len(archives)!=1:raise RuntimeError('Expected one owner ZIP in '+str(build))
        archive=archives[0]
        with zipfile.ZipFile(archive) as z:old_source=json.loads(z.read('SOURCE.json'))
        app_before=sha(build/'firmware.bin');elf_before=sha(build/'firmware.elf')
        zip_before=sha(archive)
        audit_cmd=[sys.executable,str(scripts/'audit_elf.py'),'--repo',str(repo),'--build',str(build),'--reuse-stack','--out',str(build/'audit')]
        run(audit_cmd,build/'seal-audit.log')
        assembly=(build/'audit/linked-hot-paths.asm').read_text()
        addresses=re.findall(r'^\s*([0-9a-f]+):\s+\S+\s+call\d*\s+\S+ <__divsf3>',assembly,re.M)
        if addresses:
            tool='/home/agent/.platformio/packages/toolchain-xtensa-esp32/bin/xtensa-esp32-elf-addr2line'
            location=subprocess.check_output([tool,'-a','-f','-C','-p','-e',str(build/'firmware.elf'),*addresses],text=True)
            (build/'audit/divide-call-sites.log').write_text(location)
        package_cmd=[sys.executable,str(scripts/'package_app.py'),'--repo',str(repo),'--build',str(build),
                     '--environment',old_source['environment'],'--label',old_source['label'],
                     '--classification',old_source['classification'],'--out',str(archive)]
        run(package_cmd,build/'seal-package.log')
        validated=json.loads((build/'seal-package.log').read_text())
        if app_before!=sha(build/'firmware.bin') or elf_before!=sha(build/'firmware.elf'):
            raise RuntimeError('Metadata sealing changed executable bytes')
        with zipfile.ZipFile(archive) as z:
            source=json.loads(z.read('SOURCE.json'))
            protocol=z.read('BENCHMARK-CONTRACT.md').decode()
            if 'All active worker joins and transport waits\nmust be bounded.' not in protocol:
                raise RuntimeError('Mandatory inherited-wait gate is absent')
        validated['commands']=delivery.get('commands',[])
        validated['metadata_seal_commands']=[audit_cmd,package_cmd]
        validated['source_checkout']=str(repo)
        validated['reproducible_build_directory_pruned']=delivery.get('reproducible_build_directory_pruned',False)
        validated['outputs']={x.name:{'bytes':x.stat().st_size,'sha256':sha(x)} for x in sorted(build.iterdir()) if x.is_file() and x.name!='delivery-receipt.json'}
        (build/'delivery-receipt.json').write_text(json.dumps(validated,indent=2)+'\n')
        resources=json.loads((build/'resources.json').read_text())
        audit=json.loads((build/'audit/target-audit.json').read_text())
        receipt=json.loads((build/'build-receipt.json').read_text())
        targets.append({'id':key,'environment':source['environment'],'classification':source['classification'],
            'scene':source['scene'],'commit':source['commit'],'tree':source['tree'],'source_sha256':source['source_sha256'],
            'package_filename':archive.name,'package_relative_path':key+'/'+archive.name,
            'package_bytes':archive.stat().st_size,'package_sha256':sha(archive),
            'app_bytes':validated['app']['bytes'],'app_sha256':validated['app']['sha256'],
            'elf_sha256':elf_before,'build_flags_sha256':receipt['build_environment_sha256'],
            'definitions':receipt['build_environment']['expanded_definitions'],
            'protocol':source['benchmark_contract'],'compiler_sizeof':resources['compiler_sizeof'],
            'static_dram_bytes':resources['static_dram_bytes'],'iram_sections_bytes':resources['iram_sections_bytes'],
            'startup_game_allocations_bytes':resources['startup_game_allocations_bytes'],
            'explicit_game_dma_and_task_stack_payload_bytes':resources['explicit_game_dma_and_task_stack_payload_bytes'],
            'storage_admission_limit_bytes':resources['storage_admission_limit_bytes'],
            'type_sizes':audit['linked_DWARF_type_sizes'],
            'precompiled_archive_count':len(audit['selected_precompiled_link_archives']),
            'compiled_translation_unit_count':len(audit['compiled_translation_units']),
            'physical_boot':'NOT RUN','no_unbounded_waits_gate':'NOT SATISFIED; mandatory HOLD'})
        normalizations.append({'id':key,'before_zip_sha256':zip_before,'after_zip_sha256':sha(archive),
                               'app_sha256_unchanged':app_before,'elf_sha256_unchanged':elf_before,
                               'scope':'Uniform strict protocol and host-only source/stack/instruction diagnostics; no firmware rebuild'})
        print(key,'sealed',flush=True)
    result={'format':1,'status':'DRAFT/HOLD','sealed_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),
            'native_output':[320,240],'fresh_samples':76800,'lcd_hz':40000000,'cpu_request_hz':240000000,
            'targets':targets,'blocked_targets':blocked,'metadata_normalizations':normalizations,
            'physical_operations':[],'emulator_used':False,
            'runtime_heap_largest_block_and_stack_highwater':'NOT MEASURED',
            'no_unbounded_waits_gate':'NOT SATISFIED by inherited LCD/touch/worker waits; all images remain HOLD',
            'resource_scope':'Linked sizeof and explicit storage/stack requests are not peak heap or a physical allocation/boot result',
            'tool_sha256':{x.name:sha(x) for x in (scripts/'seal_deliveries.py',scripts/'build_target.py',scripts/'audit_elf.py',scripts/'package_app.py')}}
    a.out.parent.mkdir(parents=True,exist_ok=True)
    a.out.write_text(json.dumps(result,indent=2)+'\n')
    print(a.out,flush=True)


if __name__=='__main__':main()
