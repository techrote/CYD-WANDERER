#!/usr/bin/env python3
"""Adversarial structural checks of the independent delivery verifier.

Uses fresh temporary evidence directories and existing build artifacts as read-only
fixtures. No packaged executable or physical operation is ever invoked.
"""
import base64
from argparse import Namespace
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("package_verifier", ROOT / "tools/verify_packages.py")
verifier = importlib.util.module_from_spec(spec); spec.loader.exec_module(verifier)
checks = []


def rejects(name, function):
    try:
        function()
    except (verifier.VerificationError, zipfile.BadZipFile):
        checks.append({"name": name, "rejected": True}); return
    raise AssertionError("Verifier admitted invalid fixture: " + name)


def archive(entries):
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w", zipfile.ZIP_DEFLATED) as output:
        for name, data, mode in entries:
            info = zipfile.ZipInfo(name)
            if mode: info.external_attr = mode << 16
            output.writestr(info, data)
    buffer.seek(0)
    return zipfile.ZipFile(buffer)


def main():
    parent = ROOT / "build/package-verification"; parent.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="selftest-", dir=parent))
    with archive([("package/file.txt", b"valid", 0)]) as value:
        root, files, total = verifier.inspect_zip(value)
        assert root == "package" and len(files) == 1 and total == 5
        checks.append({"name": "valid single-root ZIP", "pass": True})
    for name in ("../escape", "package/../../escape", "/absolute/file", "package/C:/escape", "package/back\\slash", "package/con.txt", "package/file. ", "package/query?.txt", "package/star*.txt"):
        with archive([(name, b"x", 0)]) as value:
            rejects("unsafe ZIP name " + name, lambda: verifier.inspect_zip(value))
    for name, entries in [
        ("case collision", [("root/A", b"a", 0), ("root/a", b"b", 0)]),
        ("multiple roots", [("one/a", b"a", 0), ("two/b", b"b", 0)]),
        ("symlink", [("root/a", b"../../escape", stat.S_IFLNK | 0o777)]),
        ("named pipe", [("root/a", b"", stat.S_IFIFO | 0o600)]),
        ("file ancestor", [("root/a", b"a", 0), ("root/a/b", b"b", 0)]),
        ("case-insensitive file ancestor", [("root/A", b"a", 0), ("root/a/b", b"b", 0)]),
        ("directory payload", [("root/dir/", b"hidden", stat.S_IFDIR | 0o755)]),
    ]:
        with archive(entries) as value: rejects(name, lambda: verifier.inspect_zip(value))
    damaged_zip = work / "bad-crc.zip"
    with zipfile.ZipFile(damaged_zip, "w", zipfile.ZIP_STORED) as output:
        output.writestr("fixture/payload.txt", b"ORIGINAL")
    damaged_zip.write_bytes(damaged_zip.read_bytes().replace(b"ORIGINAL", b"CHANGED!", 1))
    rejects("payload CRC differs from central directory", lambda: verifier.extract_fresh(damaged_zip, work / "crc-extraction"))
    duplicate = work / "duplicate.json"; duplicate.write_text('{"format":1,"format":2}')
    rejects("duplicate JSON keys", lambda: verifier.json_document(duplicate))
    fixture = work / "manifest"; fixture.mkdir()
    payload = b"hello"; inventory = {"file.txt": {"sha256": hashlib.sha256(payload).hexdigest(), "bytes": len(payload)}}
    manifest = {"format": 1, "kind": "browser", "files": dict(inventory)}
    (fixture / "package-manifest.json").write_text(json.dumps(manifest))
    verifier.check_manifest(fixture, inventory)
    manifest["files"]["file.txt"] = {"sha256": "0" * 64, "bytes": len(payload)}
    (fixture / "package-manifest.json").write_text(json.dumps(manifest))
    rejects("incorrect manifest digest", lambda: verifier.check_manifest(fixture, inventory))
    manifest["files"] = {}; (fixture / "package-manifest.json").write_text(json.dumps(manifest))
    rejects("omitted inventory member", lambda: verifier.check_manifest(fixture, inventory))
    actual = ROOT / ".pio/build/cyd-sideworld"
    image = (actual / "firmware.bin").read_bytes()
    verifier.inspect_image(image, "real sideworld")
    for name, index, value in [("S3 chip identity", 12, 9), ("80MHz image", 3, 0x2f), ("corrupted segment", 72, image[72] ^ 1), ("corrupted digest", len(image)-1, image[-1] ^ 1)]:
        changed = bytearray(image); changed[index] = value
        rejects(name, lambda: verifier.inspect_image(bytes(changed), name))
    partitions = (actual / "partitions.bin").read_bytes(); verifier.inspect_partitions(partitions)
    changed = bytearray(partitions); changed[12] ^= 1
    rejects("corrupted partition MD5", lambda: verifier.inspect_partitions(bytes(changed)))
    rejects("truncated partition table", lambda: verifier.inspect_partitions(partitions[:32]))
    elf = (actual / "firmware.elf").read_bytes(); mapping = (actual / "firmware.map").read_bytes()
    verifier.inspect_elf(elf, "sideworld", mapping)
    rejects("swapped tangent ELF/map", lambda: verifier.inspect_elf(elf, "isometric", mapping))
    browser = work / "browser"; shutil.copytree(ROOT / "build/web", browser)
    (browser / "START-HERE.md").write_text("Local evaluator.\n")
    (browser / "START-HERE.html").write_text('<a href="https://example.invalid/documentation">Optional documentation</a>')
    (browser / "SOURCE.json").write_text("{}")  # SOURCE validation is a separate stage; this tests resource structure only.
    report = verifier.verify_browser(browser)
    assert report["embedded_wasm"]["function_count"] > 10 and report["documentation_links_allowed"] >= 1
    checks.append({"name": "actual embedded module and optional docs link", "pass": True})
    index = (browser / "index.html").read_text()
    for extra in ['<script src="https://example.invalid/required.js"></script>', '<script>fetch("https://example.invalid/required")</script>', '<img src="../outside.png">', '<script type="module">import {x} from "https://example.invalid/module.js";</script>']:
        (browser / "index.html").write_text(index + extra)
        rejects("runtime dependency " + extra, lambda: verifier.verify_browser(browser))
    (browser / "index.html").write_text(index)
    module_path = browser / "tangents.js"; module = module_path.read_text()
    changed, count = re.subn(r"function getWasmBinary\(binaryFile\)\{return getBinarySync\(binaryFile\)\}", "function getWasmBinary(binaryFile){return fetch(binaryFile)}", module)
    assert count == 1; module_path.write_text(changed)
    rejects("external WASM fetch path", lambda: verifier.verify_browser(browser))
    module_path.write_text(module)
    payload = re.findall(r"data:application/(?:octet-stream|wasm);base64,([A-Za-z0-9+/=]{16,})", module)[0]
    wasm = base64.b64decode(payload, validate=True); verifier.inspect_wasm(wasm)
    rejects("WASM bad magic", lambda: verifier.inspect_wasm(b"xxxx" + wasm[4:]))
    rejects("WASM truncated body", lambda: verifier.inspect_wasm(wasm[:-100]))
    # Actual compiled outputs plus current non-build sources form a synthetic
    # test-only Git object store. No shared repository branch/ref is mutated.
    # Real distribution acceptance separately requires its real candidate commit.
    bound = work / "source-bound-browser"; shutil.copytree(ROOT / "build/web", bound)
    receipt = verifier.json_document(bound / "build-receipt.json")
    original_repository = ROOT.parents[1]
    original_head = subprocess.check_output(['git', '-C', str(original_repository), 'rev-parse', 'HEAD'], text=True).strip()
    original_objects = subprocess.check_output(['git', '-C', str(original_repository), 'rev-parse', '--path-format=absolute', '--git-path', 'objects'], text=True).strip()
    repository = work / 'fixture.git'
    subprocess.run(['git', 'init', '--bare', '--quiet', str(repository)], check=True)
    (repository / 'objects/info/alternates').write_text(original_objects + '\n')
    def git(*arguments):
        return subprocess.check_output(["git", "-C", str(repository), *arguments], text=True).strip()
    package_paths = {'tools/package.py', 'evidence/intake/source-identities.json', 'vendor/SOURCES.json', 'aviator/NOTICE.md',
                     'aviator/evidence/aviator-visual-atlas.png', 'sideworld/evidence/sideworld-atlas.png', 'isometric/evidence/isometric-atlas.png',
                     'evidence/browser-firefox/comparative-atlas.png', 'aviator/evidence/source-receipt.json',
                     'sideworld/evidence/receipt.json', 'sideworld/evidence/MANIFEST.json', 'isometric/evidence/qualification-receipt.json',
                     'isometric/evidence/route-input-trace.jsonl', 'sideworld/evidence/foundry-service-tunnel-input.csv'}
    for scene in range(3):
        package_paths.update({f'aviator/evidence/aviator-{scene}-input.csv', f'sideworld/evidence/scene-{scene}-input.csv'})
    for folder in ('vendor/notices', 'media'):
        package_paths.update(str(path.relative_to(ROOT)) for path in (ROOT / folder).rglob('*') if path.is_file())
    package_paths.update(str(path.relative_to(ROOT)) for path in (ROOT / 'sideworld/evidence').glob('*.gif'))
    package_paths.update(str(path.relative_to(ROOT)) for path in (ROOT / 'aviator/evidence').glob('*-video.json'))
    git('read-tree', original_head)
    inputs, copies = {}, {}
    for name in sorted(package_paths):
        raw = (ROOT / name).read_bytes(); inputs[name] = verifier.sha(raw)
        blob = subprocess.check_output(['git', '-C', str(repository), 'hash-object', '-w', '--stdin'], input=raw).decode().strip()
        git('update-index', '--add', '--cacheinfo', '100644', blob, 'experiments/voxel-tangents-001/' + name)
        if name in ('tools/package.py', 'evidence/intake/source-identities.json'): continue
        destination = ('licenses/' + Path(name).name) if name.startswith('vendor/notices/') else {
            'aviator/NOTICE.md': 'licenses/VOXEL-LINEAGE.md', 'vendor/SOURCES.json': 'licenses/DISPLAY-SOURCES.json'}.get(name, 'research/' + name)
        copies[destination] = name
        target = bound / destination; target.parent.mkdir(parents=True, exist_ok=True); target.write_bytes(raw)
    fixture_tree = git('write-tree')
    fixture_commit = subprocess.check_output(['git', '-C', str(repository), '-c', 'user.name=Package Audit Fixture',
        '-c', 'user.email=fixture@example.invalid', 'commit-tree', fixture_tree, '-p', original_head],
        input=b'Synthetic verification fixture; no published/shared ref mutation\n').decode().strip()
    intake = verifier.json_document(ROOT / 'evidence/intake/source-identities.json')
    source = {"format": 1, "repository": "techrote/CYD-WANDERER", "commit": fixture_commit,
              "tree": fixture_tree, "base": "c6e517f8e944f3591f6745862ce76149a28e50f5",
              "targets": {"web": {"inputs": receipt["inputs"], "source_sha256": receipt["source_sha256"],
                                   "build_receipt_sha256": verifier.sha((bound / "build-receipt.json").read_bytes()),
                                   "build_commit": receipt["commit"], "build_tree": receipt["tree"]}},
              "donors": {'visions': intake['visions_reference'], 'wander_readonly': intake['wander_readonly_reference'],
                         'inspected_pr1': intake['pr1'], 'amber_rift': intake['amber_rift']},
              'package_inputs': inputs, 'package_files': copies, "physical_operations": []}
    (bound / "SOURCE.json").write_text(json.dumps(source, indent=2) + "\n")
    sums = ''.join(verifier.sha(path.read_bytes()) + '  ' + str(path.relative_to(bound)) + '\n'
                   for path in sorted(bound.rglob('*')) if path.is_file())
    (bound / 'SHA256SUMS.txt').write_text(sums)
    source_binding = {"commit": source["commit"], "tree": source["tree"], "source_file_sha256": verifier.sha((bound / "SOURCE.json").read_bytes())}
    manifest = {"format": 1, "kind": "browser", "source": source_binding,
                'generator': {'path': 'experiments/voxel-tangents-001/tools/package.py', 'sha256': inputs['tools/package.py']},
                "files": {str(path.relative_to(bound)): {"sha256": verifier.sha(path.read_bytes()), "bytes": path.stat().st_size}
                          for path in bound.rglob("*") if path.is_file()}}
    (bound / "package-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    bound_zip = work / "source-bound-browser.zip"
    with zipfile.ZipFile(bound_zip, "w", zipfile.ZIP_DEFLATED) as output:
        for path in bound.rglob("*"):
            if path.is_file(): output.write(path, "fixture/" + str(path.relative_to(bound)))
    result = verifier.verify_package(bound_zip, Namespace(extract_parent=work / "extracted", repo=repository,
                                     source_prefix="experiments/voxel-tangents-001", no_git=False))
    assert result["status"] == "PASS" and result["archive"] == str(bound_zip.resolve()) and result["extracted_rehash"] == "PASS"
    checks.append({"name": "whole browser archive, strict Git binding and fresh extraction", "pass": True})
    baseline_source = json.dumps(source)
    def write_source():
        (bound / 'SOURCE.json').write_text(json.dumps(source, indent=2) + '\n')
        source_binding['source_file_sha256'] = verifier.sha((bound / 'SOURCE.json').read_bytes())
    notice = bound / 'licenses/VOXEL-LINEAGE.md'; original_notice = notice.read_bytes()
    notice.write_bytes(original_notice + b'\nAltered non-build source fixture.\n')
    rejects('altered non-build copied notice', lambda: verifier.verify_source(bound, manifest, repository, 'experiments/voxel-tangents-001', False))
    source['package_inputs']['aviator/NOTICE.md'] = verifier.sha(notice.read_bytes()); write_source()
    rejects('coherently rebound non-build notice differs from Git blob', lambda: verifier.verify_source(bound, manifest, repository, 'experiments/voxel-tangents-001', False))
    notice.write_bytes(original_notice); source = json.loads(baseline_source); write_source()
    del source['package_inputs']['aviator/NOTICE.md']; write_source()
    rejects('omitted mandatory non-build input', lambda: verifier.verify_source(bound, manifest, repository, 'experiments/voxel-tangents-001', False))
    source = json.loads(baseline_source); del source['package_files']['licenses/VOXEL-LINEAGE.md']; write_source()
    rejects('omitted package copy mapping', lambda: verifier.verify_source(bound, manifest, repository, 'experiments/voxel-tangents-001', False))
    source = json.loads(baseline_source); source['donors']['visions'] = {'commit': '0' * 40}; write_source()
    rejects('donor identity differs from committed intake', lambda: verifier.verify_source(bound, manifest, repository, 'experiments/voxel-tangents-001', False))
    source = json.loads(baseline_source); write_source()
    original_sums = (bound / 'SHA256SUMS.txt').read_bytes(); (bound / 'SHA256SUMS.txt').write_bytes(b'0' * 64 + b'  fake.txt\n')
    rejects('stale human-readable checksum inventory', lambda: verifier.verify_source(bound, manifest, repository, 'experiments/voxel-tangents-001', False))
    (bound / 'SHA256SUMS.txt').write_bytes(original_sums)
    original_js = (bound / "lab.js").read_bytes(); (bound / "lab.js").write_bytes(original_js + b"\n// changed\n")
    rejects("build output changed after receipt", lambda: verifier.verify_source(bound, manifest, repository, "experiments/voxel-tangents-001", False))
    (bound / "lab.js").write_bytes(original_js)
    receipt["inputs"]["sideworld/sideworld.cpp"] = "0" * 64
    receipt["source_sha256"] = verifier.input_digest(receipt["inputs"])
    (bound / "build-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    source["targets"]["web"].update(inputs=receipt["inputs"], source_sha256=receipt["source_sha256"],
                                 build_receipt_sha256=verifier.sha((bound / "build-receipt.json").read_bytes()))
    (bound / "SOURCE.json").write_text(json.dumps(source, indent=2) + "\n")
    source_binding["source_file_sha256"] = verifier.sha((bound / "SOURCE.json").read_bytes())
    rejects("coherently forged source receipt differs from actual Git blob", lambda: verifier.verify_source(bound, manifest, repository, "experiments/voxel-tangents-001", False))
    del receipt["inputs"]["vendor/visions/include/visions/display/pipeline.h"]
    receipt["source_sha256"] = verifier.input_digest(receipt["inputs"])
    (bound / "build-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    source["targets"]["web"].update(inputs=receipt["inputs"], source_sha256=receipt["source_sha256"],
                                 build_receipt_sha256=verifier.sha((bound / "build-receipt.json").read_bytes()))
    (bound / "SOURCE.json").write_text(json.dumps(source, indent=2) + "\n")
    source_binding["source_file_sha256"] = verifier.sha((bound / "SOURCE.json").read_bytes())
    rejects("coherent receipt omits a donor production dependency", lambda: verifier.verify_source(bound, manifest, repository, "experiments/voxel-tangents-001", False))
    source["tree"] = "0" * 40; source_binding["tree"] = source["tree"]
    (bound / "SOURCE.json").write_text(json.dumps(source, indent=2) + "\n")
    source_binding["source_file_sha256"] = verifier.sha((bound / "SOURCE.json").read_bytes())
    rejects("false Git commit/tree relation", lambda: verifier.verify_source(bound, manifest, repository, "experiments/voxel-tangents-001", False))
    result = {"status": "PASS", "checks": len(checks), "cases": checks, "firmware_executed": False, "serial_access": False,
              'git_fixture': {'scope': 'Synthetic temporary Git object store, actual current bytes', 'parent': original_head,
                              'commit': fixture_commit, 'shared_branch_or_ref_changed': False},
              "verifier_sha256": hashlib.sha256((ROOT / "tools/verify_packages.py").read_bytes()).hexdigest()}
    (parent / "selftest.json").write_text(json.dumps(result, indent=2) + "\n")
    shutil.rmtree(work)  # Passing disposable fixtures are reproducible from the retained source and receipts.
    print(json.dumps({"status": "PASS", "checks": len(checks), "evidence": str(parent / "selftest.json")}))


if __name__ == "__main__": main()
