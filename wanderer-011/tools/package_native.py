#!/usr/bin/env python3
"""Package only the native executable that passed actual Windows travel events."""
import argparse,hashlib,json,pathlib,shutil,subprocess,tempfile,zipfile
p=argparse.ArgumentParser();p.add_argument('--exe',type=pathlib.Path,required=True);p.add_argument('--proof',type=pathlib.Path,required=True);p.add_argument('--source-receipt',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();here=pathlib.Path(__file__).resolve().parent.parent
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest();proof=json.loads(a.proof.read_text());assert proof['status']=='PASS' and proof['executable_sha256']==sha(a.exe)
with tempfile.TemporaryDirectory(prefix='native011-windows-') as temporary:
 root=pathlib.Path(temporary)/'WANDERER-011-Windows';root.mkdir();shutil.copy2(a.exe,root/'visions.exe')
 (root/'000PLAY.bat').write_text('@echo off\ncd /d "%~dp0"\nstart "" "%~dp0visions.exe" window --travel 1\n')
 for f in ['README.md','BUILD-AND-FLASH.md','PHYSICAL-EVALUATION.md','CAUSAL-ANALYSIS.md','FOREST-VISIBILITY.md']:shutil.copy2(here/f,root/('ENGINE-GUIDE.md' if f=='README.md' else f))
 (root/'README-START-HERE.md').write_text('# WANDERER 011 native Windows explorer\n\nDouble-click 000PLAY.bat to enter Amberbreak Forest. The executable is self-contained and requires no browser or network. This is the actual C++ engine.\n\nHold Left/Right to steer, Up for forward cruise, Down for reverse, Space to stop. Keys 1/2/3 choose Amber Rift, Forest or Low Squall. H opens the controls menu. F1 shows the complete native help.\n\nWith the pointer, hold the main landscape to turn; use the bottom strip to choose signed speed, the right VIEW strip for pitch/framing, and top STOP/MENU controls. Lift before choosing another control. Heading and throttle persist on deliberate release; focus loss and scene/menu transitions stop movement.\n\nThe included evidence binds actual Win32 keyboard, pointer, capture, focus and HUD events plus a GDI pixel capture to this exact executable. These host results do not establish physical CYD touchscreen usability or ESP32 frame rate. Experimental / Draft / HOLD; physical acceptance NOT-RUN.\n')
 if (here/'evidence').exists():shutil.copytree(here/'evidence',root/'evidence')
 shutil.copytree(a.proof.parent,root/'evidence/windows-travel');shutil.copy2(a.source_receipt,root/'WANDERER-011-SOURCE.json')
 (root/'source').mkdir();shutil.copy2(here/'native-exploration-011.patch',root/'source/native-exploration-011.patch');shutil.copy2(here/'reconstruct.py',root/'source/reconstruct.py')
 receipt={'repository':'techrote/CYD-WANDERER','archive_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=here,text=True).strip(),'executable_sha256':sha(a.exe),'qualification':proof['status'],'physical':'NOT-RUN','disposition':'Experimental / Draft / HOLD'}
 (root/'NATIVE-RECEIPT.json').write_text(json.dumps(receipt,indent=2)+'\n')
 inventory=[{'path':f.relative_to(root).as_posix(),'bytes':f.stat().st_size,'sha256':sha(f)} for f in sorted(root.rglob('*')) if f.is_file()]
 (root/'INVENTORY.json').write_text(json.dumps({'files':inventory},indent=2)+'\n');files=sorted(f for f in root.rglob('*') if f.is_file());(root/'SHA256SUMS.txt').write_text(''.join(sha(f)+'  '+f.relative_to(root).as_posix()+'\n' for f in files))
 a.out.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.out,'w',zipfile.ZIP_DEFLATED,9) as z:
  for f in sorted(root.rglob('*')):
   if f.is_file():z.write(f,root.name+'/'+f.relative_to(root).as_posix())
 print(json.dumps({'file':str(a.out),'bytes':a.out.stat().st_size,'sha256':sha(a.out),'physical':'NOT-RUN'}))
