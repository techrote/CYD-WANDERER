#!/usr/bin/env python3
"""Check the complete retained 002 inventory against its exact qualified parent."""
from pathlib import Path
import hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1];REPO=ROOT.parents[1]
PARENT='af09c3a8910d68a6d1b41f305efc4a26929e0617';TREE='d3ed14ff477f0be286843497f51d7cc2d2c1c797'
DELIVERED='3a8515308dca8377aa9d3e894c9e65fe1e55ff52';DELIVERED_TREE='adc38218988eaed51472ffba251e2d080874919b'
def git(*args):return subprocess.check_output(['git',*args],cwd=REPO)
def check(value,message):
 if not value:raise ValueError(message)
head=git('rev-parse','HEAD').decode().strip()
for commit,tree in ((PARENT,TREE),(DELIVERED,DELIVERED_TREE)):check(git('rev-parse',commit+'^{tree}').decode().strip()==tree,'Pinned tree changed: '+commit)
prefix='experiments/voxel-expeditions-002';old=git('ls-tree','-r','-z',PARENT,'--',prefix);current=git('ls-tree','-r','-z',head,'--',prefix);check(old==current,'Retained 002 Git inventory changed')
files={}
for entry in old.split(b'\0'):
 if not entry:continue
 meta,path=entry.split(b'\t',1);mode,kind,blob=meta.decode().split();name=path.decode();check(kind=='blob' and mode in ('100644','100755'),'Non-file retained source')
 raw=git('cat-file','blob',blob);actual=REPO/name;check(actual.is_file() and not actual.is_symlink() and actual.read_bytes()==raw,'Retained working source changed: '+name)
 files[name]={'blob':blob,'mode':mode,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()}
out=ROOT/'build/frontier-lineage';out.mkdir(parents=True,exist_ok=True)
(out/'retained-002-inventory.json').write_text(json.dumps(files,indent=2)+'\n')
report={'status':'PASS','candidate_commit':head,'candidate_tree':git('rev-parse','HEAD^{tree}').decode().strip(),'parent_commit':PARENT,'parent_tree':TREE,'preferred_delivery_commit':DELIVERED,'preferred_delivery_tree':DELIVERED_TREE,'retained_files':len(files),'retained_bytes':sum(v['bytes'] for v in files.values()),'inventory_sha256':hashlib.sha256((out/'retained-002-inventory.json').read_bytes()).hexdigest(),'physical_operations':[]}
(out/'receipt.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report))
