#!/usr/bin/env python3
"""Produce genuine final003 ordinary-route journals, then import them in004."""
from pathlib import Path
import hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
BASE='e4c1ebc0b7634cd96e2f226e806f2dc767860263'
PREFIX='experiments/voxel-frontiers-003/'
NAMES=('cavern/cavern.cpp','cavern/cavern.hpp','cavern/session.hpp','cavern/fixtures.hpp',
       'common/contracts.hpp','common/input.hpp','common/overlay.hpp','common/progress.hpp',
       'vendor/visions/include/visions/compute.h')
DRIVER=r'''#include "cavern/session.hpp"
#include "cavern/fixtures.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
using namespace tangents;
void keys(cavern::Session& s,const Input& i){s.key(Key::Left,i.x<0);s.key(Key::Right,i.x>0);s.key(Key::Up,i.y>0);s.key(Key::Down,i.y<0);s.key(Key::Action,(i.pressed&Action)!=0);}
int main(int argc,char**argv){
 if(argc!=3)return 2;unsigned records=0;
 if(std::strcmp(argv[1],"produce")==0){
  std::ofstream out(argv[2],std::ios::binary);
  for(unsigned route=0;route<2;++route){
   cavern::Session s;cavern::fixtures::Pilot pilot;pilot.reset(true,route!=0);
   const auto save=[&](){uint8_t b[64];if(!s.save(b,sizeof(b)))std::abort();out.write(reinterpret_cast<char*>(b),64);++records;};save();
   for(unsigned tick=0;tick<22000&&!s.game().status().complete;++tick){const auto before=pilot.current;auto i=pilot.next(s.game().status(),s.game().climbing());keys(s,i);s.advance(tick%3==2?16666:16667);if(before!=pilot.current)save();}
   if(!s.game().status().complete)return 3;save();
  }
  if(!out)return 4;
 }else{
  std::ifstream in(argv[2],std::ios::binary);uint8_t b[64],copy[64];
  while(in.read(reinterpret_cast<char*>(b),64)){
   cavern::Session s;if(!s.load(b,64)||!s.save(copy,64)||std::memcmp(b,copy,64))return 5;
   const auto& pose=s.game().pose();if(!s.game().traversable(pose.x,pose.feet,pose.z)||s.game().climbing()||s.game().suspendedClimbDirection())return 6;
   s.advance(16667);if(!s.save(copy,64)||std::memcmp(b,copy,64))return 7;++records;
  }
  if(in.gcount()!=0||!in.eof())return 8;
 }
 if(records<50)return 9;
 std::cout<<"{\"result\":\"PASS\",\"records\":"<<records<<",\"journal_bytes\":64,\"ordinary_routes\":2}\n";
}
'''
def digest(data):return hashlib.sha256(data).hexdigest()
def git(*args):return subprocess.check_output(['git',*args],cwd=ROOT)
def main():
 out=ROOT/'build/crown-compatibility';out.mkdir(parents=True,exist_ok=True)
 current={n:(ROOT/n).read_bytes() for n in NAMES}
 previous={n:git('show',BASE+':'+PREFIX+n) for n in NAMES}
 driver=out/'driver.cpp';driver.write_text(DRIVER)
 cxx=shlex.split(os.environ.get('CXX','g++'));commands=[];results={}
 for variant,values in (('reference',previous),('candidate',current)):
  folder=out/variant;folder.mkdir(exist_ok=True)
  for n,b in values.items():dest=folder/n;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(b)
  binary=out/variant/'witness'
  cmd=cxx+['-std=c++17','-O2','-fno-fast-math','-ffp-contract=off','-I'+str(folder),'-I'+str(folder/'vendor/visions/include'),str(driver),str(folder/'cavern/cavern.cpp'),'-o',str(binary)]
  commands.append(cmd);subprocess.run(cmd,cwd=ROOT,check=True)
  action='produce' if variant=='reference' else 'consume'
  cmd=[str(binary),action,str(out/'final003-journals.bin')];commands.append(cmd)
  run=subprocess.run(cmd,cwd=ROOT,check=True,capture_output=True,text=True)
  (out/(variant+'.log')).write_text(run.stdout+run.stderr);results[variant]=json.loads(run.stdout)
 if results['reference']!=results['candidate']:raise RuntimeError('Journal populations differ')
 if any((ROOT/n).read_bytes()!=b for n,b in current.items()):raise RuntimeError('Candidate inputs changed')
 receipt={'result':'PASS','target':'crown-journal-compatibility','reference_commit':BASE,
          'reference_tree':git('rev-parse',BASE+'^{tree}').decode().strip(),
          'candidate_commit':git('rev-parse','HEAD').decode().strip(),
          'candidate_tree':git('rev-parse','HEAD^{tree}').decode().strip(),
          'dirty':bool(git('status','--porcelain','--','.').strip()),
          'reference_inputs':{n:digest(b) for n,b in previous.items()},
          'candidate_inputs':{n:digest(b) for n,b in current.items()},
          'runner_sha256':digest(Path(__file__).read_bytes()),'driver_sha256':digest(driver.read_bytes()),
          'journals_sha256':digest((out/'final003-journals.bin').read_bytes()),
          'results':results,'commands':commands,'physical_operations':[],
          'scope':'Actual final003 Session keyboard routes produce64-byte records;004 imports exact records with supported collision-safe checkpoints.',
          'utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())}
 (out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt['results']))
if __name__=='__main__':main()
