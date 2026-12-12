"""Offline admission guard for linked build receipts, not an ESP image verifier."""
import copy
import hashlib
import json
import re
import sys
from pathlib import Path

DELTA = 'cavern/cavern.cpp'
REQUIRED_TOOLS = {'espressif32', 'framework-arduinoespressif32', 'toolchain-xtensa-esp32', 'tool-esptoolpy', 'tool-scons'}
REQUIRED_OUTPUTS = {'firmware.bin', 'bootloader.bin', 'partitions.bin', 'firmware.elf', 'firmware.map', 'resources.json'}

def require(test, reason):
    if not test:
        raise ValueError(reason)

def sha(b):
    return hashlib.sha256(b).hexdigest()

def check_one(r, app):
    require(r['format'] == 1 and r['environment'] == 'cyd-cavern-crystal-run-scalar', 'environment')
    require(r['dirty'] is False, 'dirty tree')
    require(all(re.fullmatch('[0-9a-f]{40}', r[k]) for k in ['commit', 'tree']), 'git identity syntax')
    require(REQUIRED_TOOLS <= r['resolved_packages'].keys(), 'package set')
    require(r['resolved_packages']['espressif32']['version'] == '7.1.3' and
            r['resolved_packages']['toolchain-xtensa-esp32']['version'] == '8.4.0+2021r2-patch5', 'package version')
    require(REQUIRED_OUTPUTS <= r['outputs'].keys(), 'output set')
    require(sha(app) == r['outputs']['firmware.bin'], 'app digest')
    require(re.fullmatch('[0-9a-f]{64}', r['source_sha256']) and
            r['source_sha256'].encode() in app, 'embedded source digest')

def check_pair(a, aa, b, ba):
    check_one(a, aa)
    check_one(b, ba)
    require(all(a[k] != b[k] for k in ('commit', 'tree', 'source_sha256')) and aa != ba, 'same image or git identity')
    require(all(a[k] == b[k] for k in ('compiler', 'resolved_packages', 'qualification')), 'compiler, package or qualification drift')
    require(a['inputs'].keys() == b['inputs'].keys() and
            {k for k in a['inputs'] if a['inputs'][k] != b['inputs'][k]} == {DELTA}, 'source delta')
    require(all(a['outputs'][k] == b['outputs'][k] for k in ('bootloader.bin','partitions.bin')), 'layout or bootloader drift')

def selftest(receipt, app):
    check_one(receipt, app)
    a = copy.deepcopy(receipt)
    b = copy.deepcopy(receipt)
    for k,n in [('commit',40),('tree',40),('source_sha256',64)]:
        b[k] = 'a'*n
    b['inputs'][DELTA] = 'b'*64
    ba = b'synthetic_elf_application_witness_' + b['source_sha256'].encode()
    b['outputs']['firmware.bin'] = sha(ba)
    check_pair(a, app, b, ba)
    controls = [
        ('same pair', a, app, a, app, 'same image or git identity'),
        ('tampered bytes', a, app, b, ba+b'!', 'app digest'),
    ]
    for group, key, value, reason in [
        ('inputs','cavern/session.hpp','c'*64,'source delta'),
        ('outputs','partitions.bin','c'*64,'layout or bootloader drift'),
        ('outputs','bootloader.bin','c'*64,'layout or bootloader drift'),
        ('resolved_packages','tool-scons',None,'package set'),
        ('resolved_packages','tool-esptoolpy',{'version':'fake'},'compiler, package or qualification drift'),
    ]:
        x=copy.deepcopy(b)
        if value is None:
            del x[group][key]
        else:
            x[group][key]=value
        controls.append((key,a,app,x,ba,reason))
    for name,ar,ab,br,bb,expected in controls:
        try:
            check_pair(ar,ab,br,bb)
        except ValueError as e:
            require(str(e)==expected, 'wrong rejection: '+name)
            print('REJECT',name,'->',e)
        else:
            raise RuntimeError('accepted negative '+name)
    print('PASS authentic single DDA receipt/app; synthetic pair (not a linked candidate);',len(controls),'negative controls')

if __name__ == '__main__':
    args=sys.argv[1:]
    if args[0]=='--self-test':
        selftest(json.loads(Path(args[1]).read_text()),Path(args[2]).read_bytes())
    else:
        dirs=[Path(x) for x in args]
        require(len(dirs)==2,'supply control and lookup folders')
        items=[]
        for d in dirs:
            r=json.loads((d/'build-receipt.json').read_text())
            for name in ('firmware.elf','firmware.map','resources.json'):
                require(sha((d/name).read_bytes()) == r['outputs'][name],name+' digest')
            items.extend((r,(d/'firmware.bin').read_bytes()))
        check_pair(*items)
        print('PASS paired manifest and archived output checks; no hardware qualification')
