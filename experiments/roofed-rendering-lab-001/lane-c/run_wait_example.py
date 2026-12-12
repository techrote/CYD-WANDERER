#!/usr/bin/env python3
"""Run the retained-storage design example and reject an outer-only deadline."""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess
import time

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--out',type=Path,required=True)
a=p.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
source=Path(__file__).with_name('wait_contract_example.cpp')
binary=out/'wait-contract-example'
command=['g++','-std=c++17','-O2','-fno-fast-math',str(source),'-o',str(binary)]
subprocess.run(command,check=True)
result=json.loads(subprocess.check_output([str(binary)],text=True))
started=time.monotonic()
try:
    subprocess.run([str(binary),'--inner-wait-counterexample'],timeout=.25,check=True,capture_output=True)
    raise RuntimeError('Unbounded-callee negative control unexpectedly returned')
except subprocess.TimeoutExpired:
    result['unbounded_callee_detected_by_host_supervisor']=True
    result['host_supervisor_seconds']=time.monotonic()-started
    result['timeout_interpretation']='Expected test-process termination only; no firmware timeout/abort or device timing claim'
result['compile_command']=command
result['inputs']={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (source,Path(__file__))}
result['physical_operations']=[]
(out/'wait-contract-example.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
