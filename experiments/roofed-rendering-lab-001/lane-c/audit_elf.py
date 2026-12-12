#!/usr/bin/env python3
"""Inspect actual linked Xtensa hot paths and optionally reproduce stack objects."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import shlex
import subprocess


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--repo', type=Path, required=True)
    p.add_argument('--build', type=Path, required=True)
    p.add_argument('--compile-db', type=Path)
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--toolchain', type=Path, default=Path('/home/agent/.platformio/packages/toolchain-xtensa-esp32/bin'))
    a = p.parse_args()
    repo, build, out = a.repo.resolve(), a.build.resolve(), a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    elf = build/'firmware.elf'
    nm = subprocess.check_output([str(a.toolchain/'xtensa-esp32-elf-nm'), '-S', '-C', str(elf)], text=True)
    dis = subprocess.check_output([str(a.toolchain/'xtensa-esp32-elf-objdump'), '-d', '-C', str(elf)], text=True)
    wanted = ('Cavern::rayPrepared(', 'Cavern::shapedRay(', 'Cavern::startProjection(',
              'Cavern::renderRow(', 'Cavern::projectMesh(', 'Cavern::meshHit(', 'Cavern::meshShade(',
              'Cavern::buildMesh(', 'Cavern::beginMesh(', 'Session::renderRow(',
              'LovyanStreamSink::submit(', 'LovyanStreamSink::wait(', 'swapRgb565Scalar(',
              'Esp32Rows::forRows(', 'Esp32Rows::render(', 'MeasuredProjection::forRows(',
              'Bus_SPI::writeBytes(', 'Bus_SPI::wait(', 'Bus_SPI::writeCommand(',
              'spiSimpleTransaction', 'spiTransferShortNL')
    sizes = {}
    for line in nm.splitlines():
        match = re.match(r'^([0-9a-f]+)\s+([0-9a-f]+)\s+\w\s+(.+)$', line)
        if match:
            sizes[match[3]] = {'address': '0x'+match[1], 'linked_bytes': int(match[2],16)}
    selected, name, lines = {}, None, []
    def finish():
        if name is not None and any(value in name for value in wanted):
            selected[name] = lines.copy()
    for line in dis.splitlines():
        match = re.match(r'^([0-9a-f]+) <(.+)>:$', line)
        if match:
            finish();name=match[2];lines=[line]
        elif name is not None:
            lines.append(line)
    finish()
    functions = {}
    for name, lines in selected.items():
        assembly = '\n'.join(lines)
        instructions = []
        for line in lines:
            match = re.match(r'^\s*[0-9a-f]+:\s+[0-9a-f]+\s+(\S+)\s*(.*)$', line)
            if match:
                instructions.append((match[1],match[2]))
        entry = re.search(r'\bentry\s+a1,\s*([0-9xa-f]+)',assembly)
        functions[name] = {**sizes.get(name,{}),
            'entry_stack_frame_bytes':int(entry[1],0) if entry else None,
            'instruction_count':len(instructions),
            'stack_relative_load_instructions':sum(op.startswith(('l32i','l16','l8','lsi')) and re.search(r',\s*a1(?:,|$)',operand) is not None for op,operand in instructions),
            'stack_relative_store_instructions':sum(op.startswith(('s32i','s16','s8','ssi')) and re.search(r',\s*a1(?:,|$)',operand) is not None for op,operand in instructions),
            'single_precision_instructions':sum(op.endswith('.s') for op,_ in instructions),
            'direct_call_instructions':sum(op.startswith('call') and not op.startswith('callx') for op,_ in instructions),
            'indirect_call_instructions':sum(op.startswith('callx') for op,_ in instructions)}
    (out/'linked-hot-paths.asm').write_text('\n\n'.join('\n'.join(v) for v in selected.values())+'\n')
    stack_commands, stack_files = [], {}
    if a.compile_db:
        database = json.loads(a.compile_db.read_text())
        wanted_sources = ('cavern/cavern.cpp','platform/cavern_esp32/main.cpp','vendor/visions/src/esp32.cpp')
        for item in database:
            source = Path(item['file'])
            if not source.is_absolute():source=Path(item['directory'])/source
            if not any(str(source).endswith(value) for value in wanted_sources):continue
            args = item.get('arguments') or shlex.split(item['command'])
            command = []
            skip = False
            for i, value in enumerate(args):
                if skip:skip=False;continue
                if value in ('-o','-MF','-MT','-MQ'):
                    skip=True;continue
                if value in ('-MMD','-MD','-MP'):continue
                command.append(value)
            stem = 'stack-'+str(source.relative_to(repo/'experiments/voxel-frontiers-003')).replace('/','-')
            obj = out/(stem+'.o')
            command += ['-fstack-usage','-o',str(obj)]
            proc = subprocess.run(command,cwd=item['directory'],capture_output=True,text=True)
            (out/(stem+'.log')).write_text(proc.stdout+proc.stderr)
            if proc.returncode:raise RuntimeError('Supplementary stack compile failed: '+stem)
            stack_commands.append(command)
            for file in out.glob(stem+'*.su'):
                stack_files[file.name]=file.read_text().splitlines()
    receipt = json.loads((build/'build-receipt.json').read_text())
    result = {'format':1,'result':'PASS','environment':receipt['environment'],
        'commit':receipt['commit'],'tree':receipt['tree'],'elf_sha256':sha(elf),
        'functions':functions,'supplementary_stack_commands':stack_commands,'supplementary_stack_rows':stack_files,
        'compile_database_sha256':sha(a.compile_db) if a.compile_db else None,
        'scope':'Actual linked instructions and entry-frame allocations. Stack-relative operations include locals/arguments and are not all register spills. Supplementary objects add only -fstack-usage and are not linked firmware.',
        'limits':'No cycles, complete transitive stack depth, dynamic heap, hardware cache behavior or physical high-water is inferred. Indirect calls prevent complete static stack certification.',
        'physical_operations':[]}
    (out/'target-audit.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({'result':'PASS','environment':result['environment'],'functions':len(functions),'stack_translation_units':len(stack_commands),'out':str(out)}))


if __name__ == '__main__':
    main()
