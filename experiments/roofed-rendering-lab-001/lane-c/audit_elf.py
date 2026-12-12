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
    p.add_argument('--reuse-stack', action='store_true', help='Preserve an existing verified stack supplement while extending this same ELF audit')
    p.add_argument('--out', type=Path, required=True)
    p.add_argument('--toolchain', type=Path, default=Path('/home/agent/.platformio/packages/toolchain-xtensa-esp32/bin'))
    a = p.parse_args()
    repo, build, out = a.repo.resolve(), a.build.resolve(), a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    elf = build/'firmware.elf'
    nm = subprocess.check_output([str(a.toolchain/'xtensa-esp32-elf-nm'), '-S', '-C', str(elf)], text=True)
    dis = subprocess.check_output([str(a.toolchain/'xtensa-esp32-elf-objdump'), '-d', '-C', str(elf)], text=True)
    debug = subprocess.check_output([str(a.toolchain/'xtensa-esp32-elf-readelf'), '--debug-dump=info', str(elf)], text=True)
    type_sizes = {}
    for match in re.finditer(r'<\d+><[0-9a-f]+>: Abbrev Number: \d+ \(DW_TAG_(?:structure|class)_type\)',debug):
        record=debug[match.end():debug.find('Abbrev Number:',match.end())]
        name=re.search(r'DW_AT_name\s*:\s*(?:\(indirect string, offset: 0x[0-9a-f]+\):\s*)?([^\n]+)',record)
        size=re.search(r'DW_AT_byte_size\s*:\s*(0x[0-9a-f]+|\d+)',record)
        if name and size and name[1].strip() in ('Projection','RayOrigin','RayHit','Cavern','Session','MeshStats'):
            type_sizes.setdefault(name[1].strip(),set()).add(int(size[1],0))
    wanted = ('Cavern::rayPrepared(', 'Cavern::rayLimited(', 'Cavern::shapedRay(', 'Cavern::shadeSurfaceVertexLit(',
              'Cavern::startProjection(', 'Cavern::projectThrough(',
              'Cavern::renderRow(', 'Cavern::renderWireRow(', 'Cavern::projectMesh(', 'Cavern::meshHit(',
              'Cavern::meshPixelHit(', 'Cavern::meshHitResolved(', 'Cavern::meshShade(',
              'Cavern::buildMesh(', 'Cavern::beginMesh(', 'Session::renderRow(', 'Session::renderWireRow(',
              # GCC8 Xtensa emits $isra clones that binutils does not demangle.
              # Include the real row/shading callbacks behind their tiny trampolines.
              '14projectThrough', '11projectMesh',
              'LovyanStreamSink::submit(', 'LovyanStreamSink::wait(', 'swapRgb565Scalar(',
              'Esp32Rows::forRows(', 'Esp32Rows::render(', 'MeasuredProjection::forRows(',
              'Bus_SPI::writeBytes(', 'Bus_SPI::wait(', 'Bus_SPI::writeCommand(',
              'spiSimpleTransaction', 'spiTransferShortNL', '__divsf3')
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
            'float_divide_helper_call_sites':sum(op.startswith('call') and '<__divsf3>' in operand for op,operand in instructions),
            'direct_call_instructions':sum(op.startswith('call') and not op.startswith('callx') for op,_ in instructions),
            'indirect_call_instructions':sum(op.startswith('callx') for op,_ in instructions)}
    (out/'linked-hot-paths.asm').write_text('\n\n'.join('\n'.join(v) for v in selected.values())+'\n')
    stack_commands, stack_files = [], {}
    preserved_database_sha = None
    if a.reuse_stack:
        previous=json.loads((out/'target-audit.json').read_text())
        if previous['elf_sha256']!=sha(elf):raise RuntimeError('Cannot reuse stack results from a different ELF')
        preserved_database_sha=previous['compile_database_sha256']
        if preserved_database_sha!=sha(build/'compile_commands.json'):raise RuntimeError('Stack command database changed')
        stack_commands=previous['supplementary_stack_commands']
        stack_files=previous['supplementary_stack_rows']
        if a.compile_db:raise RuntimeError('Choose fresh stack compilation or same-ELF reuse')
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
    # These archive members were selected by the linker according to its map;
    # merely listing an unused -l option is not counted as a used archive.
    link_inputs = {}
    for match in re.finditer(r'(/[^\s()]+\.a)\(([^)\n]+)\)',(build/'firmware.map').read_text()):
        archive=Path(match[1])
        if '/packages/' not in str(archive):continue
        key=str(archive).split('/packages/',1)[1]
        if key not in link_inputs:
            if not archive.is_file():raise RuntimeError('Linked package archive is unavailable: '+str(archive))
            link_inputs[key]={'bytes':archive.stat().st_size,'sha256':sha(archive),'selected_members':set()}
        link_inputs[key]['selected_members'].add(match[2])
    for value in link_inputs.values():value['selected_members']=sorted(value['selected_members'])
    compiled_sources = {}
    database_path = build/'compile_commands.json'
    if database_path.exists():
        for item in json.loads(database_path.read_text()):
            source=Path(item['file'])
            if not source.is_absolute():source=Path(item['directory'])/source
            source=source.resolve()
            if not source.is_file():raise RuntimeError('Compiled translation unit is unavailable: '+str(source))
            compiled_sources[str(source)]={'bytes':source.stat().st_size,'sha256':sha(source)}
    tool_root=a.toolchain.parent
    tool_files=[a.toolchain/('xtensa-esp32-elf-'+name) for name in ('gcc','g++','as','ld','ar','objcopy')]
    for name in ('cc1','cc1plus','collect2'):
        tool_files.extend(tool_root.glob('libexec/gcc/xtensa-esp32-elf/*/'+name))
    compiler_inputs={str(path.relative_to(tool_root)):{'bytes':path.stat().st_size,'sha256':sha(path)} for path in tool_files if path.is_file()}
    result = {'format':1,'result':'PASS','environment':receipt['environment'],
        'commit':receipt['commit'],'tree':receipt['tree'],'elf_sha256':sha(elf),
        'functions':functions,'linked_DWARF_type_sizes':{k:sorted(v) for k,v in type_sizes.items()},
        'supplementary_stack_commands':stack_commands,'supplementary_stack_rows':stack_files,
        'compile_database_sha256':sha(a.compile_db) if a.compile_db else preserved_database_sha,
        'selected_precompiled_link_archives':link_inputs,
        'compiled_translation_units':compiled_sources,
        'compiler_tool_inputs':compiler_inputs,
        'installed_input_scope':'Hashes cover every compilation-database translation unit, including Arduino core sources, selected precompiled package archives, and compiler drivers/backends/binutils. Existing build receipts inventory project sources, external-library headers/sources and selected SDK configuration headers. This is not a claim to hash every system header or host shared library.',
        'float_divide_scope':'Static call sites to the linked __divsf3 helper are counted, not dynamic calls or cycles. Its actual linked body is included; this Xtensa libgcc helper uses single-precision FPU instructions. Source-level division is not assumed to be one instruction or wholly software floating point.',
        'link_archive_scope':'Archives with selected members named in the linker map; section garbage collection can discard some selected sections. No runtime timing is inferred.',
        'scope':'Actual linked instructions and entry-frame allocations. Stack-relative operations include locals/arguments and are not all register spills. Supplementary objects add only -fstack-usage and are not linked firmware.',
        'limits':'No cycles, complete transitive stack depth, dynamic heap, hardware cache behavior or physical high-water is inferred. Indirect calls prevent complete static stack certification.',
        'physical_operations':[]}
    (out/'target-audit.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({'result':'PASS','environment':result['environment'],'functions':len(functions),'stack_translation_units':len(stack_commands),'out':str(out)}))


if __name__ == '__main__':
    main()
