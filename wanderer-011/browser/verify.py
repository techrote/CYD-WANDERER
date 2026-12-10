#!/usr/bin/env python3
import argparse,hashlib,json,pathlib
from build import HERE,inputs
p=argparse.ArgumentParser();p.add_argument('--source',type=pathlib.Path,required=True);a=p.parse_args();r=json.loads((HERE/'build-receipt.json').read_text());assert r['source_inputs_sha256']==inputs(a.source),'WASM source inputs differ; rebuild required';assert r['javascript_sha256']==hashlib.sha256((HERE/'wanderer.js').read_bytes()).hexdigest(),'WASM bundle digest differs';print('PASS compiled WASM receipt matches actual source inputs and bundle')
