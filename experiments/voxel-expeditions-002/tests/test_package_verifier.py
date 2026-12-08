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
    # Independently accepted stock layout metadata must also match the
    # shipped no-device flasher contract, beyond image offset agreement.
    firmware_result=verifier.verify_package(ROOT/"build/distributions/CYD-VOXEL-EXPEDITIONS-002-FIRMWARE.zip",
        Namespace(extract_parent=work/"firmware-extracted",repo=ROOT.parents[1],
                  source_prefix="experiments/voxel-expeditions-002",no_git=False))
    firmware_root=Path(firmware_result["extracted_root"])
    firmware_source=verifier.json_document(firmware_root/"SOURCE.json")
    layout_path=firmware_root/"modes/aviator/flash-layout.json"
    layout_bytes=layout_path.read_bytes();layout_original=json.loads(layout_bytes)
    for field,value in (("format",2),("chip","esp32s3"),("flash_size_bytes",8388608),
                        ("flash_mode","qio"),("flash_frequency_hz",80000000)):
        changed_layout=dict(layout_original);changed_layout[field]=value
        layout_path.write_text(json.dumps(changed_layout))
        rejects("non-stock flash-layout metadata "+field,lambda:verifier.verify_firmware(firmware_root,firmware_source))
        layout_path.write_bytes(layout_bytes)
    layout_path.write_text(json.dumps(layout_original["images"]))
    rejects("layout missing target metadata",lambda:verifier.verify_firmware(firmware_root,firmware_source))
    layout_path.write_bytes(layout_bytes)
    # Exercise the actually delivered archive after fresh independent extraction.
    # No synthetic Git identity is substituted for the candidate source.
    repository = ROOT.parents[1]
    prefix = "experiments/voxel-expeditions-002"
    archive_path = ROOT / "build/distributions/CYD-VOXEL-EXPEDITIONS-002-BROWSER.zip"
    result = verifier.verify_package(archive_path, Namespace(extract_parent=work / "extracted",
                                      repo=repository, source_prefix=prefix, no_git=False))
    assert result["status"] == "PASS" and result["extracted_rehash"] == "PASS"
    checks.append({"name": "actual whole browser archive, strict Git binding and fresh extraction", "pass": True})
    bound = Path(result["extracted_root"])
    source = verifier.json_document(bound / "SOURCE.json")
    manifest = verifier.json_document(bound / "package-manifest.json")
    baseline_source = json.dumps(source)
    baseline_manifest = json.dumps(manifest)
    original_receipt = (bound / "build-receipt.json").read_bytes()
    original_media_receipt = (bound / "media/build-receipt.json").read_bytes()
    def rebind():
        """Repair outer hashes so the deeper semantic check must reject."""
        (bound / "SOURCE.json").write_text(json.dumps(source, indent=2) + "\n")
        manifest["source"] = {"commit": source["commit"], "tree": source["tree"],
                             "source_file_sha256": verifier.sha((bound / "SOURCE.json").read_bytes())}
        files = sorted(p for p in bound.rglob("*") if p.is_file() and p.name not in ("package-manifest.json", "SHA256SUMS.txt"))
        (bound / "SHA256SUMS.txt").write_text("".join(verifier.sha(p.read_bytes()) + "  " +
                                                   p.relative_to(bound).as_posix() + "\n" for p in files))
        manifest["files"] = {p.relative_to(bound).as_posix(): {"sha256": verifier.sha(p.read_bytes()), "bytes": p.stat().st_size}
                             for p in bound.rglob("*") if p.is_file() and p.name != "package-manifest.json"}
        (bound / "package-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    def check_rejection(name):
        rebind()
        rejects(name, lambda: verifier.verify_source(bound, manifest, repository, prefix, False))
    def reset():
        nonlocal source, manifest
        source = json.loads(baseline_source); manifest = json.loads(baseline_manifest)
        (bound / "build-receipt.json").write_bytes(original_receipt)
        (bound / "media/build-receipt.json").write_bytes(original_media_receipt)
        rebind()
    notice = bound / "licenses/VOXEL-LINEAGE.md"; original_notice = notice.read_bytes()
    notice.write_bytes(original_notice + b"\nAltered non-build source fixture.\n")
    check_rejection("altered non-build copied notice with coherent outer hashes")
    source["package_inputs"]["aviator/NOTICE.md"] = verifier.sha(notice.read_bytes())
    check_rejection("coherently rebound non-build notice differs from actual Git blob")
    notice.write_bytes(original_notice); reset()
    del source["package_inputs"]["aviator/NOTICE.md"]
    check_rejection("omitted mandatory non-build input"); reset()
    del source["package_files"]["licenses/VOXEL-LINEAGE.md"]
    check_rejection("omitted package copy mapping"); reset()
    source["donors"]["visions"] = {"commit": "0" * 40}
    check_rejection("donor identity differs from committed intake"); reset()
    original_sums = (bound / "SHA256SUMS.txt").read_bytes()
    (bound / "SHA256SUMS.txt").write_bytes(b"0" * 64 + b"  fake.txt\n")
    rejects("stale human-readable checksum inventory", lambda: verifier.verify_source(bound, manifest, repository, prefix, False))
    (bound / "SHA256SUMS.txt").write_bytes(original_sums)
    script = bound / "lab.js"; original_js = script.read_bytes()
    script.write_bytes(original_js + b"\n// changed after compilation\n")
    check_rejection("build output changed after receipt"); script.write_bytes(original_js); reset()
    receipt = json.loads(original_receipt)
    receipt["inputs"]["sideworld/sideworld.cpp"] = "0" * 64
    receipt["source_sha256"] = verifier.input_digest(receipt["inputs"])
    (bound / "build-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    source["targets"]["web"].update(inputs=receipt["inputs"], source_sha256=receipt["source_sha256"],
                                    build_receipt_sha256=verifier.sha((bound / "build-receipt.json").read_bytes()))
    check_rejection("coherently forged production input differs from actual Git blob"); reset()
    receipt = json.loads(original_receipt)
    del receipt["inputs"]["sideworld/expedition_world.hpp"]
    receipt["source_sha256"] = verifier.input_digest(receipt["inputs"])
    (bound / "build-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    source["targets"]["web"].update(inputs=receipt["inputs"], source_sha256=receipt["source_sha256"],
                                    build_receipt_sha256=verifier.sha((bound / "build-receipt.json").read_bytes()))
    check_rejection("coherent receipt omits authored world production dependency"); reset()
    atlas = bound / "media/atlas/native-atlas.png"; original_atlas = atlas.read_bytes()
    atlas.write_bytes(original_atlas[:-1] + bytes([original_atlas[-1] ^ 1]))
    check_rejection("generated atlas changed despite coherent outer inventory")
    atlas.write_bytes(original_atlas); reset()
    del source["generated"]
    check_rejection("generated evidence binding omitted"); reset()
    media = json.loads(original_media_receipt)
    del media["inputs"]["tools/build_media.py"]
    media["source_sha256"] = verifier.input_digest(media["inputs"])
    (bound / "media/build-receipt.json").write_text(json.dumps(media, indent=2) + "\n")
    source["generated"]["media"].update(inputs=media["inputs"], source_sha256=media["source_sha256"],
        build_receipt_sha256=verifier.sha((bound / "media/build-receipt.json").read_bytes()))
    check_rejection("coherent evidence receipt omits actual producer"); reset()
    media = json.loads(original_media_receipt)
    media["commit"] = source["base"]
    (bound / "media/build-receipt.json").write_text(json.dumps(media, indent=2) + "\n")
    source["generated"]["media"].update(build_commit=media["commit"],
        build_receipt_sha256=verifier.sha((bound / "media/build-receipt.json").read_bytes()))
    check_rejection("generated media from a different source commit"); reset()
    media = json.loads(original_media_receipt)
    del media["inputs"]["tools/benchmark_interleaved.cpp"]
    media["source_sha256"] = verifier.input_digest(media["inputs"])
    (bound/"media/build-receipt.json").write_text(json.dumps(media,indent=2)+"\n")
    source["generated"]["media"].update(inputs=media["inputs"],source_sha256=media["source_sha256"],
        build_receipt_sha256=verifier.sha((bound/"media/build-receipt.json").read_bytes()))
    check_rejection("coherent media receipt omits compiled phase benchmark source");reset()
    media=json.loads(original_media_receipt)
    media["benchmark_dependencies"]["phases"]["commit"]=source["base"]
    (bound/"media/build-receipt.json").write_text(json.dumps(media,indent=2)+"\n")
    source["generated"]["media"]["build_receipt_sha256"]=verifier.sha((bound/"media/build-receipt.json").read_bytes())
    check_rejection("coherent outer receipt relabels stale benchmark dependency");reset()
    # Delete an actual raw output from each producer while repairing every outer
    # inventory and media receipt hash. The nested producer receipt is unchanged,
    # so only its mandatory selected-output contract can reject the omission.
    for label in ("phases","sideworld","mesa"):
        media=json.loads(original_media_receipt)
        producer_path=bound/"media"/media["benchmark_dependencies"][label]["path"]
        producer=json.loads(producer_path.read_bytes())
        relative=next(name for name in producer["outputs"] if name.endswith(".csv"))
        raw=producer_path.parent.joinpath(*verifier.safe_relative(relative).parts)
        original_raw=raw.read_bytes()
        media_name=raw.relative_to(bound/"media").as_posix()
        raw.unlink()
        del media["outputs"][media_name]
        (bound/"media/build-receipt.json").write_text(json.dumps(media,indent=2)+"\n")
        source["generated"]["media"]["build_receipt_sha256"]=verifier.sha((bound/"media/build-receipt.json").read_bytes())
        def missing_selected_output():
            try:
                verifier.verify_source(bound,manifest,repository,prefix,False)
            except verifier.VerificationError as error:
                assert str(error).startswith("Missing required packaged measurement:"),str(error)
                raise
        try:
            rebind()
            rejects("deleted "+label+" raw measurement with coherent outer inventories",missing_selected_output)
        finally:
            raw.write_bytes(original_raw)
            reset()
    # A short excerpt cannot be relabelled as the complete qualified journey
    # merely by repairing the metadata and all outer content hashes.
    journey_path=bound/"media/sideworld/scene-3-journey.json"
    original_journey=journey_path.read_bytes()
    journey=json.loads(original_journey)
    journey["recorded_frames"]=2
    journey["stream_bytes"]=2*320*240*3
    journey["nominal_recording_duration_seconds"]=2/30
    journey["ffprobe"]["frames"]=2
    journey["ffprobe"]["duration_seconds"]=2/30
    journey_path.write_text(json.dumps(journey,indent=2)+"\n")
    media=json.loads(original_media_receipt)
    media["outputs"]["sideworld/scene-3-journey.json"]=verifier.sha(journey_path.read_bytes())
    (bound/"media/build-receipt.json").write_text(json.dumps(media,indent=2)+"\n")
    source["generated"]["media"]["build_receipt_sha256"]=verifier.sha((bound/"media/build-receipt.json").read_bytes())
    def excerpt_is_not_a_journey():
        try:
            verifier.verify_source(bound,manifest,repository,prefix,False)
        except verifier.VerificationError as error:
            assert str(error)=="Sideworld journey does not cover its whole qualified trace",str(error)
            raise
    try:
        rebind()
        rejects("short recording metadata relabelled as a full Sideworld journey",excerpt_is_not_a_journey)
    finally:
        journey_path.write_bytes(original_journey)
        reset()
    source["tree"] = "0" * 40
    check_rejection("false Git commit/tree relationship"); reset()
    result = {"status": "PASS", "checks": len(checks), "cases": checks, "firmware_executed": False, "serial_access": False,
              'source_fixture': {'scope': 'Actual independently extracted successor browser package',
                                 'commit': source['commit'], 'shared_branch_or_ref_changed': False},
              "verifier_sha256": hashlib.sha256((ROOT / "tools/verify_packages.py").read_bytes()).hexdigest()}
    (parent / "selftest.json").write_text(json.dumps(result, indent=2) + "\n")
    shutil.rmtree(work)  # Passing disposable fixtures are reproducible from the retained source and receipts.
    print(json.dumps({"status": "PASS", "checks": len(checks), "evidence": str(parent / "selftest.json")}))


if __name__ == "__main__": main()
