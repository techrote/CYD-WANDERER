"""PlatformIO post-build receipt; never performs hardware operations."""
Import('env')
import sys,json,subprocess
from pathlib import Path
root=Path(env.subst('$PROJECT_DIR'));sys.path.insert(0,str(root/'tools'))
from build import source_inputs,receipt
initial=source_inputs('firmware')
def completed(source,target,env):
    out=Path(env.subst('$BUILD_DIR'))
    compiler=env.WhereIs(env.subst('$CXX')) or env.subst('$CXX')
    version=subprocess.check_output([compiler,'--version'],text=True).splitlines()[0]
    outputs=[p for p in out.iterdir() if p.is_file() and p.suffix in ('.bin','.elf','.map')]
    receipt('firmware',out,initial,outputs,version)
    print('Exact-source firmware receipt: '+str(out/'build-receipt.json'))
env.AddPostAction('$BUILD_DIR/${PROGNAME}.bin',completed)
