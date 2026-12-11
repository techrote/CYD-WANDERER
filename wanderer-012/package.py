#!/usr/bin/env python3
"""Create a source-bound experimental evaluator, with no physical operations."""
import argparse,hashlib,importlib.util,json,pathlib,shutil,subprocess,sys,tempfile,zipfile
p=argparse.ArgumentParser();p.add_argument('--engine',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--evidence',type=pathlib.Path);a=p.parse_args();here=pathlib.Path(__file__).resolve().parent;repo=here.parent;engine=a.engine.resolve()
archive_dirty=subprocess.check_output(['git','status','--porcelain','--untracked-files=normal','--','wanderer-012','.github/workflows/native-exploration-012.yml'],cwd=repo,text=True).strip()
assert not archive_dirty,'Commit the complete candidate before making an exact-source package: '+archive_dirty
subprocess.run([sys.executable,str(here/'browser/verify.py'),'--source',str(engine)],check=True)
source_receipt=json.loads((engine/'WANDERER-012-SOURCE.json').read_text())
assert source_receipt['patch_sha256']==hashlib.sha256((here/'native-exploration-012.patch').read_bytes()).hexdigest(),'Engine was reconstructed from a different patch; rebuild required'
spec=importlib.util.spec_from_file_location('fingerprint',engine/'tools/source_tree_fingerprint.py');fingerprint=importlib.util.module_from_spec(spec);spec.loader.exec_module(fingerprint)
assert source_receipt['firmware_source_tree_sha256']==fingerprint.source_tree_sha256(engine),'Reconstructed firmware sources changed after receipt'
firmware=(engine/'.pio/build/cyd-wanderer/firmware.bin').read_bytes()
assert source_receipt['firmware_source_tree_sha256'].encode() in firmware,'Firmware does not embed the qualified source fingerprint; rebuild required'
assert source_receipt['donor_commit'].encode() in firmware,'Firmware donor identity differs'
elf=(engine/'.pio/build/cyd-wanderer/firmware.elf').read_bytes()
assert len(firmware)>=208 and firmware[32:36]==bytes.fromhex('3254cdab'),'ESP32 app description magic differs'
assert firmware[0xb0:0xd0]==hashlib.sha256(elf).digest(),'Application does not embed packaged ELF SHA-256'
assert len(firmware)<=3145728,'Application exceeds preserved partition capacity'
for name,digest in {'bootloader.bin':'3d234a7471f67b013686dabd4dee7c1fa915c9928463616a94bc9297acf1abf8','partitions.bin':'d90b0f480968f1cde746d7d8746261b38ec098b63c7f45b1aa23698cca4a2236','boot_app0.bin':'f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0'}.items():
 assert hashlib.sha256((engine/'.pio/build/cyd-wanderer'/name).read_bytes()).hexdigest()==digest,'Compatible historical component changed: '+name
with tempfile.TemporaryDirectory(prefix='wanderer012-package-') as tmp:
 root=pathlib.Path(tmp)/'WANDERER-012';root.mkdir()
 for n in ['README.md','BUILD-AND-FLASH.md','PHYSICAL-EVALUATION.md','CAUSAL-ANALYSIS.md','FOREST-VISIBILITY.md','CONTROLS-COMPARISON.md','CONTROL-REFINEMENT.md','LUMENOPOLIS.md','RECOVERY.md']:shutil.copy2(here/n,root/('README-START-HERE.md' if n=='README.md' else n))
 shutil.copytree(here/'browser',root/'browser',ignore=shutil.ignore_patterns('__pycache__','*.py','core.cpp'))
 (root/'000PLAY.bat').write_text('@echo off\ncd /d "%~dp0"\nstart "" "%~dp0browser\\index.html"\n')
 (root/'firmware').mkdir()
 for n in ['firmware.bin','firmware.elf','bootloader.bin','partitions.bin','boot_app0.bin']:shutil.copy2(engine/'.pio/build/cyd-wanderer'/n,root/'firmware'/n)
 components=[('firmware.bin','0x10000','EXPERIMENTAL 012 application; compatible app-only update'),('bootloader.bin','0x1000','matching historical bootloader'),('partitions.bin','0x8000','matching 4 MB partition layout'),('boot_app0.bin','0xe000','matching boot-selection seed')]
 component_rows=['| File | Offset | Bytes | SHA-256 | Purpose |','|---|---|---:|---|---|']
 for name,offset,purpose in components:
  payload=(root/'firmware'/name).read_bytes();component_rows.append('| '+name+' | '+offset+' | '+str(len(payload))+' | '+hashlib.sha256(payload).hexdigest()+' | '+purpose+' |')
 (root/'firmware/README-EXPERIMENTAL-012.md').write_text('# Experimental WANDERER 012 firmware components\n\nfirmware.bin is the NEW 012 successor application. It is not the physically accepted 008 reference. The immutable 008 rollback archive is separately labelled in ../references.\n\n'+ '\n'.join(component_rows)+'\n\nA compatible app-only update writes only the application after separate owner authorization and board/partition identification. Do not erase NVS or replace boot components for that update. Full-component installation is a separate physical gate. See ../BUILD-AND-FLASH.md. No script opens, resets or flashes a board.\n')
 (root/'source').mkdir();shutil.copy2(here/'native-exploration-012.patch',root/'source/native-exploration-012.patch');shutil.copy2(here/'reconstruct.py',root/'source/reconstruct.py');shutil.copytree(here/'browser',root/'source/browser',ignore=shutil.ignore_patterns('__pycache__','wanderer.js'));shutil.copytree(here/'tools',root/'source/tools',ignore=shutil.ignore_patterns('__pycache__','*.pyc'))
 (root/'references').mkdir();shutil.copy2(repo/'wanderer-008/com13-preserved/COM13-WANDERER-008-preservation.zip',root/'references/008-known-good-preservation.zip');shutil.copy2(repo/'wanderer-010/firmware.bin',root/'references/010-camera-reference.bin');shutil.copy2(repo/'wanderer-010/forest-010.patch',root/'references/010-complete-source.patch')
 if (here/'evidence').exists():shutil.copytree(here/'evidence',root/'evidence')
 if a.evidence:shutil.copytree(a.evidence,root/'evidence/target-build',ignore=shutil.ignore_patterns('*.ppm','*.rgb565'))
 receipt={'repository':'techrote/CYD-WANDERER','repository_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=repo,text=True).strip(),'repository_tree':subprocess.check_output(['git','rev-parse','HEAD^{tree}'],cwd=repo,text=True).strip(),'archive_candidate_dirty':False,'donor_commit':'8a5cab55e814993361ba0aa3724746eacaa110a4','patch_sha256':hashlib.sha256((here/'native-exploration-012.patch').read_bytes()).hexdigest(),'wasm':json.loads((here/'browser/build-receipt.json').read_text()),'physical':'NOT-RUN','disposition':'Experimental / Draft / HOLD'}
 if (engine/'WANDERER-012-SOURCE.json').exists():receipt['reconstruction']=json.loads((engine/'WANDERER-012-SOURCE.json').read_text())
 (root/'SOURCE-RECEIPT.json').write_text(json.dumps(receipt,indent=2)+'\n')
 inventory=[{'path':f.relative_to(root).as_posix(),'bytes':f.stat().st_size,'sha256':hashlib.sha256(f.read_bytes()).hexdigest()} for f in sorted(root.rglob('*')) if f.is_file()]
 (root/'INVENTORY.json').write_text(json.dumps({'files':inventory,'physical':'NOT-RUN'},indent=2)+'\n')
 files=sorted(f for f in root.rglob('*') if f.is_file());(root/'SHA256SUMS.txt').write_text(''.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+f.relative_to(root).as_posix()+'\n' for f in files))
 a.out.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.out,'w',zipfile.ZIP_DEFLATED,9) as z:
  for f in sorted(root.rglob('*')):
   if f.is_file():z.write(f,root.name+'/'+f.relative_to(root).as_posix())
 print(json.dumps({'file':str(a.out),'bytes':a.out.stat().st_size,'sha256':hashlib.sha256(a.out.read_bytes()).hexdigest(),'files':len(inventory)+2}))
