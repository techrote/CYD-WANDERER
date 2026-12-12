#!/usr/bin/env python3
"""Create or verify an app-only roof-lab archive; never opens a device."""
from pathlib import Path, PurePosixPath
import argparse
import hashlib
import json
import subprocess
import sys
import zipfile

BASE = '1e579c617395fd44cb869ee819696d10527cc40b'
ROLLBACK = 'a02114f434c0633997f4d128970c7a819d7012ba57fdff1765c734e5fb373e56'
SCALAR = '81a6155bca928dd27bdad1b6d58dd1efcf69da56780d17e37082d927785e93b0'
PREFIX = 'experiments/voxel-frontiers-003/'
PROTOCOL_COMMIT = 'ae5675796c3487be1a1ffaa837423f1087fa46f0'
PROTOCOL_PATH = 'experiments/roofed-rendering-lab-001/BENCHMARK-CONTRACT.md'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def need(value, text):
    if not value:
        raise RuntimeError(text)


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args])


def load_tools(repo):
    folder = repo / PREFIX / 'tools'
    sys.path.insert(0, str(folder))
    from verify_packages import inspect_image, inspect_partitions
    from elf_resources import inspect_elf
    from cavern_identity import inputs, fingerprint
    return inspect_image, inspect_partitions, inspect_elf, inputs, fingerprint


def verify(archive, repo):
    image_reader, _, _, _, _ = load_tools(repo)
    with zipfile.ZipFile(archive) as z:
        need(z.testzip() is None, 'ZIP CRC failure')
        names = z.namelist()
        need(len(names)==len(set(names)), 'Duplicate ZIP member')
        for name in names:
            p = PurePosixPath(name)
            need(not p.is_absolute() and '..' not in p.parts and '\\' not in name, 'Unsafe archive member')
        data = {name:z.read(name) for name in names}
    manifest = json.loads(data.pop('package-manifest.json'))
    need(manifest['format']==1 and manifest['kind']=='roofed-lab-app-only', 'Wrong package kind')
    need(manifest['files']=={name:{'bytes':len(value),'sha256':sha(value)} for name,value in sorted(data.items())}, 'Manifest mismatch')
    need([name for name in data if name.endswith('.bin')]==['firmware.bin'], 'Package is not app-only')
    source = json.loads(data['SOURCE.json'])
    receipt = json.loads(data['build-receipt.json'])
    need(source['commit']==receipt['commit']==manifest['commit'], 'Commit mismatch')
    need(source['tree']==receipt['tree']==manifest['tree'], 'Tree mismatch')
    need(receipt['dirty'] is False, 'Build was dirty')
    need(source['environment']==receipt['environment'], 'Environment identity differs')
    need(sha(json.dumps(receipt['build_environment'],sort_keys=True).encode())==receipt['build_environment_sha256']==source['build_environment_sha256'], 'Expanded build flags digest differs')
    need(sha(json.dumps(receipt['installed_source_inputs'],sort_keys=True).encode())==receipt['installed_source_inputs_sha256'], 'Installed dependency inventory digest differs')
    need(git(repo,'rev-parse',source['commit']+'^{tree}').decode().strip()==source['tree'], 'Git tree mismatch')
    for name, expected in source['inputs'].items():
        need(sha(git(repo,'show',source['commit']+':'+PREFIX+name))==expected, 'Source blob mismatch: '+name)
    identity = sha(json.dumps(source['inputs'],sort_keys=True).encode())
    need(identity==source['source_sha256']==receipt['source_sha256'], 'Source fingerprint mismatch')
    need(identity.encode() in data['firmware.bin'], 'App lacks exact source fingerprint')
    image = image_reader(data['firmware.bin'], 'lab application')
    need(data['firmware.bin'][0xb0:0xd0]==hashlib.sha256(data['diagnostics/firmware.elf']).digest(), 'App and ELF differ')
    need(image['bytes']<=0x140000 and source['app_offset']==0x10000, 'App slot bounds invalid')
    for name in ('firmware.bin','firmware.elf','firmware.map','resources.json'):
        member = 'diagnostics/'+name if name in ('firmware.elf','firmware.map') else name
        need(sha(data[member])==receipt['outputs'][name], 'Build output mismatch: '+name)
    need(source['physical_operations']==[] and source['physical_acceptance']=='NOT RUN', 'Unsupported physical claim')
    need(source['rollback_original_app_sha256']==ROLLBACK, 'Rollback identity differs')
    if 'benchmark_contract' in source:
        protocol=source['benchmark_contract']
        need(sha(data['BENCHMARK-CONTRACT.md'])==protocol['sha256'], 'Benchmark protocol digest differs')
        need(git(repo,'show',protocol['commit']+':'+protocol['path'])==data['BENCHMARK-CONTRACT.md'], 'Benchmark protocol is not its pinned Git blob')
    return {'result':'PASS','archive':str(archive),'archive_sha256':sha(Path(archive).read_bytes()),
            'archive_bytes':Path(archive).stat().st_size, 'app':image,'environment':receipt['environment'],
            'commit':source['commit'],'tree':source['tree'],'members':len(names),
            'checks':'ZIP CRC/member hashes, exact Git input blobs/tree, embedded source fingerprint, classic ESP32 DIO40/4MiB image checksum/digest, app→ELF binding and app0 bounds',
            'physical_run':False}


def create(args):
    repo, build = args.repo.resolve(), args.build.resolve()
    image_reader, partition_reader, elf_reader, inputs, fingerprint = load_tools(repo)
    need(not git(repo,'status','--porcelain','--untracked-files=all').strip(), 'Commit complete source before packaging')
    commit = git(repo,'rev-parse','HEAD').decode().strip()
    tree = git(repo,'rev-parse','HEAD^{tree}').decode().strip()
    receipt = json.loads((build/'build-receipt.json').read_text())
    need(receipt['commit']==commit and receipt['tree']==tree and receipt['dirty'] is False, 'Build receipt is not this clean exact source')
    need(receipt['environment']==args.environment, 'Wrong target environment')
    production = inputs()
    need(receipt['inputs']==production and receipt['source_sha256']==fingerprint(production), 'Build source dependencies changed')
    for name, expected in receipt['outputs'].items():
        need(sha((build/name).read_bytes())==expected, 'Build output changed: '+name)
    firmware, elf = (build/'firmware.bin').read_bytes(), (build/'firmware.elf').read_bytes()
    image = image_reader(firmware,'lab application')
    partitions = partition_reader((build/'partitions.bin').read_bytes())
    app = next(p for p in partitions if p['name']=='app0')
    need(app['offset']==0x10000 and app['bytes']==0x140000 and len(firmware)<=app['bytes'], 'Unexpected app0 layout')
    need(firmware[0xb0:0xd0]==hashlib.sha256(elf).digest(), 'Application is not bound to this ELF')
    resources = json.loads((build/'resources.json').read_text())
    for name, expected in elf_reader(build/'firmware.elf').items():
        need(resources[name]==expected, 'Resource evidence differs from linked ELF: '+name)
    environment = receipt.get('build_environment',{})
    need(environment.get('environment')==args.environment, 'Expanded build flags missing')
    need(sha(json.dumps(environment,sort_keys=True).encode())==receipt['build_environment_sha256'], 'Build flags digest changed')
    definitions = {value.split('=')[0] for value in environment['expanded_definitions']}
    # Protocol documentation is pinned separately: A/B/C firmware trees retain
    # their own source identity while every package receives the stricter common gate.
    protocol=git(repo,'show',PROTOCOL_COMMIT+':'+PROTOCOL_PATH)
    if 'CAVERN_CRYSTAL_RUN' in definitions:
        scene = 'Crystal Run 023'
        pose_instructions = '''Start at Crystal Run spawn. Use `HJN6` for hard H,
hybrid geometry, native, range 64; use `HJN7` for range 128. Verify `geometry_presented: 3`,
the desired range and `lcd_hz: 40000000`. Use `A` to return to spawn.'''
    elif 'CAVERN_NIGHT_FOREST' in definitions:
        scene = 'ShapeLab Longwood' if 'CAVERN_SHAPE_LAB' in definitions else 'plain Longwood Nightwood'
        pose_instructions = '''Use `A` for spawn and `G` for the far moonpool.
Use `N6` for native range 64 and `N9` for range 96. Plain Longwood has no
range 128 or shaped-cell geometry mode; do not label its output as Crystal Run.'''
    else:
        scene = 'Roofed Atlas'
        pose_instructions = '''Record the starting save and pose before each arm.
The existing Atlas save-loading behavior is preserved. Use the unchanged
two-tap restart menu only when the owner intends that normal in-game restart;
do not erase NVS to manufacture a benchmark state. Use `N0` for native range 48
or `N1` for native range 32. Traverse the same lower room and upper walkway,
then compare steep pitch and turning near the roof using the existing touch controls.'''
    if 'CAVERN_SURFACE_MESH' in definitions:
        if 'CAVERN_MESH_SHADE_WORKER' in definitions:
            worker_instructions='''This image permits joined mesh shading. Confirm
`worker_ready: true`, `projection_parallel_requested: true` and the mesh record's
`mesh_projection_worker_count: 1` during completed active frames. Raster/depth
setup remains on the caller. Use `v` only when changing to an explicitly matched
serial comparison; confirm the requested flag and actual mesh worker count.'''
        else:
            worker_instructions='''This mesh image keeps shading serial, so its
mesh record must report `mesh_projection_worker_count: 0`. The common requested
projection flag is not proof of a mesh worker. RGB565 row conversion can still
use the existing joined row worker.'''
    else:
        worker_instructions='''Scalar projection is requested on the existing
joined worker at boot. Confirm `worker_ready: true` and
`projection_parallel_last_present: true` for that comparison. Use `v` only when
changing to a deliberately matched serial comparison.'''
    source = {'format':1,'repository':'https://github.com/techrote/CYD-WANDERER','commit':commit,'tree':tree,
              'source_prefix':PREFIX,'source_sha256':fingerprint(production),'inputs':production,
              'environment':args.environment,'classification':args.classification,'label':args.label,'scene':scene,
              'build_environment_sha256':receipt['build_environment_sha256'],
              'app_offset':0x10000,'app_partition_bytes':0x140000,'partition_table_sha256':receipt['outputs']['partitions.bin'],
              'partition_layout':partitions,'image_validation':image,'rollback_original_app_sha256':ROLLBACK,
              'physical_scalar_control_sha256':SCALAR,'physical_operations':[],'physical_acceptance':'NOT RUN',
              'image_status':'Compiled, linked and image-format validated. Physical boot/execution NOT RUN.',
              'host_delivery_tool_sha256':{name:sha((Path(__file__).resolve().parent/name).read_bytes()) for name in ('package_app.py','audit_elf.py','build_target.py')},
              'benchmark_contract':{'commit':PROTOCOL_COMMIT,'path':PROTOCOL_PATH,'sha256':sha(protocol)},
              'omitted_build_outputs':['bootloader.bin','partitions.bin'],
              'known_save_issue':'Inherited Crystal Run CRY1/CAV3 mismatch remains separate and unchanged; do not alter saves.'}
    text = f'''# {args.label}

**Draft/HOLD — compiled target app; physical boot and performance NOT RUN.**

Target: `{args.environment}`. Classification: **{args.classification}**.
Source commit `{commit}`, tree `{tree}`.
Source: https://github.com/techrote/CYD-WANDERER/commit/{commit}

`firmware.bin`: {len(firmware):,} bytes, SHA-256 `{sha(firmware)}`.
This archive contains one application binary and diagnostic evidence. It does
not contain replacement bootloader, partition table, OTA selector or NVS images.

## Intended later evaluation

Classic ESP32 CYD profile: ILI9341 on SPI2, independent XPT2046 touch on SPI3,
240 MHz CPU request, no PSRAM requirement, 4 MiB DIO flash at 40 MHz. The matching
partition layout has app0 at **0x10000**, size **0x140000**. A later authorized
operator must verify the actual board/partition/active application first and
preserve the exact installed application and affected sectors. This file is
not a factory image and this package grants no flash authorization.

Scene: **{scene}**. Boot comparison settings: fresh native **320×240 landscape**,
HUDless, 40 MHz, adaptive reuse off. {pose_instructions}
Verify serial `?` shows `samples: 76800`, `presented: native`, the desired
`draw_cells_presented`, `surface_last_present: 32`,
`vertex_light_last_present: true` and `lcd_hz: 40000000`. BOOT or `u` toggles HUD;
test both states. Keep the original touch controls for free yaw, pitch,
forward/reverse, braking and turning near walls.
Other optional raster modes retain separate labels and must not be combined
with fresh native frame counts.

Match `corner_cache: true`, `job_rows: 4`, the row-worker setting, banded
projection, HUD state and the completed-frame settings across A/B arms.
The Atlas lab target defines `CAVERN_STRATA_DEMO`, so it also requests projection
sharing at boot. Do not prescribe an unconditional `v` toggle. {worker_instructions}

Follow the lab BENCHMARK-CONTRACT.md for matched ABBA/BAAB poses and the manual
path. That protocol is separately pinned to `{PROTOCOL_COMMIT}`; firmware
source identity remains the commit named above. Log projection, conversion,
submit, wait, completed interval, input gaps
and dropped ticks separately; `spi_ownership_us` includes overlapped CPU time.
It is not wire timing or optical scanout. Keep serial polling cadence identical
and record every sample including misses. Start at 40 MHz. Only the existing `8`
qualification sequence can grant an 80 MHz lease; `4` returns to 40 MHz.
No board was used to produce this archive.

## Boundaries and rollback

Original 023 rollback app SHA-256: `{ROLLBACK}`.
Physical scalar comparator source: `{BASE}`; app SHA-256 `{SCALAR}`.
These are the retained binary identities, not claims that this new build
matches them. The inherited CRY1/CAV3 save issue is unchanged.

**Mandatory HOLD: foreground worker joins and internal LCD/touch driver waits
remain unbounded. The required bounded-hang recovery gate is NOT SATISFIED.**
Software ownership tests cover declared released failures, not peripheral
hangs. No timeout-return, reset or task-abort workaround was added. Runtime peak heap, largest
DMA block and stack margin remain unmeasured. Stop the experiment on corruption,
stale input, recurring hitches, missing roof geometry, unsafe ownership or
allocation failure, and retain or restore the known exact app using a separately
authorized physical procedure. No merge, promotion or flashing occurred.

`diagnostics/` contains ELF and linker map for inspection; `build-receipt.json`
records source hashes, compiler packages and flags. `resources.json` distinguishes
compiled storage sizes from unmeasured runtime heap.
'''
    files = {'firmware.bin':firmware, 'diagnostics/firmware.elf':elf,
             'diagnostics/firmware.map':(build/'firmware.map').read_bytes(),
             'resources.json':(build/'resources.json').read_bytes(),
             'build-receipt.json':(build/'build-receipt.json').read_bytes(),
             'SOURCE.json':(json.dumps(source,indent=2)+'\n').encode(), 'START-HERE.md':text.encode()}
    for path in (build/'audit').glob('*'):
        if path.is_file() and path.suffix in ('.json','.su','.asm','.log'):
            files['diagnostics/'+path.name]=path.read_bytes()
    if (build/'compile_commands.json').exists():
        files['diagnostics/compile_commands.json']=(build/'compile_commands.json').read_bytes()
    files['BENCHMARK-CONTRACT.md']=protocol
    for path in (repo/PREFIX/'vendor/notices').glob('*'):
        if path.is_file():
            files['licenses/'+path.name]=path.read_bytes()
    notice = repo/PREFIX/'aviator/NOTICE.md'
    files['licenses/ORIGINAL-CODE-PROVENANCE.md']=notice.read_bytes()
    manifest = {'format':1,'kind':'roofed-lab-app-only','commit':commit,'tree':tree,
                'files':{name:{'bytes':len(value),'sha256':sha(value)} for name,value in sorted(files.items())}}
    files['package-manifest.json']=(json.dumps(manifest,indent=2)+'\n').encode()
    args.out.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(args.out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name, data in sorted(files.items()):
            info=zipfile.ZipInfo(name,(2026,12,12,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
            z.writestr(info,data)
    return verify(args.out,repo)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--repo',type=Path,required=True)
    p.add_argument('--verify',type=Path)
    p.add_argument('--build',type=Path)
    p.add_argument('--environment')
    p.add_argument('--label',default='CYD Roofed Lab001')
    p.add_argument('--classification',default='Exact wire output; physical performance unmeasured')
    p.add_argument('--out',type=Path)
    args=p.parse_args()
    if args.verify:
        result=verify(args.verify,args.repo.resolve())
    else:
        need(args.build and args.environment and args.out,'--build, --environment and --out required')
        result=create(args)
    print(json.dumps(result,indent=2))
