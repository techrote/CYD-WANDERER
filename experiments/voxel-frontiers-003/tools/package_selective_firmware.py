#!/usr/bin/env python3
"""Read back one independently linked image into a source-bound HOLD package."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zipfile

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True, help='Exact repository checkout')
    parser.add_argument('--label', required=True, choices=['frozen006','historical008','candidate008','historical009'])
    parser.add_argument('--nm', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args=parser.parse_args()
    display_name={'frozen006':'PR6-Frontiers004-baseline',
                  'historical008':'Roofed008-full-historical-source',
                  'candidate008':'Roofed008-selective-performance-candidate',
                  'historical009':'Roofed009-warm-cool-opt-in-source'}[args.label]
    repo=args.source.resolve(); root=repo/'experiments/voxel-frontiers-003'
    build=root/'.pio/build/cyd-cavern-research'
    out=args.output.resolve(); out.mkdir(parents=True,exist_ok=True)
    def git(*argv):
        return subprocess.check_output(['git',*argv],cwd=repo,text=True).strip()
    commit,tree=git('rev-parse','HEAD'),git('rev-parse','HEAD^{tree}')
    assert not git('status','--porcelain'), 'Source is dirty'
    receipt=json.loads((build/'build-receipt.json').read_text())
    assert receipt['commit']==commit and receipt['tree']==tree and receipt['dirty'] is False
    assert receipt['target']=='cavern-research-firmware'
    for rel,expected in receipt['outputs'].items():
        assert digest(build/rel)==expected, 'Changed output: '+rel
    for rel,expected in receipt['inputs'].items():
        assert digest(root/rel)==expected, 'Changed source: '+rel
    app=(build/'firmware.bin').read_bytes()
    assert receipt['source_sha256'].encode() in app, 'Missing embedded production-source hash'
    assert len(app)>0x20 and app[0]==0xe9, 'Not an ESP application'
    # Parse actual binary table. Respect this target's app partition, not device flash alone.
    table=(build/'partitions.bin').read_bytes(); partitions=[]
    for start in range(0,len(table)-31,32):
        magic,kind,subtype,offset,size,label,flags=struct.unpack_from('<HBBII16sI',table,start)
        if magic in (0xffff,0xebeb): break
        assert magic==0x50aa, 'Malformed partition table'
        partitions.append({'type':kind,'subtype':subtype,'offset':offset,'bytes':size,
                           'label':label.split(b'\0',1)[0].decode(),'flags':flags})
    selected=next(x for x in partitions if x['type']==0 and x['offset']==0x10000)
    assert len(app)<=selected['bytes'] and selected['offset']+selected['bytes']<=4194304
    symbols=subprocess.check_output([str(args.nm),'-C','--defined-only',str(build/'firmware.elf')],text=True)
    defined=[line for line in symbols.splitlines() if re.match(r'^[0-9a-fA-F]+\s+[A-Za-z]\s',line)]
    forbidden=re.compile(r'tangents::(?:aviator|sideworld|isometric|Engine)\b|(?:Plasma|Spectral|Warp)Scene|DebugConsole')
    unexpected=[line for line in defined if forbidden.search(line)]
    assert not unexpected, 'Unrelated linked renderer/console symbols: '+repr(unexpected)
    assert any('Cavern::project' in line or 'Cavern::prepare' in line for line in defined)
    (out/'defined-symbols.txt').write_text(symbols)
    dwarf=subprocess.check_output(['readelf','--debug-dump=info',str(build/'firmware.elf')],text=True)
    projection_sizes=sorted(set(int(x) for x in re.findall(r'DW_AT_name\s*: [^\n]*\bProjection\s*\n[^\n]*DW_AT_byte_size\s*:\s*(\d+)',dwarf)))
    resources=json.loads((build/'resources.json').read_text())
    assert resources['compiler_sizeof']['mode']==3
    identity={
        'schema':1,'label':args.label,'display_name':display_name,'commit':commit,'tree':tree,'environment':'cyd-cavern-research',
        'packager_sha256':digest(Path(__file__)),
        'packager_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=Path(__file__).resolve().parents[3],text=True).strip(),
        'disposition':'Draft/HOLD','physical_status':'PHYSICAL NOT RUN','physical_operations':[],
        'app_sha256':digest(build/'firmware.bin'),'app_bytes':len(app),'app_partition':selected,
        'partitions':partitions,'source_sha256':receipt['source_sha256'],
        'source_inputs':receipt['inputs'],'toolchain':receipt['resolved_packages'],
        'compiler':receipt['compiler'],'resource_manifest':resources,
        'linked_defined_symbols':len(defined),'unrelated_renderer_console_matches':unexpected,
        'projection_object_dwarf_bytes':projection_sizes,
        'projection_declared_copy_budget':{'maximum_declared_copies':2 if projection_sizes else 0,
            'bytes':2*max(projection_sizes) if projection_sizes else 0,
            'scope':'Conservative source-level declaration budget for loop plus nonbanded prepare; optimizer lifetime reuse and true call-chain high-water are not measured.'},
        'definition': 'Symbol gate examines definitions in the linked ELF; map is retained for separate object review.',
        'normal_clock_hz':40000000,'render_dimensions':[160,120],'panel_dimensions':[320,240],
        'peak_heap_stack':'NOT MEASURED. Accounted payload and unresolved RTOS/driver/allocator costs are in resources.json.',
        'display_claim':'RGB565 double strips; no physical SPI or panel timing measured.',
        'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),
    }
    (out/'IDENTITY.json').write_text(json.dumps(identity,indent=2)+'\n')
    with tempfile.TemporaryDirectory(prefix='roofed-package-',dir=out) as temp:
        stage=Path(temp)/('CYD-'+display_name+'-'+commit[:12])
        stage.mkdir()
        for name in ('firmware.bin','bootloader.bin','partitions.bin','firmware.elf','firmware.map','resources.json','build-receipt.json'):
            shutil.copy2(build/name,stage/name)
        shutil.copy2(out/'IDENTITY.json',stage/'IDENTITY.json')
        shutil.copy2(out/'defined-symbols.txt',stage/'defined-symbols.txt')
        for relative in receipt['inputs']:
            target=stage/'source'/relative;target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(root/relative,target)
        shutil.copytree(root/'vendor/notices',stage/'licenses')
        (stage/'START-HERE.md').write_text(
            '# '+display_name+' — Draft/HOLD\n\n'
            'Internal receipt label: '+args.label+'. Actual app source: '+commit+'.\n\n'
            'The internal frozen006 label means PR #6 / Frontiers 004 at d830740d, not a Roofed 006 revision. '
            'The selected performance candidate, full historical Roofed 008, and opt-in warm/cool Roofed 009 are separate images.\n\n'
            '**PHYSICAL NOT RUN.** This is a newly compiled image at the exact source and tree in IDENTITY.json.\n\n'
            'Use issue #9 to coordinate a separately authorized physical session. No device operation was performed to create this package.\n\n'
            'Application offset is 0x10000; verify the actual board and partition table before any later app-only write. '
            'Retain the currently accepted image and overwritten span first. Included bootloader/table files are for provenance, '
            'not instructions to replace them. Do not erase NVS or boot selection to try this candidate.\n\n'
            'Candidate008 boots at the frozen #6 controls, grid look, 40 MHz and original projection path. '
            'Serial v and b independently opt into joined projection and strip overlap. Send ? sparsely; continuous status '
            'monitoring has caused a historical once-per-second hitch. Reboot returns both optional paths to off.\n\n'
            'Historical008 is a separate unmodified-source rebuild and retains its historical experimental controls; '
            'it is not the selective candidate. Source equality does not transfer physical acceptance between binaries.\n\n'
            'Rollback: use the exact pre-test app image and its readback receipt, not another build with a similar filename. '
            'For source rollback select d830740d24ecd5405d8491469dba0b25e634b03a. '
            'Every actual image used must be matched to its own SHA-256.\n')
        inventory={str(x.relative_to(stage)):{'sha256':digest(x),'bytes':x.stat().st_size}
                   for x in sorted(stage.rglob('*')) if x.is_file()}
        (stage/'MANIFEST.json').write_text(json.dumps({'physical_status':'PHYSICAL NOT RUN','files':inventory},indent=2)+'\n')
        archive=out/(stage.name+'.zip')
        with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
            for x in sorted(stage.rglob('*')):
                if x.is_file():
                    z.write(x,str(Path(stage.name)/x.relative_to(stage)))
        # Fresh ZIP readback; binary and every source/output file must retain exact bytes.
        with zipfile.ZipFile(archive) as z:
            for rel,entry in inventory.items():
                data=z.read(stage.name+'/'+rel)
                assert len(data)==entry['bytes'] and hashlib.sha256(data).hexdigest()==entry['sha256']
    result={'archive':archive.name,'bytes':archive.stat().st_size,'sha256':digest(archive),
            'commit':commit,'tree':tree,'readback':'PASS','physical_status':'PHYSICAL NOT RUN'}
    (out/'PACKAGE-RECEIPT.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))

if __name__=='__main__':
    main()
