#!/usr/bin/env python3
"""Focused TSan review; frozen product source is never edited."""
import argparse,hashlib,json,os,pathlib,platform,subprocess,sys,time
SUBJECT='38d90e7ac1bfb149c77f94e0fc65c147fb64da58'
TREE='324b217bfb0af8ada7effcba2d9a454e6ddd99a0'
PATCH='932ac94d53aaaf6751560b16578cae469ba3e5e4d02adf9ddf893d8bc8531d1a'
SOURCE='3e1b432ebd6ec5496e93921274ad0ddf6a3c0b819183326947ccc06a30a5ed62'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--subject',type=pathlib.Path,required=True);p.add_argument('--engine',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();subject=a.subject.resolve();engine=a.engine.resolve();out=a.out.resolve();here=pathlib.Path(__file__).resolve().parent
 assert not out.exists();out.mkdir(parents=True)
 def git(*args):return subprocess.check_output(['git',*args],cwd=subject,text=True).strip()
 assert git('rev-parse','HEAD')==SUBJECT and git('rev-parse','HEAD^{tree}')==TREE
 assert sha(subject/'wanderer-012/native-exploration-012.patch')==PATCH
 source=json.loads((engine/'WANDERER-012-SOURCE.json').read_text());assert source['patch_sha256']==PATCH and source['firmware_source_tree_sha256']==SOURCE
 core=[p for folder in ('app','kernels','kernel_scenes','population','display') for p in sorted((engine/'src'/folder).rglob('*.cpp')) if 'esp32' not in str(p.relative_to(engine/'src'))]
 inputs={p.relative_to(engine).as_posix():sha(p) for folder in ('include','src') for p in sorted((engine/folder).rglob('*')) if p.is_file()}
 inputs['tests/display/test_pipeline.cpp']=sha(engine/'tests/display/test_pipeline.cpp')
 report={'result':'FAIL','subject_commit':SUBJECT,'subject_tree':TREE,'reconstruction':source,'inputs':inputs,'harness_sha256':sha(pathlib.Path(__file__)),'witness_sha256':sha(here/'thread_scenes.cpp'),'compiler':subprocess.check_output(['g++','--version'],text=True).splitlines()[0],'host':platform.platform(),'commands':[],'witnesses':{},'physical':'NOT-RUN','runtime_accommodations':[]}
 def execute(command,name,env=None):
  command=list(map(str,command));report['commands'].append(command)
  try:q=subprocess.run(command,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,env=env,timeout=240);data=q.stdout;rc=q.returncode;timed=False
  except subprocess.TimeoutExpired as e:data=e.stdout or b'';rc=None;timed=True
  (out/name).write_bytes(data);return {'returncode':rc,'timeout':timed,'log':name,'sha256':hashlib.sha256(data).hexdigest()},data.decode(errors='replace')
 code=1
 try:
  flags=['-std=c++17','-O1','-g','-pthread','-fsanitize=thread','-fno-omit-frame-pointer','-fno-fast-math','-ffp-contract=off','-DVISIONS_CANOPY_PHASES=1','-I'+str(engine/'include')]
  objects=[]
  for n,s in enumerate(core):
   obj=out/('core-'+str(n)+'.o');build,_=execute(['g++',*flags,'-c',s,'-o',obj],'compile-'+str(n)+'.log');assert build['returncode']==0,build;objects.append(obj)
  marker=out/'runtime_marker.cpp';marker.write_text('#include <cstdio>\nnamespace{struct Started{Started(){std::fputs("NATIVE012_THREAD_RUNTIME_BEGIN\\n",stderr);}} started;}\n')
  env=os.environ.copy();env['TSAN_OPTIONS']='halt_on_error=1:exitcode=66';failed=False;unsupported=False
  tests=[('moving-scenes',here/'thread_scenes.cpp','PASS native012 threaded', [out/'moving-scenes.json']),('display-worker',engine/'tests/display/test_pipeline.cpp','display pipeline: PASS',[])]
  for name,witness,expected,args in tests:
   exe=out/name;build,detail=execute(['g++',*flags,witness,marker,*objects,'-o',exe],name+'-build.log');item={'build':build};report['witnesses'][name]=item
   if build['returncode']!=0:item['result']='BUILD_FAIL';failed=True;continue
   run,detail=execute([exe,*args],name+'.log',env);started='NATIVE012_THREAD_RUNTIME_BEGIN' in detail;warning='WARNING: ThreadSanitizer:' in detail or 'ThreadSanitizer: data race' in detail
   unavailable=not started and any(x in detail for x in ('FATAL: ThreadSanitizer: unexpected memory mapping','FATAL: ThreadSanitizer can not mmap the shadow memory','FATAL: ThreadSanitizer: unsupported'))
   passed=run['returncode']==0 and started and expected in detail and not warning
   item.update(run=run,executable_sha256=sha(exe),runtime_started=started,result='PASS' if passed else 'UNSUPPORTED_RUNTIME' if unavailable else 'FAIL')
   if not passed:item['diagnostic_excerpt']=detail[-2500:]
   failed|=not passed and not unavailable;unsupported|=unavailable
  assert all(sha(engine/n)==h for n,h in inputs.items()),'Source changed during execution'
  report['result']='FAIL' if failed else 'INCONCLUSIVE' if unsupported else 'PASS';code=1 if failed else 2 if unsupported else 0
 except Exception as e:report['error']=str(e)
 finally:
  report['utc']=time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime());report['outputs']={p.name:{'bytes':p.stat().st_size,'sha256':sha(p)} for p in out.glob('*.log')};(out/'receipt.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'result':report['result'],'source':SUBJECT,'witnesses':report['witnesses'],'error':report.get('error')}))
 return code
if __name__=='__main__':sys.exit(main())
