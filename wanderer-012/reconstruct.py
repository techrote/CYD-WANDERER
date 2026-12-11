#!/usr/bin/env python3
"""Authenticate and reconstruct donor+012 without altering a historical branch."""
import argparse, hashlib, importlib.util, json, pathlib, subprocess
DONOR='8a5cab55e814993361ba0aa3724746eacaa110a4'
EXTRA=['experiments/voxel-worlds-003/serial-ota-prototype/README.md','experiments/voxel-worlds-003/serial-ota-prototype/partitions-dual-ota.csv','experiments/voxel-worlds-003/serial-ota-prototype/protocol.py','experiments/voxel-worlds-003/serial-ota-prototype/uploader.py','experiments/voxel-worlds-003/serial-ota-prototype/test_protocol.py','experiments/voxel-worlds-003/serial-ota-prototype/test_uploader.py','experiments/voxel-worlds-003/serial-ota-prototype/test_partition_layout.py','experiments/voxel-worlds-003/serial-ota-prototype/package_candidate.py','experiments/voxel-worlds-003/research/serial-ota-loader.md']
def run(args,cwd=None,**kw):return subprocess.run(args,cwd=cwd,check=True,**kw)
def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--donor-repo',type=pathlib.Path);a=p.parse_args();out=a.output.resolve();here=pathlib.Path(__file__).resolve().parent
 if out.exists():raise SystemExit('Output must be a new directory; no existing checkout is overwritten.')
 if a.donor_repo:run(['git','clone','--shared','--no-checkout',str(a.donor_repo.resolve()),str(out)])
 else:
  out.mkdir(parents=True);run(['git','init',str(out)]);run(['git','remote','add','origin','https://github.com/techrote/CYD-VISI0NS.git'],out);run(['git','fetch','--filter=blob:none','--depth','1','origin',DONOR],out)
 # The donor patch and source fingerprints describe committed LF bytes. Set
 # this only in the newly created reconstruction repository; leave the owner's
 # global Git configuration and existing checkouts untouched.
 run(['git','config','--local','core.autocrlf','false'],out)
 patterns=['/*','!/*/','/src/','/include/','/tests/','/tools/','/cmake/']+['/'+x for x in EXTRA]
 run(['git','sparse-checkout','set','--no-cone','--stdin'],out,input='\n'.join(patterns)+'\n',text=True)
 run(['git','checkout','--detach',DONOR],out)
 actual=subprocess.check_output(['git','rev-parse','HEAD'],cwd=out,text=True).strip();assert actual==DONOR
 patch=here/'native-exploration-012.patch';run(['git','apply','--check',str(patch)],out);run(['git','apply',str(patch)],out)
 spec=importlib.util.spec_from_file_location('fingerprint',out/'tools/source_tree_fingerprint.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
 receipt={'donor_repository':'techrote/CYD-VISI0NS','donor_commit':DONOR,'patch_sha256':hashlib.sha256(patch.read_bytes()).hexdigest(),'firmware_source_tree_sha256':m.source_tree_sha256(out),'source_form':'pinned donor with complete012 patch; intentionally dirty donor worktree','physical':'NOT-RUN'}
 (out/'WANDERER-012-SOURCE.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt))
if __name__=='__main__':main()
