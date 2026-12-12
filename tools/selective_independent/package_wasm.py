#!/usr/bin/env python3
"""Package rebuilt, byte-identical browser-tested modules without changing firmware."""
from pathlib import Path
import argparse, base64, hashlib, json, os, re, shutil, subprocess, time, zipfile

COMMIT = 'bf9dc27dabb87164baa7c28006404723b76c4449'
TREE = '8f29920fbc9df726d10d6794a6a316bd57060fbb'
PRIOR_ARTIFACT = 16584132861
PRIOR_SHA = '8ffbcb1773374df18420497d92d1fc0c2f4e7bc0b6598b293765f66d282e914f'
PREFIX = Path('experiments/voxel-frontiers-003')

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--candidate', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    candidate = args.candidate.resolve(); root = candidate/PREFIX
    out = args.output.resolve(); out.mkdir(parents=True, exist_ok=False)
    def git(*argv): return subprocess.check_output(['git', *argv], cwd=candidate).decode().strip()
    assert git('rev-parse', 'HEAD') == COMMIT
    assert git('rev-parse', 'HEAD^{tree}') == TREE
    prior_zip = out/'prior-browser-evidence.zip'
    with prior_zip.open('wb') as f:
        subprocess.run(['gh', 'api', f'repos/techrote/CYD-WANDERER/actions/artifacts/{PRIOR_ARTIFACT}/zip'], stdout=f, check=True)
    assert sha(prior_zip) == PRIOR_SHA
    prior = out/'browser-evidence'; prior.mkdir()
    with zipfile.ZipFile(prior_zip) as archive:
        assert archive.testzip() is None
        for member in archive.infolist():
            assert (prior/member.filename).resolve().is_relative_to(prior.resolve())
        archive.extractall(prior)
    prior_zip.unlink()
    previous = json.loads((prior/'web/build-receipt.json').read_text())
    web = root/'build/web'
    current = json.loads((web/'build-receipt.json').read_text())
    for key in ('target', 'commit', 'tree', 'dirty', 'source_sha256', 'inputs', 'outputs', 'compiler'):
        assert current[key] == previous[key], f'Rebuilt receipt differs: {key}'
    assert current['commit'] == COMMIT and current['tree'] == TREE and not current['dirty']
    assert current['target'] == 'web'
    source = out/'source-inputs'; source.mkdir()
    for name, expected in current['inputs'].items():
        path = root/name
        assert sha(path) == expected
        frozen = subprocess.check_output(['git', 'show', f'{COMMIT}:{PREFIX/name}'], cwd=candidate)
        assert hashlib.sha256(frozen).hexdigest() == expected
        target = source/name; target.parent.mkdir(parents=True, exist_ok=True); target.write_bytes(frozen)
    for name, expected in current['outputs'].items(): assert sha(web/name) == expected
    assert {p.name for p in web.iterdir() if p.is_file()} == set(current['outputs']) | {'build-receipt.json'}
    shutil.copytree(web, out/'web')
    browser_counts = {}
    for browser in ('firefox', 'chromium'):
        p = json.loads((prior/f'browser-{browser}/browser-qualification.json').read_text())
        q = json.loads((prior/f'frontier-browser-{browser}/report.json').read_text())
        assert p['all_passed'] and all(x['passed'] for x in p['checks'])
        assert q['status'] == 'PASS'
        assert not p['http_requests'] and not p['page_errors'] and not p['console_errors']
        assert not q['http_requests'] and not q['page_errors']
        assert p['build_receipt'] == previous and q['build_receipt'] == previous
        assert not p['source_mismatches'] and not p['source_mismatches_at_end']
        browser_counts[browser] = {'original_and_expeditions_checks': len(p['checks']), 'frontiers_checks': len(q['checks']), 'new_routes': len(p['new_routes']), 'frontiers_routes': len(q['routes'])}
    modules = {}
    inspection = out/'embedded-wasm'; inspection.mkdir()
    for stem in ('tangents', 'cavern'):
        text = (web/(stem+'.js')).read_text()
        encoded = re.findall(r'data:application/octet-stream;base64,([A-Za-z0-9+/=]+)', text)
        decoded = [base64.b64decode(value) for value in encoded]
        wasm = [value for value in decoded if value.startswith(b'\0asm\x01\0\0\0')]
        assert len(wasm) == 1, f'{stem} has no unique embedded Wasm module'
        (inspection/(stem+'.wasm')).write_bytes(wasm[0])
        modules[stem] = {'javascript_sha256': sha(web/(stem+'.js')), 'wasm_bytes': len(wasm[0]), 'wasm_sha256': hashlib.sha256(wasm[0]).hexdigest()}
    manifest = {
        'result': 'PASS', 'candidate_commit': COMMIT, 'candidate_tree': TREE,
        'packaging_commit': os.environ.get('GITHUB_SHA'), 'packaging_script_sha256': sha(Path(__file__)),
        'prior_browser_run': 48902117444, 'prior_browser_artifact': PRIOR_ARTIFACT, 'prior_outer_sha256': PRIOR_SHA,
        'rebuilt_outputs_equal_browser_tested_outputs': True, 'git_joined_source_files': len(current['inputs']),
        'browser_observations': browser_counts, 'modules': modules,
        'targets': {'portfolio': {'entry': 'web/index.html', 'compiled_module': 'web/tangents.js', 'ui': 'web/lab.js'}, 'roofed': {'entry': 'web/cavern.html', 'compiled_module': 'web/cavern.js', 'ui': 'web/cavern-ui.js'}},
        'scope': 'Actual C++ simulation/renderers compiled to separate WASM modules; browser UI observation. No ESP32 instruction, SPI DMA, touch controller, flash cache or RTOS emulation.',
        'physical': 'PHYSICAL NOT RUN', 'utc': time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())}
    (out/'PACKAGE-RECEIPT.json').write_text(json.dumps(manifest, indent=2)+'\n')
    (out/'README.md').write_text('''# Selective mergedown: offline evaluator / Draft HOLD

Open `web/index.html` for the existing portfolio, or `web/cavern.html` for The Roofed Atlas.
The two entry pages load separate C++ WebAssembly modules. The `.js` files embed their
WASM, so the evaluator can run from this folder without a server or network. The
`embedded-wasm` directory contains extracted inspection copies; it is not needed to run.

These are exact-byte rebuilds of the outputs tested in Firefox and Chromium in run
48902117444, candidate bf9dc27dabb87164baa7c28006404723b76c4449. The package receipt
joins all source inputs back to that Git commit and every rebuilt output to the prior
browser receipt. `browser-evidence` preserves those original reports and captures.
`source-inputs` is the exact recorded dependency set, not a substitute Git history.

For a full rebuild, check out the pinned candidate, activate Emscripten 3.1.74 from emsdk
3d6d8ee910466516a53e665b86458faa81dae9ba and run `python tools/build.py web` in
`experiments/voxel-frontiers-003`. The build receipt records all compiler flags.

The existing HTML and UI are unchanged. Navigation to the historical media gallery is
not included in this focused build. The portfolio and Roofed remain independently
compiled modules; the native walker is a separate historical evaluator/package.

This runs actual C++ algorithms and browser controls. It does not emulate ESP32 timing,
SPI DMA, touch hardware, flash cache or RTOS contention. Browser timings are not CYD
frame rates. PHYSICAL NOT RUN. No firmware, profiler, lighting or artwork was changed.
''')
    files = sorted(p for p in out.rglob('*') if p.is_file())
    (out/'SHA256SUMS').write_text(''.join(f'{sha(p)}  {p.relative_to(out)}\n' for p in files))
    print(json.dumps(manifest, indent=2))

if __name__ == '__main__': main()
