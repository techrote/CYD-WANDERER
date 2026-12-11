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
files={x.name:{'bytes':x.stat().st_size,'sha256':hashlib.sha256(x.read_bytes()).hexdigest()} for x in [a.build/n for n in ['firmware.bin','firmware.elf','bootloader.bin','partitions.bin','boot_app0.bin']]}
r={'scope':'actual linked classic ESP32 ELF and image; not physical runtime free heap','files':files,'sections':sections,'static_dram_bytes':sections.get('.dram0.data',0)+sections.get('.dram0.bss',0),'compiled_target_object_sizes':{k:sorted(v) for k,v in sizes.items()},'app_partition':{'offset':65536,'bytes':3145728},'explicit_heap':{'scene_arena_request':101376,'lcd_strip_requests':[10240,10240],'scene_object':'see compiled_target_object_sizes; one scene after transition; admission temporarily holds old and new objects while sharing one arena','app_object':'see App compiled_target_object_sizes','driver_rtos_and_allocator_overhead':'additional; runtime NOT-RUN'},'worker_stack_requested_bytes':4096,'cpu_hz':240000000,'lcd_spi_hz':40000000,'flash_bytes':4194304,'psram_required':False,'physical':'NOT-RUN'}
r['runtime_sections']={k:v for k,v in sections.items() if k.startswith(('.dram0.','.iram0.','.flash.','.rtc'))}
r['linked_code_and_initialized_data_bytes']=sum(sections.get(k,0) for k in ['.dram0.data','.iram0.vectors','.iram0.text','.flash.rodata','.flash.text'])
travel_sizes=[n for k in ['CanopyVoxel','StormglassV2b','Worlds'] for n in sizes.get(k,[])]
r['explicit_heap']['maximum_travel_scene_admission_objects_bytes']=2*max(travel_sizes) if travel_sizes else None
sdk=a.toolchain.parent/'framework-arduinoespressif32/tools/sdk/esp32/dio_qspi/include/sdkconfig.h'
config=sdk.read_text();keys={'arduino_loop':'CONFIG_ARDUINO_LOOP_STACK_SIZE','framework_startup_main':'CONFIG_ESP_MAIN_TASK_STACK_SIZE','esp_timer_task':'CONFIG_ESP_TIMER_TASK_STACK_SIZE','each_idle_task':'CONFIG_FREERTOS_IDLE_TASK_STACKSIZE','freertos_timer_task':'CONFIG_FREERTOS_TIMER_TASK_STACK_DEPTH'}
r['configured_framework_stack_bytes']={label:int(re.search(r'^#define '+key+r' (\d+)$',config,re.M).group(1)) for label,key in keys.items()}
r['framework_stack_scope']='Pinned SDK configuration; framework startup main is transient; other driver/RTOS allocations remain additional. Physical stack high-water marks NOT-RUN.'
r['sdkconfig_sha256']=hashlib.sha256(sdk.read_bytes()).hexdigest()
r['cpu_sampler_extra_tasks']=0
r['cpu_sampler_implementation']='Two FreeRTOS tick hooks; no added task stacks'
app=(a.build/'firmware.bin').read_bytes();elf_bytes=elf.read_bytes()
assert len(app)>=208 and app[32:36]==bytes.fromhex('3254cdab')
assert app[0xb0:0xd0]==hashlib.sha256(elf_bytes).digest(),'linked ELF digest differs from application'
r['elf_application_relationship']={'status':'PASS','app_description_magic':'3254cdab','elf_sha256_offset':'0xb0','elf_sha256':hashlib.sha256(elf_bytes).hexdigest(),'application_sha256':files['firmware.bin']['sha256']}
symbols=subprocess.check_output([str(prefix)+'objdump','-t',str(elf)],text=True)
r['projection_table_symbols']=[line.strip() for line in symbols.splitlines() if 'kTerrainProjectionTable' in line]
assert len(r['projection_table_symbols'])==1 and '.flash.rodata' in r['projection_table_symbols'][0] and '00001080' in r['projection_table_symbols'][0],'projection table must remain 4224 bytes in flash'
r['projection_table_bytes']=4224
r['projection_table_storage']='.flash.rodata; not additional runtime arena/image storage'
a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_text(json.dumps(r,indent=2)+'\n');print(json.dumps({'static_dram_bytes':r['static_dram_bytes'],'objects':r['compiled_target_object_sizes'],'firmware':files['firmware.bin']}))
