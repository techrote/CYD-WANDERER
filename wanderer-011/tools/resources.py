#!/usr/bin/env python3
"""Read linked sections and target DWARF sizes without mistaking flash for RAM."""
import argparse, hashlib, json, pathlib, re, subprocess
p=argparse.ArgumentParser();p.add_argument('--build',type=pathlib.Path,required=True);p.add_argument('--toolchain',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args()
elf=a.build/'firmware.elf';prefix=a.toolchain/'bin/xtensa-esp32-elf-';sections={}
for line in subprocess.check_output([str(prefix)+'size','-A',str(elf)],text=True).splitlines():
 cols=line.split()
 if len(cols)==3 and cols[0].startswith('.') and cols[1].isdigit():sections[cols[0]]=int(cols[1])
names={'App','CanopyVoxel','CourseControl','TravelRouter','TravelConfig','StormglassV2b','Worlds','Touch'};sizes={};active=False;wanted=None
proc=subprocess.Popen([str(prefix)+'readelf','--debug-dump=info',str(elf)],stdout=subprocess.PIPE,text=True)
for line in proc.stdout:
 if re.match(r' <\d+><[0-9a-f]+>:',line):active='DW_TAG_class_type' in line or 'DW_TAG_structure_type' in line;wanted=None
 elif active and 'DW_AT_name ' in line:
  name=line.strip().split(':')[-1].strip();wanted=name if name in names else None
 elif active and wanted and 'DW_AT_byte_size' in line:sizes.setdefault(wanted,set()).add(int(line.strip().split(':')[-1].strip()));wanted=None
assert proc.wait()==0
files={x.name:{'bytes':x.stat().st_size,'sha256':hashlib.sha256(x.read_bytes()).hexdigest()} for x in [a.build/n for n in ['firmware.bin','bootloader.bin','partitions.bin','boot_app0.bin']]}
r={'scope':'actual linked classic ESP32 ELF and image; not physical runtime free heap','files':files,'sections':sections,'static_dram_bytes':sections.get('.dram0.data',0)+sections.get('.dram0.bss',0),'compiled_target_object_sizes':{k:sorted(v) for k,v in sizes.items()},'app_partition':{'offset':65536,'bytes':3145728},'explicit_heap':{'scene_arena_request':101376,'lcd_strip_requests':[10240,10240],'scene_object':'see compiled_target_object_sizes; exactly one scene at a time','app_object':'see App compiled_target_object_sizes','driver_rtos_and_allocator_overhead':'additional; runtime NOT-RUN'},'worker_stack_requested_bytes':4096,'cpu_hz':240000000,'lcd_spi_hz':40000000,'flash_bytes':4194304,'psram_required':False,'physical':'NOT-RUN'}
a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(r,indent=2)+'\n');print(json.dumps({'static_dram_bytes':r['static_dram_bytes'],'objects':r['compiled_target_object_sizes'],'firmware':files['firmware.bin']}))
