#!/usr/bin/env python3
"""Independent, read-only distribution audit with fresh, bounded ZIP extraction.

This verifier never imports a packaged Python script, runs firmware, opens serial
ports, or invokes a flasher. It does not trust package-manifest.json for structural
validity. ESP image/table parsing follows the pinned Espressif image-format header,
esptool/bin_image.py, and framework tools/gen_esp32part.py; these are independently
implemented checks, not an invocation of the packaging builder.
"""
from __future__ import annotations
import argparse
import ast
import base64
import binascii
import csv
import hashlib
from html.parser import HTMLParser
import json
import math
from pathlib import Path, PurePosixPath
import re
import stat
import statistics
import struct
import subprocess
import tempfile
import time
import unicodedata
from urllib.parse import unquote, urlsplit
import zipfile

HEX40 = re.compile(r"[0-9a-f]{40}\Z")
HEX64 = re.compile(r"[0-9a-f]{64}\Z")
MODES = ("aviator", "sideworld", "isometric")
FLASH_BYTES = 4 * 1024 * 1024
BOOT_APP0_SHA256 = "f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0"
FRAMEWORK = "platformio/framework-arduinoespressif32@4.20017.260907+sha.dcc1105b"
MARKERS = {"aviator": b"8tangents7aviator7Aviator", "sideworld": b"8tangents9sideworld9Sideworld",
           "isometric": b"8tangents9isometric9Isometric"}


class VerificationError(RuntimeError):
    pass


def require(condition, message):
    if not condition:
        raise VerificationError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def safe_relative(value, *, directory=False):
    require(isinstance(value, str) and value, "Empty or non-string path")
    require("\\" not in value and "\x00" not in value, f"Unsafe path separators: {value!r}")
    require(not any(ord(char) < 32 for char in value), f"Control character in path: {value!r}")
    require(unicodedata.normalize("NFC", value) == value, f"Non-normalized Unicode path: {value!r}")
    if directory:
        value = value.rstrip("/")
    parts = value.split("/")
    require(all(part not in ("", ".", "..") for part in parts), f"Traversal/absolute path: {value!r}")
    for part in parts:
        require(not any(character in part for character in ':<>"|?*') and not part.endswith((".", " ")), f"Unsafe Windows path: {value!r}")
        stem = part.split(".", 1)[0].upper()
        require(stem not in {"CON", "PRN", "AUX", "NUL"} and not re.fullmatch(r"(?:COM|LPT)[1-9]", stem),
                f"Windows device path: {value!r}")
    return PurePosixPath(*parts)


def json_document(path, *, object_required=True):
    require(path.is_file() and path.stat().st_size <= 16 * 1024 * 1024, f"Missing/oversized JSON: {path}")
    def object_pairs(pairs):
        obj = {}
        for key, value in pairs:
            require(key not in obj, f"Duplicate JSON key {key!r} in {path}")
            obj[key] = value
        return obj
    try:
        result = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=object_pairs,
                            parse_constant=lambda value: (_ for _ in ()).throw(VerificationError(f"Non-finite JSON {value}")))
    except (ValueError, UnicodeError) as error:
        raise VerificationError(f"Invalid JSON {path}: {error}") from error
    require(not object_required or isinstance(result, dict), f"Expected JSON object: {path}")
    return result


def inspect_zip(archive):
    entries = archive.infolist()
    require(entries and len(entries) <= 10000, "ZIP is empty or has excessive entries")
    roots, seen, files = set(), set(), {}
    total = 0
    for info in entries:
        path = safe_relative(info.filename, directory=info.is_dir())
        normalized = str(path).casefold()
        require(normalized not in seen, f"Duplicate/case-colliding ZIP path: {info.filename}")
        seen.add(normalized); roots.add(path.parts[0])
        require(not info.flag_bits & 1, f"Encrypted ZIP entry: {info.filename}")
        mode = info.external_attr >> 16
        kind = stat.S_IFMT(mode)
        require(kind in (0, stat.S_IFDIR, stat.S_IFREG), f"Link/special file in ZIP: {info.filename}")
        require(not stat.S_ISLNK(mode), f"Symbolic link in ZIP: {info.filename}")
        require(info.compress_type in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED), f"Unsupported ZIP compression: {info.filename}")
        if info.is_dir():
            require(kind in (0, stat.S_IFDIR), f"Directory type mismatch: {info.filename}")
            require(info.file_size == 0 and info.CRC == 0, f"Directory entry contains a payload: {info.filename}")
            continue
        require(kind in (0, stat.S_IFREG) and len(path.parts) >= 2, f"File outside a named root: {info.filename}")
        require(0 <= info.file_size <= 256 * 1024 * 1024, f"Oversized ZIP member: {info.filename}")
        total += info.file_size
        require(total <= 1024 * 1024 * 1024, "ZIP uncompressed payload exceeds 1 GiB audit bound")
        files[str(path)] = info
    require(len(roots) == 1, "ZIP must contain exactly one named root")
    folded_files = {name.casefold() for name in files}
    for name in files:
        path = PurePosixPath(name)
        for parent in path.parents:
            require(str(parent).casefold() not in folded_files, f"File/directory ancestor collision: {name}")
    return next(iter(roots)), files, total


def extract_fresh(zip_path, output_parent):
    output_parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(zip_path) as archive:
        root_name, files, total = inspect_zip(archive)
        parent = Path(tempfile.mkdtemp(prefix="extracted-", dir=output_parent))
        inventory = {}
        for full_name, info in files.items():
            relative = PurePosixPath(full_name)
            target = parent.joinpath(*relative.parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            digest, crc, count = hashlib.sha256(), 0, 0
            with archive.open(info) as source, target.open("xb") as output:
                while block := source.read(1024 * 1024):
                    count += len(block)
                    require(count <= info.file_size, f"ZIP member exceeds declared size: {full_name}")
                    digest.update(block); crc = binascii.crc32(block, crc); output.write(block)
            require(count == info.file_size and (crc & 0xffffffff) == info.CRC, f"ZIP size/CRC mismatch: {full_name}")
            inventory[str(PurePosixPath(*relative.parts[1:]))] = {"sha256": digest.hexdigest(), "bytes": count}
    return parent / root_name, inventory, total


def check_manifest(root, inventory):
    manifest = json_document(root / "package-manifest.json")
    require(type(manifest.get("format")) is int and manifest["format"] == 1, "Unsupported manifest format")
    require(manifest.get("kind") in ("browser", "firmware"), "Unknown package kind")
    listed = manifest.get("files")
    require(isinstance(listed, dict) and listed, "Manifest has no file inventory")
    actual = {path: data for path, data in inventory.items() if path != "package-manifest.json"}
    require(set(listed) == set(actual), f"Manifest inventory mismatch: missing={sorted(set(actual)-set(listed))}, extra={sorted(set(listed)-set(actual))}")
    for name, expected in listed.items():
        safe_relative(name)
        require(isinstance(expected, dict) and HEX64.fullmatch(str(expected.get("sha256", ""))), f"Bad manifest digest: {name}")
        require(type(expected.get("bytes")) is int and expected["bytes"] >= 0, f"Bad manifest byte count: {name}")
        require(expected["sha256"] == actual[name]["sha256"] and expected["bytes"] == actual[name]["bytes"], f"Manifest content mismatch: {name}")
    return manifest


def git_text(repo, *arguments):
    result = subprocess.run(["git", "-C", str(repo), *arguments], capture_output=True, check=False)
    require(result.returncode == 0, "Git read failed: " + result.stderr.decode("utf-8", errors="replace").strip())
    return result.stdout


def input_digest(inputs):
    require(isinstance(inputs, dict) and inputs, "Build/source receipt has no input map")
    for path, digest in inputs.items():
        safe_relative(path)
        require(isinstance(digest, str) and HEX64.fullmatch(digest), f"Bad source digest: {path}")
    # This is the exact serialization used by tools/build.py.
    return sha(json.dumps(inputs, sort_keys=True).encode())


def production_inputs_from_tree(paths, target):
    """Independent inventory of this evaluator's production dependency layout."""
    expected = {"common/engine.cpp", "tools/build.py"}
    for mode in MODES:
        expected.update({f"{mode}/{mode}.cpp", f"{mode}/{mode}.hpp"})
    expected.add("platform/web.cpp" if target == "web" else "platformio.ini")
    if target == "web": expected.update({"cavern/cavern.cpp","cavern/web.cpp"})
    if target != "web": expected.update({"tools/pio_receipt.py", "tools/elf_resources.py"})
    for name in paths:
        path = PurePosixPath(name)
        if (path.parent == PurePosixPath("common") and path.suffix == ".hpp") or (
            name.startswith("vendor/visions/include/") and path.suffix == ".h"):
            expected.add(name)
        if path.parent.as_posix() in (*MODES, *(("cavern",) if target == "web" else ())) and path.suffix in (".hpp", ".h"):
            expected.add(name)
        if target == "web" and path.parent == PurePosixPath("web"):
            expected.add(name)
        if target != "web" and (path.parent == PurePosixPath("platform/esp32") or (
                path.parent == PurePosixPath("vendor/visions/src") and path.suffix == ".cpp")):
            expected.add(name)
    require(expected <= set(paths), "Claimed source tree omits required production files")
    return expected


def package_inputs_from_tree(paths, kind):
    required = {'tools/package.py', 'evidence/intake/source-identities.json',
                'vendor/SOURCES.json', 'aviator/NOTICE.md'}
    required.update(name for name in paths if name.startswith('vendor/notices/'))
    if kind == 'firmware':
        required.update('distribution/' + name for name in ('flash_verified.py', 'FLASH-GUIDE.md', 'PHYSICAL-EVALUATION.md'))
    else:
        required.update({'OPERATOR-GUIDE.md', 'AUTHORING.md'})
    require(required <= set(paths), 'Claimed source tree omits required package documentation/media inputs')
    return required


def verify_package_sources(root, manifest, source, bound_build_files, repo, prefix, no_git, tree_paths):
    inputs = source.get('package_inputs'); input_digest(inputs)
    copies = source.get('package_files')
    require(isinstance(copies, dict) and copies, 'SOURCE package_files copy map is missing')
    required = package_inputs_from_tree(tree_paths if not no_git else list(inputs), manifest['kind'])
    require(required <= set(inputs), 'Package inputs omit required generator, donor, notice, guide or media sources: ' + str(sorted(required-set(inputs))))
    generator = manifest.get('generator')
    require(isinstance(generator, dict) and generator.get('path') == prefix + '/tools/package.py' and
            generator.get('sha256') == inputs['tools/package.py'], 'Package generator identity is not bound to SOURCE inputs')
    generated = {'SOURCE.json', 'SHA256SUMS.txt','source-reconstruction.patch'}
    reconstruction=source.get('reconstruction',{})
    require(reconstruction.get('base')==source['base'] and reconstruction.get('file')=='source-reconstruction.patch','Source reconstruction base/path differs')
    patch=(root/'source-reconstruction.patch').read_bytes()
    require(reconstruction.get('bytes')==len(patch) and reconstruction.get('sha256')==sha(patch),'Source patch identity differs')
    if not no_git:require(patch==git_text(repo,'diff','--binary','--full-index',source['base'],source['commit']),'Source patch does not reconstruct claimed candidate')
    if manifest['kind'] == 'firmware':
        generated.add('requirements-flashing.txt')
        require((root / 'requirements-flashing.txt').read_bytes() == b'esptool==4.11.0\n', 'Flashing requirement is not pinned exactly')
        for mode in MODES:
            generated.update({f'modes/{mode}/flash-layout.json', f'modes/{mode}/boot_app0.bin'})
    expected_copies = set(manifest['files']) - generated - bound_build_files
    require(set(copies) == expected_copies, 'Package copy-map coverage differs from actual non-build files: ' +
            str({'missing': sorted(expected_copies-set(copies)), 'extra': sorted(set(copies)-expected_copies)}))
    used = set()
    for destination, origin in copies.items():
        target = root.joinpath(*safe_relative(destination).parts); safe_relative(origin)
        require(origin in inputs and target.is_file() and sha(target.read_bytes()) == inputs[origin],
                f'Packaged copy differs from declared committed input: {destination} <- {origin}')
        used.add(origin)
    require(set(inputs) - used == {'tools/package.py', 'evidence/intake/source-identities.json'},
            'Package input inventory contains unexplained unused sources or omits its producer inputs')
    aliases = {'licenses/VOXEL-LINEAGE.md': 'aviator/NOTICE.md', 'licenses/DISPLAY-SOURCES.json': 'vendor/SOURCES.json'}
    if manifest['kind'] == 'firmware':
        aliases.update({name: 'distribution/' + name for name in ('flash_verified.py', 'FLASH-GUIDE.md', 'PHYSICAL-EVALUATION.md')})
    for destination, origin in aliases.items():
        require(copies.get(destination) == origin, 'Required package source alias is incorrect: ' + destination)
    if not no_git:
        intake = None
        for name, digest in inputs.items():
            raw = git_text(repo, 'cat-file', 'blob', source['commit'] + ':' + str(PurePosixPath(prefix) / safe_relative(name)))
            require(sha(raw) == digest, 'Non-build package input differs from claimed Git commit: ' + name)
            if name == 'evidence/intake/source-identities.json': intake = json.loads(raw)
        donors = {'visions': intake['visions_reference'], 'wander_readonly': intake['wander_readonly_reference'],
                  'inspected_pr1': intake['pr1'], 'amber_rift': intake['amber_rift']}
        require(source['donors'] == donors, 'SOURCE donor identities differ from the committed intake evidence')
    sums_path = root / 'SHA256SUMS.txt'; sums = {}
    require(sums_path.is_file(), 'Missing generated SHA256SUMS.txt')
    for line in sums_path.read_text(encoding='utf-8').splitlines():
        match = re.fullmatch(r'([0-9a-f]{64})  (.+)', line)
        require(match is not None and match[2] not in sums, 'Malformed/duplicate SHA256SUMS entry')
        safe_relative(match[2]); sums[match[2]] = match[1]
    expected_sums = {name: detail['sha256'] for name, detail in manifest['files'].items() if name != 'SHA256SUMS.txt'}
    require(sums == expected_sums, 'SHA256SUMS inventory/digests differ from the actual package manifest')
    return {'inputs': len(inputs), 'copied_files': len(copies), 'git_verified': not no_git,
            'generator_bound': True, 'donors_match_committed_intake': not no_git, 'sha256sums': 'PASS'}



def media_inputs_from_tree(paths):
    """Independently enumerate the native producer dependency contract."""
    expected = production_inputs_from_tree(paths, "firmware")
    expected.difference_update({"platformio.ini", "tools/pio_receipt.py", "tools/elf_resources.py"})
    expected.update({"platform/native.cpp", "tools/build_media.py", "tools/run_benchmarks.py", "tools/benchmark_interleaved.cpp",
                     "sideworld/run_expeditions.py", "sideworld/record_journeys.py", "sideworld/compare_coverage.py",
                     "isometric/run_cache_benchmark.py", "aviator/run_expedition_evidence.py",
                     "research/volumetric/render_review.py", "cavern/inspect_target.py", "aviator/run_stripe_comparison.py",
                     "cavern/run_ray_setup_comparison.py", "tools/test_crown_compatibility.py"})
    for name in paths:
        path = PurePosixPath(name)
        if path.parts[0] in (*MODES, "tests", "research", "cavern") and path.suffix in (".cpp", ".hpp", ".h"):
            expected.add(name)
    require(expected <= set(paths), "Media source tree omits a required producer")
    return expected



def verify_sideworld_journey(folder, outputs, source, inputs, scene):
    """Bind a full movie to every qualified ordinary-keyboard trace row."""
    base = folder / "sideworld"
    stem = f"scene-{scene}-journey"
    metadata_name = f"sideworld/{stem}.json"
    movie_name = f"sideworld/{stem}.mp4"
    trace_name = f"scene-{scene}-keys.csv"
    require({metadata_name, movie_name, "sideworld/" + trace_name} <= set(outputs),
            "Missing full Sideworld journey, metadata or qualified trace")
    metadata = json_document(base / (stem + ".json"))
    require(type(metadata.get("schema")) is int and metadata["schema"] == 1 and
            metadata.get("kind") == "complete-stage-keyboard-journey" and metadata.get("scene") == scene and
            metadata.get("seed") == 0x12345678 and
            metadata.get("controller") == "Engine.key -> shared InputRouter -> Sideworld.tick" and
            metadata.get("quality") == "Balanced" and metadata.get("calm") is False and
            metadata.get("guidance") is True and metadata.get("trace_matches_every_tick") is True,
            "Sideworld full-journey controller/settings scope differs")
    require(metadata.get("source_commit") == source["commit"] and metadata.get("source_tree") == source["tree"],
            "Sideworld journey is not from the packaged source")
    dependencies = metadata.get("source_sha256")
    input_digest(dependencies)
    expected_dependencies = {
        "common/engine.cpp", "common/engine.hpp", "common/contracts.hpp",
        "common/input.hpp", "common/progress.hpp", "common/overlay.hpp",
        "sideworld/capture_journey.cpp", "sideworld/sideworld.cpp",
        "sideworld/sideworld.hpp", "sideworld/expedition_world.hpp",
        "sideworld/expedition_fixtures.hpp", "sideworld/record_journeys.py",
        "sideworld/run_expeditions.py", "vendor/visions/include/visions/compute.h",
    }
    require(set(dependencies) == expected_dependencies and
            {"sideworld/capture_journey.cpp", "sideworld/record_journeys.py"} <= set(dependencies) and
            all(inputs.get(name) == digest for name, digest in dependencies.items()),
            "Sideworld journey recorder dependencies differ from packaged source")
    require(HEX64.fullmatch(str(metadata.get("recorder_binary_sha256", ""))) and
            metadata.get("recorder_binary_role") == "host build intermediate; not packaged",
            "Sideworld journey lacks its compiled recorder identity or scope")
    trace = base / trace_name
    require(metadata.get("trace_file") == trace_name and metadata.get("trace_sha256") == sha(trace.read_bytes()),
            "Sideworld journey trace identity differs")
    expected_fields = ["tick", "x", "y", "held", "pressed", "player_x", "player_y", "collected", "complete"]
    count, last = 0, None
    try:
        with trace.open(encoding="utf-8", newline="") as handle:
            reader = csv.DictReader(handle)
            require(reader.fieldnames == expected_fields, "Sideworld journey trace schema differs")
            for row in reader:
                require(count < 15000 and int(row["tick"]) == count,
                        "Sideworld journey trace tick sequence is discontinuous or oversized")
                require(last is None or int(last["complete"]) == 0,
                        "Sideworld journey trace continues after completion")
                require(all(math.isfinite(float(row[key])) for key in ("x", "y", "player_x", "player_y")),
                        "Sideworld journey trace contains non-finite coordinates")
                count += 1
                last = row
    except (csv.Error, UnicodeError, ValueError, TypeError) as error:
        raise VerificationError("Invalid Sideworld journey control trace: " + str(error)) from error
    require(count > 0 and last is not None and int(last["complete"]) == 1,
            "Sideworld journey trace does not end at completion")
    integer_fields = {
        "simulation_hz": 60, "capture_hz": 30, "step_stride": 2,
        "simulation_ticks": count, "trace_rows": count, "trace_first_tick": 0, "trace_last_tick": count - 1,
        "recorded_frames": 1 + (count + 1) // 2, "initial_frame_tick": 0, "last_frame_tick": count,
        "max_simulation_ticks": 15000, "max_recorded_frames": 7501,
        "dropped_ticks": 0, "rejected_mutations": 0,
    }
    frames = integer_fields["recorded_frames"]
    integer_fields["stream_bytes"] = frames * 320 * 240 * 3
    require(all(type(metadata.get(name)) is int and metadata[name] == value for name, value in integer_fields.items()) and
            metadata.get("initial_included") is True and metadata.get("completion_included") is True,
            "Sideworld journey does not cover its whole qualified trace")
    require(metadata.get("physical_timing") == "NOT RUN",
            "Sideworld host recording must not claim physical timing")
    work = base / "journey-receipts"
    manifest = json_document(work / "MANIFEST.json")
    require(manifest.get("source_commit") == source["commit"] and manifest.get("source_tree") == source["tree"] and
            manifest.get("physical_timing") == "NOT RUN", "Sideworld native recorder receipt source differs")
    binary = manifest.get("recorder_binary")
    require(isinstance(binary, dict) and binary.get("build_file") == "capture-journey-native" and
            binary.get("sha256") == metadata["recorder_binary_sha256"] and
            binary.get("role") == metadata["recorder_binary_role"],
            "Sideworld recorder identity differs between its receipts")
    native_files = manifest.get("files")
    required_native = {"journey-receipts/compile.log"}
    required_native.update(f"journey-receipts/scene-{number}-{suffix}" for number in (3,7)
                           for suffix in ("native.json", "ffmpeg.log", "recorder.log"))
    actual_native = {path.relative_to(base).as_posix() for path in work.rglob("*")
                     if path.is_file() and path != work / "MANIFEST.json"}
    require(isinstance(native_files, dict) and required_native <= set(native_files) and
            set(native_files) == actual_native, "Sideworld native recorder evidence inventory differs")
    for name, detail in native_files.items():
        relative = safe_relative(name)
        require(relative.parts[0] == "journey-receipts", "Sideworld native receipt escapes its evidence directory")
        path = base.joinpath(*relative.parts)
        require("sideworld/" + name in outputs and isinstance(detail, dict) and
                type(detail.get("bytes")) is int and detail["bytes"] == path.stat().st_size and
                detail.get("sha256") == sha(path.read_bytes()), "Sideworld native recorder evidence changed: " + name)
    raw = json_document(work / f"scene-{scene}-native.json")
    require(raw and all(metadata.get(name) == value for name, value in raw.items()),
            "Sideworld normalized journey differs from the native recorder result")
    require(all(type(metadata.get(name)) in (int, float) and math.isfinite(metadata[name]) and
                0 <= metadata[name] <= 1e-5 for name in ("max_abs_x_error", "max_abs_y_error")),
            "Sideworld journey exceeded its per-tick trace agreement")
    final = metadata.get("final")
    require(isinstance(final, dict) and final.get("complete") is True and
            type(final.get("ticks")) is int and final["ticks"] == count and
            type(final.get("collected")) is int and final["collected"] == int(last["collected"]) and
            type(final.get("total")) is int and 0 < final["total"] == final["collected"],
            "Sideworld full journey lacks its completed final objectives")
    require(all(type(final.get(name)) in (int, float) and math.isfinite(final[name]) for name in ("x", "y", "z")) and
            abs(final["x"] - float(last["player_x"])) <= 1e-5 and
            abs(final["y"] - float(last["player_y"])) <= 1e-5 and abs(final["z"] + final["y"]) <= 1e-5,
            "Sideworld full-journey endpoint differs from its qualified trace")
    simulation_seconds, movie_seconds = count / 60, frames / 30
    for name, expected in (("simulation_duration_seconds", simulation_seconds),
                           ("nominal_recording_duration_seconds", movie_seconds)):
        value = metadata.get(name)
        require(type(value) in (int, float) and math.isfinite(value) and abs(value - expected) <= 1e-5,
                "Sideworld journey duration does not match its declared scope: " + name)
    probe = metadata.get("ffprobe")
    probe_fields = {"width": 320, "height": 240, "frames": frames,
                    "rate_num": 30, "rate_den": 1, "nominal_rate_num": 30, "nominal_rate_den": 1}
    require(isinstance(probe, dict) and
            all(type(probe.get(name)) is int and probe[name] == value for name, value in probe_fields.items()),
            "Sideworld encoded movie dimensions, frame count or cadence differ")
    duration = probe.get("duration_seconds")
    require(type(duration) in (int, float) and math.isfinite(duration) and abs(duration - movie_seconds) <= .01,
            "Sideworld encoded movie duration differs from complete frame coverage")
    movie = base / (stem + ".mp4")
    require(metadata.get("mp4_file") == movie.name and type(metadata.get("mp4_bytes")) is int and
            metadata["mp4_bytes"] > 0 and metadata["mp4_bytes"] == movie.stat().st_size and
            metadata.get("mp4_sha256") == sha(movie.read_bytes()),
            "Sideworld whole-journey MP4 identity differs")
    return {"scene": scene, "simulation_ticks": count, "recorded_frames": frames,
            "simulation_duration_seconds": simulation_seconds, "movie_duration_seconds": movie_seconds,
            "trace_sha256": metadata["trace_sha256"], "mp4_sha256": metadata["mp4_sha256"],
            "controller": metadata["controller"], "complete": True}

def verify_ray_setup_measurement(folder, source, inputs, binding, repo, prefix, no_git):
    """Independently bind frozen-source identity and recompute raw paired facts."""
    reference_commit="30e5e2ff0087b68e9b1b1d540323aeb16b867350"
    reference_tree="0245630c5d2376f417381ec41d49de0f5d12f5b5"
    reference_names={"cavern/cavern.cpp","cavern/cavern.hpp","common/contracts.hpp","common/progress.hpp"}
    candidate_names=reference_names|{"cavern/fixtures.hpp","cavern/compare_ray_setup.cpp","cavern/run_ray_setup_comparison.py",
                                     "vendor/visions/include/visions/compute.h"}
    name="evidence/ray-setup/build-receipt.json";path=folder/name;producer=json_document(path)
    require(isinstance(binding,dict) and binding.get("path")==name and
            binding.get("receipt_sha256")==sha(path.read_bytes()),"Cave comparison custody binding differs")
    require(producer.get("format")==1 and producer.get("target")=="cavern-ray-setup-comparison" and
            producer.get("result")=="PASS" and producer.get("dirty") is False,
            "Cave comparison is not a clean successful producer")
    require(binding.get("commit")==producer.get("commit")==source["commit"] and
            binding.get("tree")==producer.get("tree")==source["tree"],"Cave comparison source commit/tree differs")
    require(producer.get("physical_operations")==[] and producer.get("physical_fps")=="NOT MEASURED",
            "Cave comparison exceeds hosted timing scope")
    require(producer.get("geometry_recipe")=="retained-003","Cave comparison did not declare the fixed retained geometry")
    dependencies=producer.get("inputs")
    require(input_digest(dependencies)==producer.get("source_sha256") and set(dependencies)==candidate_names,
            "Cave comparison candidate input inventory differs")
    require(all(inputs.get(key)==value for key,value in dependencies.items()),"Cave comparison candidate blobs differ")
    original=producer.get("reference_inputs");input_digest(original)
    require(set(original)==reference_names and binding.get("reference_commit")==producer.get("reference_commit")==reference_commit and
            producer.get("reference_tree")==reference_tree,"Cave comparison frozen reference differs")
    if not no_git:
        require(git_text(repo,"rev-parse",reference_commit+"^{tree}").decode().strip()==reference_tree,"Cave reference tree is not the pinned Git object")
        for relative,digest in original.items():
            require(sha(git_text(repo,"cat-file","blob",reference_commit+":"+str(PurePosixPath(prefix)/safe_relative(relative))))==digest,
                    "Cave frozen reference blob differs: "+relative)
    outputs=producer.get("outputs")
    require(isinstance(outputs,dict) and {"trials.csv","summary.json","result.json","source-identity.json"}<=set(outputs),"Cave comparison raw results missing")
    actual={item.relative_to(path.parent).as_posix() for item in path.parent.rglob("*") if item.is_file()}
    require(actual==set(outputs)|{"build-receipt.json"},"Cave comparison output directory differs from its producer inventory")
    require(binding.get("verified_inputs")==len(dependencies) and binding.get("verified_outputs")==len(outputs),
            "Cave comparison custody counts differ")
    for relative,item in outputs.items():
        output=path.parent.joinpath(*safe_relative(relative).parts)
        expected=item.get("sha256") if isinstance(item,dict) else item
        require(HEX64.fullmatch(str(expected)) and output.is_file() and sha(output.read_bytes())==expected,
                "Cave comparison bound output differs: "+relative)
        if isinstance(item,dict):require(item.get("bytes")==output.stat().st_size,"Cave comparison output byte count differs")
    compute="vendor/visions/include/visions/compute.h"
    require(sha((path.parent/"candidate"/compute).read_bytes())==dependencies[compute],
            "Materialized cave compute contract differs from candidate source")
    identity=json_document(path.parent/"source-identity.json")
    require(identity.get("candidate_commit")==source["commit"] and identity.get("candidate_tree")==source["tree"] and
            identity.get("dirty") is False and identity.get("candidate_inputs")==dependencies and
            identity.get("reference_inputs")==original and identity.get("reference_commit")==reference_commit and
            identity.get("reference_tree")==reference_tree,"Cave materialized source identity differs")
    if not no_git:
        for variant,commit in (("reference",reference_commit),("candidate",source["commit"])):
            for relative in reference_names:
                original_text=git_text(repo,"cat-file","blob",commit+":"+str(PurePosixPath(prefix)/relative)).decode("utf-8")
                if relative.startswith("cavern/"):
                    renamed="namespace reference_tangents::cavern_reference {" if variant=="reference" else "namespace tangents::cavern_candidate {"
                    expected=original_text.replace("../common/","common/").replace("namespace tangents::cavern {",renamed)
                    materialized=path.parent/variant/Path(relative).name
                else:
                    expected=re.sub(r"\btangents\b","reference_tangents",original_text) if variant=="reference" else original_text
                    materialized=path.parent/variant/relative
                require(materialized.read_bytes()==expected.encode("utf-8"),"Cave compiled comparison materialization differs: "+variant+"/"+relative)
        comparator=git_text(repo,"cat-file","blob",source["commit"]+":"+str(PurePosixPath(prefix)/"cavern/compare_ray_setup.cpp"))
        fixture=git_text(repo,"cat-file","blob",source["commit"]+":"+str(PurePosixPath(prefix)/"cavern/fixtures.hpp")).replace(b"../common/",b"candidate/common/")
        require((path.parent/"compare.cpp").read_bytes()==comparator and (path.parent/"fixtures.hpp").read_bytes()==fixture,
                "Cave compiled comparator or ordinary-control fixture differs")
    return {"reference_commit":reference_commit,"reference_git_verified":not no_git,
            **verify_ray_setup_statistics(path.parent)}


def verify_ray_setup_statistics(base):
    """Raw-work oracle only; this alone never qualifies source identity/custody."""
    summary=json_document(base/"summary.json");result=json_document(base/"result.json")
    for report in (summary,result):
        require(report.get("result")=="PASS" and report.get("physical_fps")=="NOT MEASURED","Cave comparison result failed or claims physical timing")
    raw=base/"trials.csv";require(raw.stat().st_size<=4*1024*1024,"Cave comparison raw CSV exceeds its bounded population")
    with raw.open(newline="") as stream:
        reader=csv.DictReader(stream)
        columns={"frame","route","tick","alpha","x","y","z","heading","pitch","ray_steps","max_ray_steps","baab","reference_us","candidate_us","ratio"}
        require(set(reader.fieldnames or ())==columns,"Cave comparison raw column contract differs")
        rows=list(reader)
    require(1<=len(rows)<=20000,"Cave comparison lacks bounded paired samples")
    ratios=[];reference_times=[];candidate_times=[];routes={i:[] for i in range(4)}
    for index,row in enumerate(rows):
        require(set(row)==columns and all(value is not None for value in row.values()),"Cave comparison row is malformed")
        numbers={key:float(value) for key,value in row.items()}
        require(all(math.isfinite(value) for value in numbers.values()),"Cave comparison contains nonfinite measurements")
        require(numbers["frame"]==3*(index+1) and numbers["alpha"]==1 and numbers["route"] in routes,
                "Cave comparison pose/three-phase population differs")
        require(numbers["baab"]==((index+1)&1) and numbers["tick"]>=0 and numbers["tick"]==int(numbers["tick"]),
                "Cave comparison ABBA/BAAB or tick sequence differs")
        require(0<=numbers["ray_steps"]<=1843200 and 0<=numbers["max_ray_steps"]<=96,
                "Cave comparison ray work exceeds its hard bounds")
        reference=numbers["reference_us"];candidate=numbers["candidate_us"];ratio=numbers["ratio"]
        require(reference>0 and candidate>0 and ratio>0 and math.isclose(ratio,candidate/reference,rel_tol=1e-8,abs_tol=1e-9),
                "Cave comparison paired ratio differs from raw phase times")
        ratio=candidate/reference;numbers["ratio"]=ratio
        ratios.append(ratio);reference_times.append(reference);candidate_times.append(candidate);routes[int(numbers["route"])].append(numbers)
    require(all(routes.values()),"Cave comparison omitted a full route or stationary turning group")
    frames=len(rows)*3;ordinary_ticks=sum(int(max(row["tick"] for row in routes[group]))+(1 if group<2 else 4) for group in routes)
    facts={"matched_frames":frames,"compared_pixels":frames*76800,"ordinary_ticks":ordinary_ticks,
           "service_callbacks":frames*60,"reference_bytes":25932,"candidate_bytes":25932}
    for key,value in facts.items():
        require(result.get(key)==summary.get(key)==value,"Cave comparison matched-population summary differs: "+key)
    ordered=sorted(ratios);adverse=sum(value>1 for value in ratios)
    require(summary.get("paired_samples")==len(rows) and summary.get("adverse_samples")==adverse,
            "Cave comparison hid or miscounted paired/adverse samples")
    estimates={"median_candidate_over_reference":statistics.median(ratios),
               "p05_ratio":ordered[min(len(ordered)-1,int(len(ordered)*.05))],
               "p95_ratio":ordered[min(len(ordered)-1,int(len(ordered)*.95))],
               "median_reference_us":statistics.median(reference_times),"median_candidate_us":statistics.median(candidate_times)}
    for key,value in estimates.items():
        supplied=summary.get(key)
        require(isinstance(supplied,(float,int)) and math.isclose(supplied,value,rel_tol=1e-8,abs_tol=1e-6),
                "Cave comparison raw statistic differs: "+key)
    if "by_route" in summary:
        require(set(summary["by_route"])=={"0","1","2","3"},"Cave comparison group inventory differs")
        for group,population in routes.items():
            reported=summary["by_route"][str(group)]
            require(reported.get("samples")==len(population) and math.isclose(reported.get("median_ratio",-1),statistics.median(row["ratio"] for row in population),rel_tol=1e-8,abs_tol=1e-9),
                    "Cave comparison group summary differs")
    return {"paired_samples":len(rows),
            "matched_frames":frames,"compared_pixels":facts["compared_pixels"],"adverse_samples":adverse,
            "median_candidate_over_reference":estimates["median_candidate_over_reference"],"physical_fps":"NOT MEASURED"}


def verify_generated_media(root, source, repo, prefix, no_git, tree_paths):
    generated = source.get("generated")
    require(isinstance(generated, dict) and set(generated) == {"media"},
            "Browser package lacks its generated-media source binding")
    detail = generated["media"]; require(isinstance(detail, dict), "Invalid media binding")
    folder = root / "media"; receipt_path = folder / "build-receipt.json"
    receipt = json_document(receipt_path)
    inputs = detail.get("inputs")
    require(input_digest(inputs) == detail.get("source_sha256"), "Media source aggregate mismatch")
    require(sha(receipt_path.read_bytes()) == detail.get("build_receipt_sha256"), "Media receipt digest mismatch")
    require(receipt.get("format") == 1 and receipt.get("target") == "media" and
            receipt.get("physical_operations") == [] and type(receipt.get("dirty")) is bool,
            "Invalid media producer scope")
    require(receipt.get("inputs") == inputs and receipt.get("source_sha256") == detail["source_sha256"],
            "Media receipt/source input mismatch")
    require(receipt.get("commit") == detail.get("build_commit") == source["commit"] and
            receipt.get("tree") == detail.get("build_tree") == source["tree"],
            "Media producer is not the exact packaged source")
    if not no_git:
        require(media_inputs_from_tree(tree_paths) == set(inputs), "Media producer dependency inventory differs")
        for name, digest in inputs.items():
            raw = git_text(repo, "cat-file", "blob", source["commit"] + ":" + str(PurePosixPath(prefix) / safe_relative(name)))
            require(sha(raw) == digest, "Media input differs from actual committed source: " + name)
    outputs = receipt.get("outputs")
    require(isinstance(outputs, dict) and outputs, "Media output inventory missing")
    required = {"index.html", "atlas/native-atlas.png", "replays/INDEX.json",
                "evidence/native-build-receipt.json", "flight/receipt.json", "sideworld/receipt.json",
                "mesa/mesa-1.mp4", "mesa/mesa-3.mp4", "cave/research-receipt.json",
                "frontiers/sideworld-0/complete-journey.mp4", "frontiers/sideworld-1/complete-journey.mp4",
                "frontiers/cavern-0/complete-journey.mp4", "frontiers/cavern-1/complete-journey.mp4", "frontiers/cavern-2/complete-journey.mp4",
                "evidence/ray-setup/build-receipt.json", "evidence/ray-setup/trials.csv",
                "evidence/ray-setup/summary.json", "evidence/ray-setup/result.json"}
    required.update(f"flight/aviator-{scene}-keys.mp4" for scene in range(3,8))
    required.update(f"sideworld/scene-{scene}-journey.{extension}" for scene in (3,7) for extension in ("mp4","json"))
    require(required <= set(outputs), "Missing complete campaigns, research, atlas or replay evidence")
    actual = {p.relative_to(folder).as_posix() for p in folder.rglob("*") if p.is_file()}
    require(actual == set(outputs) | {"build-receipt.json"}, "Generated media has missing/unbound files")
    for name, digest in outputs.items():
        path = folder.joinpath(*safe_relative(name).parts)
        require(HEX64.fullmatch(str(digest)) and path.is_file() and sha(path.read_bytes()) == digest,
                "Generated evidence changed after production: " + name)
    native_path = folder / "evidence/native-build-receipt.json"
    native = json_document(native_path)
    dependency = receipt.get("dependency", {})
    require(native.get("target") == "host" and native.get("commit") == source["commit"] and
            native.get("tree") == source["tree"] and native.get("physical_operations") == [] and
            dependency.get("receipt_sha256") == sha(native_path.read_bytes()) and
            dependency.get("verified_outputs") == len(native.get("outputs", {})),
            "Generated evidence lacks an exact qualified native dependency")
    require(input_digest(native.get("inputs")) == native.get("source_sha256"), "Native dependency aggregate mismatch")
    require(all(inputs.get(name) == digest for name, digest in native["inputs"].items()),
            "Native and media producer source dependencies differ")
    measurements=receipt.get("benchmark_dependencies")
    require(isinstance(measurements,dict) and set(measurements)=={"phases","sideworld","mesa"},
            "Generated media lacks its measurement dependency bindings")
    specs=(("phases","evidence/benchmarks/receipt.json","commit","source_sha256"),
           ("sideworld","evidence/benchmarks/sideworld-coverage/comparison.json","git_head","source_sha256"),
           ("mesa","evidence/mesa-cache/benchmark.json","commit",None))
    for label,name,commit_key,source_key in specs:
        binding=measurements[label];producer_path=folder/name;producer=json_document(producer_path)
        require(binding.get("path")==name and binding.get("receipt_sha256")==sha(producer_path.read_bytes()) and
                binding.get("commit")==producer.get(commit_key)==source["commit"] and
                binding.get("tree")==producer.get("tree")==source["tree"],
                "Stale or unbound benchmark producer: "+label)
        require(producer.get("status" if label=="sideworld" else "result")=="PASS" and
                producer.get("sources_unchanged") is True and producer.get("physical_operations")==[],
                "Unqualified benchmark producer scope: "+label)
        dependencies=producer.get(source_key) if source_key else producer.get("source_inputs",{}).get("after")
        if label=="phases":require("tools/benchmark_interleaved.cpp" in (dependencies or {}),"Phase producer omitted compiled benchmark source")
        input_digest(dependencies)
        require(all(inputs.get(key)==value for key,value in dependencies.items()),
                "Benchmark producer inputs differ from packaged source: "+label)
        if label=="mesa":
            require(producer.get("runner_sha256")==inputs["isometric/run_cache_benchmark.py"],"Mesa runner source differs")
        generated_outputs=producer.get("outputs")
        require(isinstance(generated_outputs,dict) and generated_outputs and
                binding.get("verified_inputs")==len(dependencies) and
                binding.get("verified_outputs")==len(generated_outputs),"Incomplete benchmark output binding")
        for relative,item in generated_outputs.items():
            parsed=safe_relative(relative)
            target=producer_path.parent.joinpath(*parsed.parts)
            # The media builder selects every raw measurement/report/log/patch.
            # Native binaries and reconstructed .cpp/.hpp comparator sources
            # remain in the native artifact and may be absent from the browser ZIP.
            if parsed.suffix in (".json",".csv",".md",".log",".patch"):
                require(target.is_file(),"Missing required packaged measurement: "+label+"/"+relative)
            if target.is_file():
                require(item.get("sha256")==sha(target.read_bytes()) and item.get("bytes")==target.stat().st_size,
                        "Packaged measurement differs from its producer: "+label+"/"+relative)
    # Independent record-length and movie/frame checks for all new complete
    # journeys. The native tests separately prove both underlying route cards.
    frontier_journeys=[]
    for app in ("sideworld","cavern"):
        for variant in ((0,1,2) if app=="cavern" else (0,1)):
            case=folder/"frontiers"/(app+"-"+str(variant));journey=json_document(case/"journey.json")
            with (case/"ordinary-keys.csv").open(newline="") as stream:keys=list(csv.DictReader(stream))
            frames=[json.loads(line) for line in (case/"frames.jsonl").read_text().splitlines()]
            video=json_document(case/"complete-journey.video.json")["stream"]["streams"][0]
            require(journey.get("status")=="PASS" and journey.get("app")==app and journey.get("variant")==variant and journey.get("complete") is True and journey.get("physical_operations")==[],"Frontier journey did not complete")
            require(len(keys)==journey.get("ticks") and int(keys[-1]["complete"])==1 and int(keys[-1]["tick"])+1==len(keys),"Frontier full input trace differs")
            require(len(frames)==journey.get("frames")==int(video["nb_frames"]) and frames[-1]["complete"] is True and frames[-1]["tick"]==len(keys),"Frontier movie does not cover its complete journey")
            require(all(row["frame"]==i for i,row in enumerate(frames)) and all(frames[i]["tick"]<frames[i+1]["tick"] for i in range(len(frames)-1)),"Frontier frame ordering differs")
            if not journey.get("ordinary_look_pans"):
                name=("tideworks-lower-return" if variant else "tideworks-bridge-return") if app=="sideworld" else ("cavern-crown-return" if variant==2 else "cavern-lower-first")
                native_case="sideworld-test_frontier-captures" if app=="sideworld" else "cavern-test_cavern-captures"
                with (folder/"evidence"/native_case/(name+"-keys.csv")).open(newline="") as stream:qualified=list(csv.DictReader(stream))
                require(len(qualified)==len(keys) and all(all(float(a[k])==float(b[k]) for k in ("x","y","throttle","held","pressed","player_x","player_y","complete")) for a,b in zip(keys,qualified)),"Frontier movie differs from qualified ordinary-input route")
            frontier_journeys.append({"app":app,"variant":variant,"ticks":len(keys),"frames":len(frames),"complete":True})
    target=folder/"evidence/cavern-target";target_receipt=json_document(target/"receipt.json")
    require(target_receipt.get("status")=="PASS" and target_receipt.get("commit")==source["commit"] and target_receipt.get("tree")==source["tree"] and target_receipt.get("physical_operations")==[],"Cave target-object source identity differs")
    require(all(inputs.get(name)==digest for name,digest in target_receipt.get("inputs",{}).items()),"Cave target-object inputs differ")
    for name,item in target_receipt["outputs"].items():require(sha((target/safe_relative(name)).read_bytes())==item["sha256"],"Cave target-object output differs")
    descriptor=struct.unpack("<6I",(target/"descriptor.bin").read_bytes())
    require(descriptor==(25932,26020,6144,19200,64,0x003ca7e0),"Actual cave target size descriptor differs")
    stripe=folder/"evidence/stripe-comparison";comparison=json_document(stripe/"report.json")
    require(comparison.get("status")=="PASS" and comparison.get("candidate_commit")==source["commit"] and comparison.get("physical_timing") is False and comparison.get("raw_csv_sha256")==sha((stripe/"abba.csv").read_bytes()),"Aviator comparator source/raw identity differs")
    require(all(inputs.get(name.removeprefix("candidate/"))==digest for name,digest in comparison["source_inputs"].items() if name.startswith("candidate/")),"Aviator comparator candidate inputs differ")
    compat_root=folder/"evidence/crown-compatibility";compat=json_document(compat_root/"receipt.json")
    require(compat.get("result")=="PASS" and compat.get("dirty") is False and compat.get("candidate_commit")==source["commit"] and compat.get("candidate_tree")==source["tree"],"Crown compatibility candidate differs")
    require(compat.get("reference_commit")=="e4c1ebc0b7634cd96e2f226e806f2dc767860263" and compat.get("reference_tree")=="c1f546898f2745ec9e615a10b43dba925af2cd94","Crown historical producer differs")
    require(compat.get("runner_sha256")==inputs.get("tools/test_crown_compatibility.py") and compat.get("driver_sha256")==sha((compat_root/"driver.cpp").read_bytes()),"Crown compatibility producer input differs")
    prior=(compat_root/"final003-journals.bin").read_bytes()
    require(len(prior)%64==0 and 50<=len(prior)//64<=256 and sha(prior)==compat.get("journals_sha256"),"Crown genuine prior journal population differs")
    require(all(inputs.get(name)==digest for name,digest in compat.get("candidate_inputs",{}).items()) and len(compat.get("candidate_inputs",{}))==9,"Crown current source inventory differs")
    require(compat.get("physical_operations")==[] and compat["results"]["reference"]==compat["results"]["candidate"] and compat["results"]["candidate"].get("result")=="PASS" and compat["results"]["candidate"].get("records")==len(prior)//64,"Crown compatibility results differ")
    if not no_git:
        for name,digest in compat["reference_inputs"].items():
            require(sha(git_text(repo,"cat-file","blob",compat["reference_commit"]+":"+str(PurePosixPath(prefix)/safe_relative(name))))==digest,"Crown genuine prior producer source differs")
    ray_report=verify_ray_setup_measurement(folder,source,inputs,receipt.get("ray_setup_dependency"),repo,prefix,no_git)
    sideworld_journeys = [verify_sideworld_journey(folder, outputs, source, inputs, scene) for scene in (3,7)]
    index = json_document(folder / "replays/INDEX.json", object_required=False)
    require(isinstance(index, list) and len(index) >= 40, "Replay inventory is incomplete")
    for item in index:
        relative = safe_relative(item.get("file"))
        require(relative.parts[0] == "replays" and str(relative) in outputs, "Unbound replay index entry")
        replay = json_document(folder.joinpath(*relative.parts))
        require(replay.get("format") == "CYD-VOXEL-EXPEDITIONS-002-INPUT" and replay.get("version") == 1 and
                type(replay.get("ticks")) is int and 1 <= replay["ticks"] <= 216000 and
                isinstance(replay.get("events"), list) and len(replay["events"]) <= 50000,
                "Invalid bounded ordinary-input replay")
    bound = {"media/" + name for name in outputs} | {"media/build-receipt.json"}
    return bound, {"source_exact": not no_git, "inputs": len(inputs), "outputs": len(outputs),
                   "replays": len(index), "native_dependency_bound": True,
                   "full_sideworld_journeys": sideworld_journeys, "frontier_journeys": frontier_journeys,
                   "cave_target_objects": list(descriptor[:-1]), "cave_ray_setup_comparison":ray_report,
                   "genuine_final003_journals":len(prior)//64}


def verify_source(root, manifest, repo, prefix, no_git):
    source_path = root / "SOURCE.json"
    source = json_document(source_path)
    require(type(source.get("format")) is int and source["format"] == 1, "Unsupported SOURCE format")
    repository = str(source.get("repository", "")).removesuffix(".git").rstrip("/")
    require(repository in ("techrote/CYD-WANDERER", "https://github.com/techrote/CYD-WANDERER"), "Unexpected SOURCE repository")
    for field in ("commit", "tree", "base"):
        require(HEX40.fullmatch(str(source.get(field, ""))), f"Missing/invalid SOURCE {field}")
    require(source.get("physical_operations") == [], "SOURCE must record no physical operations")
    require(isinstance(source.get("donors"), (list, dict)) and source["donors"], "SOURCE donor identities are missing")
    declaration = manifest.get("source")
    require(isinstance(declaration, dict), "Manifest SOURCE binding is missing")
    require(declaration.get("commit") == source["commit"] and declaration.get("tree") == source["tree"], "Manifest/source identity mismatch")
    require(declaration.get("source_file_sha256") == sha(source_path.read_bytes()), "SOURCE file digest mismatch")
    expected_targets = {"web"} if manifest["kind"] == "browser" else set(MODES)
    targets = source.get("targets")
    require(isinstance(targets, dict) and set(targets) == expected_targets, "SOURCE target set does not match package kind")
    source_checks, cached, tree_paths, bound_build_files = [], {}, [], set()
    if not no_git:
        require(repo is not None, "A repository is required for exact-source Git verification")
        actual_tree = git_text(repo, "rev-parse", "--verify", source["commit"] + "^{tree}").decode().strip()
        require(actual_tree == source["tree"], "SOURCE commit/tree relationship is false")
        ancestry = subprocess.run(["git", "-C", str(repo), "merge-base", "--is-ancestor", source["base"], source["commit"]], capture_output=True)
        require(ancestry.returncode == 0, "SOURCE base is not an available ancestor of the candidate")
        tree_files = git_text(repo, "ls-tree", "-r", "--name-only", "-z", source["commit"], "--", prefix)
        for raw_name in tree_files.split(b"\0"):
            if not raw_name: continue
            name = raw_name.decode("utf-8")
            require(name.startswith(prefix + "/"), "Git source inventory escapes selected prefix")
            tree_paths.append(name[len(prefix) + 1:])
    for target, detail in targets.items():
        require(isinstance(detail, dict), f"Bad SOURCE target: {target}")
        inputs = detail.get("inputs")
        require(input_digest(inputs) == detail.get("source_sha256"), f"SOURCE input aggregate mismatch: {target}")
        required_inputs = {"common/engine.cpp", "common/engine.hpp", "common/contracts.hpp", "common/input.hpp", "common/overlay.hpp", "tools/build.py"}
        for mode in MODES:
            required_inputs.update({f"{mode}/{mode}.cpp", f"{mode}/{mode}.hpp"})
        if target == "web":
            required_inputs.update({"platform/web.cpp", "web/index.html", "web/lab.js", "web/lab.css", "web/000PLAY.bat"})
        else:
            required_inputs.update({"platformio.ini", "platform/esp32/main.cpp", "platform/esp32/board.hpp", "common/resources.hpp", "tools/pio_receipt.py"})
        require(required_inputs <= set(inputs), f"Source binding omits required game/adapter inputs: {target}/{sorted(required_inputs-set(inputs))}")
        if not no_git:
            expected_inputs = production_inputs_from_tree(tree_paths, target)
            require(expected_inputs == set(inputs), f"Build receipt production-input inventory mismatch: {target}; missing={sorted(expected_inputs-set(inputs))}; extra={sorted(set(inputs)-expected_inputs)}")
        folder = root if target == "web" else root / "modes" / target
        receipt_path = folder / "build-receipt.json"
        receipt = json_document(receipt_path)
        require(sha(receipt_path.read_bytes()) == detail.get("build_receipt_sha256"), f"Build receipt digest mismatch: {target}")
        require(type(receipt.get("format")) is int and receipt["format"] == 1 and receipt.get("target") == ("web" if target == "web" else "firmware"), f"Build receipt target mismatch: {target}")
        require(receipt.get("physical_operations") == [], f"Build receipt claims physical operations: {target}")
        require(type(receipt.get("dirty")) is bool and isinstance(receipt.get("compiler"), str) and receipt["compiler"], f"Build/compiler provenance is incomplete: {target}")
        if target != "web":
            qualification = receipt.get("qualification")
            require(isinstance(qualification, dict) and qualification.get("environment") == "cyd-" + target and
                    qualification.get("cpu_hz") == 240000000 and qualification.get("lcd_spi_hz") == 40000000 and
                    qualification.get("flash_bytes") == FLASH_BYTES and qualification.get("psram_required") is False,
                    f"Firmware build receipt does not pin stock classic target: {target}")
        require(receipt.get("inputs") == inputs and receipt.get("source_sha256") == detail["source_sha256"], f"Build receipt/source input mismatch: {target}")
        require(receipt.get("commit") == detail.get("build_commit") == source["commit"] and receipt.get("tree") == detail.get("build_tree") == source["tree"], f"Build provenance is not the exact source commit/tree: {target}")
        for field in ("build_commit", "build_tree"):
            require(HEX40.fullmatch(str(detail.get(field, ""))), f"Bad {field} for {target}")
        outputs = receipt.get("outputs")
        require(isinstance(outputs, dict) and outputs, f"No build outputs recorded: {target}")
        required_outputs = {"index.html", "lab.js", "lab.css", "tangents.js", "000PLAY.bat"} if target == "web" else {"bootloader.bin", "partitions.bin", "firmware.bin", "firmware.elf", "firmware.map"}
        require(required_outputs <= set(outputs), f"Missing bound build outputs: {target}")
        for name, digest in outputs.items():
            relative = safe_relative(name)
            path = folder.joinpath(*relative.parts)
            require(path.is_file() and HEX64.fullmatch(str(digest)) and sha(path.read_bytes()) == digest, f"Build output mismatch: {target}/{name}")
            bound_build_files.add(name if target == 'web' else f'modes/{target}/{name}')
        bound_build_files.add('build-receipt.json' if target == 'web' else f'modes/{target}/build-receipt.json')
        if not no_git:
            build_tree = git_text(repo, "rev-parse", "--verify", detail["build_commit"] + "^{tree}").decode().strip()
            require(build_tree == detail["build_tree"], f"Build commit/tree mismatch: {target}")
            for name, digest in inputs.items():
                if name not in cached:
                    blob_path = str(PurePosixPath(prefix) / safe_relative(name))
                    cached[name] = sha(git_text(repo, "cat-file", "blob", source["commit"] + ":" + blob_path))
                require(cached[name] == digest, f"Packaged input does not match claimed Git commit: {name}")
        source_checks.append({"target": target, "inputs": len(inputs), "bound_outputs": len(outputs), "build_dirty": receipt.get("dirty"), "source_sha256": detail["source_sha256"]})
    generated_report = None
    if manifest["kind"] == "browser":
        generated_files, generated_report = verify_generated_media(root, source, repo, prefix, no_git, tree_paths)
        bound_build_files.update(generated_files)
    else:
        require(not source.get("generated"), "Firmware contains an unexpected generated-media binding")
    package_report = verify_package_sources(root, manifest, source, bound_build_files, repo, prefix, no_git, tree_paths)
    return source, {"git_verified": not no_git, "production_input_inventory_verified": not no_git, "targets": source_checks,
                    "package_sources": package_report, "generated_media": generated_report, "candidate_commit": source["commit"], "candidate_tree": source["tree"]}


class ResourceHTML(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True); self.resources = []; self.documentation_links = 0
        self.inline_scripts = []; self.in_script = False
    def handle_starttag(self, tag, attributes):
        attrs = dict(attributes)
        for key, value in attrs.items():
            if key.startswith("on") and value: self.inline_scripts.append(value)
        if tag == "script" and not attrs.get("src"): self.in_script = True
        if tag == "a":
            if urlsplit(attrs.get("href", "")).scheme in ("http", "https"): self.documentation_links += 1
            return
        if tag == "base": require(not attrs.get("href"), "HTML base URL changes offline resource resolution")
        for key in ({"script": ["src"], "link": ["href"], "img": ["src"], "iframe": ["src"],
                     "source": ["src"], "audio": ["src"], "video": ["src", "poster"], "object": ["data"], "embed": ["src"],
                     "input": ["src"], "image": ["href", "xlink:href"], "use": ["href", "xlink:href"]}.get(tag, [])):
            if attrs.get(key): self.resources.append(attrs[key])
        if attrs.get("srcset"):
            self.resources += [part.strip().split()[0] for part in attrs["srcset"].split(",") if part.strip()]
    def handle_endtag(self, tag):
        if tag == "script": self.in_script = False
    def handle_data(self, data):
        if self.in_script: self.inline_scripts.append(data)


def check_application_js(root, owner, text):
    require(not re.search(r"\b(?:fetch|XMLHttpRequest|WebSocket|EventSource|WebTransport|importScripts)\s*\(|serviceWorker\s*\.\s*register\s*\(", text), f"Unexpected runtime networking primitive: {owner}")
    calls = re.findall(r"\b(?:import|Worker)\s*\(([^)]*)\)", text)
    for argument in calls:
        match = re.match(r"\s*['\"]([^'\"]+)['\"]", argument)
        require(match is not None, f"Computed/unresolved runtime dependency: {owner}")
        check_resource(root, owner, match[1])
    for dependency in re.findall(r"\b(?:import\s+(?:[^;\n]*?\s+from\s*)?|export\s+[^;\n]*?\s+from\s*)['\"]([^'\"]+)['\"]", text):
        check_resource(root, owner, dependency)


def check_resource(root, owner, value):
    value = value.strip()
    if not value or value.startswith(("data:", "#")): return
    parsed = urlsplit(value)
    require(not parsed.scheme and not parsed.netloc and not parsed.path.startswith("/"), f"External/absolute runtime resource in {owner}: {value}")
    relative = unquote(parsed.path)
    require("\\" not in relative and "\x00" not in relative, f"Unsafe resource URL in {owner}")
    path = (root / owner).parent.joinpath(relative).resolve()
    require(path.is_relative_to(root.resolve()) and path.is_file(), f"Missing/outside runtime resource in {owner}: {value}")


def leb(data, position, end):
    value = 0
    for index in range(5):
        require(position < end, "Truncated WASM LEB integer")
        byte = data[position]; position += 1; value |= (byte & 127) << (7 * index)
        if not byte & 128:
            require(value <= 0xffffffff, "Overflowing WASM LEB integer"); return value, position
    raise VerificationError("Overlong WASM LEB integer")


def wasm_string(data, position, end):
    size, position = leb(data, position, end)
    require(position + size <= end, "Truncated WASM string")
    try: value = data[position:position + size].decode("utf-8")
    except UnicodeError as error: raise VerificationError("Invalid WASM UTF-8") from error
    return value, position + size


def inspect_wasm(data):
    require(data[:8] == b"\0asm\x01\0\0\0", "Embedded payload is not WASM version 1")
    position, sections, exports, function_count, code_count = 8, {}, [], None, None
    memories = []
    while position < len(data):
        identifier = data[position]; position += 1
        size, position = leb(data, position, len(data)); end = position + size
        require(end <= len(data) and identifier <= 13, "Invalid WASM section bounds/type")
        require(identifier == 0 or identifier not in sections, "Duplicate WASM core section")
        if identifier: sections[identifier] = size
        cursor = position
        if identifier == 3: function_count, cursor = leb(data, cursor, end)
        if identifier == 5:
            count, cursor = leb(data, cursor, end)
            for _ in range(count):
                flags, cursor = leb(data, cursor, end); minimum, cursor = leb(data, cursor, end)
                require(flags in (0, 1, 3), "Unexpected WASM memory type")
                maximum = None
                if flags & 1: maximum, cursor = leb(data, cursor, end)
                require(0 < minimum <= 8192 and (maximum is None or minimum <= maximum <= 65536), "Invalid WASM memory limits")
                memories.append({"initial_pages": minimum, "maximum_pages": maximum, "shared": bool(flags & 2)})
            require(cursor == end, "Trailing WASM memory-section bytes")
        if identifier == 7:
            count, cursor = leb(data, cursor, end)
            for _ in range(count):
                name, cursor = wasm_string(data, cursor, end)
                require(cursor < end, "Truncated WASM export")
                kind = data[cursor]; cursor += 1; index, cursor = leb(data, cursor, end)
                require(kind <= 4, "Unknown WASM export kind")
                exports.append((name, kind, index))
            require(cursor == end and len({item[0] for item in exports}) == len(exports), "Malformed/duplicate WASM exports")
        if identifier == 10:
            code_count, cursor = leb(data, cursor, end)
            for _ in range(code_count):
                length, cursor = leb(data, cursor, end); cursor += length
                require(cursor <= end, "WASM code body overruns section")
            require(cursor == end, "Trailing WASM code-section bytes")
        position = end
    require(function_count and function_count == code_count, "WASM function/code count mismatch")
    require(sum(kind == 0 for _, kind, _ in exports) >= 10 and any(kind == 2 for _, kind, _ in exports), "WASM lacks evaluator exports/memory")
    require(len(memories) == 1, "Expected one defined WASM memory")
    return {"bytes": len(data), "sha256": sha(data), "function_count": function_count, "export_count": len(exports), "memory": memories[0]}


def verify_browser(root):
    required = {"index.html", "lab.js", "lab.css", "tangents.js", "cavern.html", "cavern-ui.js", "cavern.js", "START-HERE.md", "START-HERE.html", "000PLAY.bat", "build-receipt.json", "SOURCE.json"}
    for name in required: require((root / name).is_file() and (root / name).stat().st_size > 0, f"Missing browser file: {name}")
    resource_count = documentation_links = 0
    for path in root.rglob("*"):
        if not path.is_file(): continue
        owner = path.relative_to(root).as_posix()
        if path.suffix.lower() == ".html":
            parser = ResourceHTML(); parser.feed(path.read_text(encoding="utf-8")); documentation_links += parser.documentation_links
            for value in parser.resources: check_resource(root, owner, value); resource_count += 1
            for script in parser.inline_scripts: check_application_js(root, owner, script)
        if path.suffix.lower() in (".html", ".css"):
            text = path.read_text(encoding="utf-8")
            for value in re.findall(r"url\(\s*['\"]?([^)'\"]+)", text, re.I): check_resource(root, owner, value); resource_count += 1
            for value in re.findall(r"@import\s+['\"]([^'\"]+)", text, re.I): check_resource(root, owner, value); resource_count += 1
        if path.suffix.lower() == ".js" and path.name not in ("tangents.js","cavern.js"):
            text = path.read_text(encoding="utf-8")
            check_application_js(root, owner, text)
    modules={}
    for module_name,entries in (("tangents.js",("lab_init","lab_frame","lab_pointer","lab_status","lab_advance")),("cavern.js",("cave_reset","cave_frame","cave_pointer","cave_status","cave_advance"))):
        module = (root / module_name).read_text(encoding="utf-8")
        require(len(module) <= 32 * 1024 * 1024, "Oversized embedded module")
        payloads = re.findall(r"data:application/(?:octet-stream|wasm);base64,([A-Za-z0-9+/=]{16,})", module)
        require(len(payloads) == 1, "Expected exactly one embedded WASM payload")
        try: wasm = base64.b64decode(payloads[0], validate=True)
        except binascii.Error as error: raise VerificationError("Corrupt embedded WASM base64") from error
        require(re.search(r"function\s+findWasmBinary\(\)\s*\{\s*var\s+\w+\s*=\s*['\"]data:application/(?:octet-stream|wasm);base64,", module), "Default WASM selection is not the embedded payload")
        require(re.search(r"function\s+getWasmBinary\(\w+\)\s*\{\s*return\s+getBinarySync\(\w+\)\s*;?\s*\}", module), "Default WASM path may use an external asynchronous fetch")
        require("tryParseAsDataURI(file)" in module and "findWasmBinary()" in module, "Embedded binary decoder/default path missing")
        require(not re.search(r"['\"][^'\"]*\.wasm(?:[?#][^'\"]*)?['\"]", module), "External WASM filename remains in generated module")
        for entry in entries:
            require(entry in module, f"Evaluator C++ export missing: {entry}")
        modules[module_name]=inspect_wasm(wasm)
    launcher = (root / "000PLAY.bat").read_text(encoding="utf-8-sig").lower()
    require("%~dp0" in launcher and "index.html" in launcher and not re.search(r"https?://|localhost|127\.0\.0\.1", launcher), "Launcher does not open its local offline entry")
    return {"required_files": len(required), "local_runtime_resources_checked": resource_count,
            "documentation_links_allowed": documentation_links, "embedded_wasm": modules["tangents.js"],"cavern_embedded_wasm":modules["cavern.js"],
            "offline_static_path": "PASS; real extracted browser execution is a separate gate"}


def inspect_image(data, label):
    require(len(data) >= 24 and data[0] == 0xe9 and 1 <= data[1] <= 16, f"Invalid ESP image header: {label}")
    require(data[2] == 2 and data[3] == 0x20, f"Image is not pinned DIO/40MHz/4MB: {label}")
    require(struct.unpack_from("<H", data, 12)[0] == 0, f"Image is not classic ESP32: {label}")
    require(data[8] == 0xee and data[9:12] == b"\0\0\0", f"Unexpected flash pin remap/drive settings: {label}")
    require(data[23] == 1, f"Missing appended ESP image digest: {label}")
    entry = struct.unpack_from("<I", data, 4)[0]
    position, checksum, segments = 24, 0xef, []
    ranges = [(0x3f400000, 0x3f800000), (0x3ff80000, 0x40000000), (0x40078000, 0x400c2000),
              (0x400d0000, 0x40400000), (0x50000000, 0x50002000)]
    for _ in range(data[1]):
        require(position + 8 <= len(data), f"Truncated segment header: {label}")
        address, length = struct.unpack_from("<II", data, position); position += 8
        require(length <= FLASH_BYTES and length % 4 == 0 and position + length <= len(data), f"Invalid segment size: {label}")
        content = data[position:position + length]
        if address == 0:
            require(length <= 65536 and not any(content), f"Invalid ESP padding segment: {label}")
        else:
            require(any(low <= address and address + length <= high for low, high in ranges), f"Segment outside classic ESP32 memory: {label}")
            require(all(address + length <= item["address"] or item["address"] + item["bytes"] <= address for item in segments if item["address"]), f"Overlapping image segments: {label}")
        for byte in content: checksum ^= byte
        segments.append({"address": address, "bytes": length}); position += length
    checksum_at = ((position + 1 + 15) // 16) * 16 - 1
    require(checksum_at + 33 == len(data), f"Unexpected image tail/signature/padding length: {label}")
    require(all(byte in (0, 255) for byte in data[position:checksum_at]), f"Invalid checksum padding: {label}")
    require(data[checksum_at] == checksum, f"ESP XOR checksum mismatch: {label}")
    require(data[checksum_at + 1:] == hashlib.sha256(data[:checksum_at + 1]).digest(), f"ESP appended SHA256 mismatch: {label}")
    require(any(item["address"] <= entry < item["address"] + item["bytes"] and 0x40000000 <= entry < 0x50000000 for item in segments), f"Entry point is not in an executable loaded segment: {label}")
    return {"bytes": len(data), "sha256": sha(data), "chip_id": 0, "flash_mode": "dio", "flash_mhz": 40, "flash_bytes": FLASH_BYTES, "entry": entry, "segments": segments, "checksums": "PASS"}


def inspect_partitions(data):
    require(32 <= len(data) <= 4096 and len(data) % 32 == 0, "Invalid partition table size")
    entries, prefix, checked_md5, terminated = [], bytearray(), False, False
    for offset in range(0, len(data), 32):
        chunk = data[offset:offset + 32]
        if chunk == b"\xff" * 32:
            require(all(byte == 255 for byte in data[offset:]), "Partition data after end marker")
            terminated = True; break
        if chunk[:2] == b"\xeb\xeb":
            require(not checked_md5 and chunk[:16] == b"\xeb\xeb" + b"\xff" * 14, "Invalid partition MD5 record")
            require(chunk[16:] == hashlib.md5(prefix).digest(), "Partition MD5 mismatch")
            checked_md5 = True; continue
        require(not checked_md5 and chunk[:2] == b"\xaa\x50", "Invalid partition entry magic/order")
        _, kind, subtype, start, size, raw_name, flags = struct.unpack("<HBBII16sI", chunk)
        name = raw_name.split(b"\0", 1)[0].decode("ascii")
        require(name and all(entry["name"] != name for entry in entries), "Duplicate/empty partition name")
        require(size > 0 and start >= 0x9000 and start + size <= FLASH_BYTES and start % 4096 == 0, "Partition exceeds/alignment conflicts with 4MB flash")
        require(kind != 0 or start % 65536 == 0, "Application partition is not 64KiB aligned")
        require(flags == 0, "Unexpected encrypted partition flags in stock build")
        require(all(start + size <= item["offset"] or item["offset"] + item["bytes"] <= start for item in entries), "Overlapping partitions")
        entries.append({"name": name, "type": kind, "subtype": subtype, "offset": start, "bytes": size}); prefix.extend(chunk)
    require(entries and checked_md5 and terminated, "Partition table lacks entries, MD5, or terminator")
    return entries


def inspect_elf(data, mode, map_data):
    require(len(data) >= 52 and data[:7] == b"\x7fELF\x01\x01\x01", "Not a 32-bit little-endian ELF")
    require(struct.unpack_from("<HH", data, 16) == (2, 94), "ELF is not an executable Xtensa image")
    shoff = struct.unpack_from("<I", data, 32)[0]
    shentsize, shnum, names_index = struct.unpack_from("<HHH", data, 46)
    require(shentsize == 40 and shnum > 0 and names_index < shnum and shoff + shnum * 40 <= len(data), "Invalid ELF section table")
    headers = [struct.unpack_from("<10I", data, shoff + index * 40) for index in range(shnum)]
    names_header = headers[names_index]; start, length = names_header[4], names_header[5]
    require(start + length <= len(data), "ELF section-name strings overrun file")
    names = data[start:start + length]; sections = {}; section_names = []
    for item in headers:
        require(item[0] < len(names), "Bad ELF section-name index")
        end = names.find(b"\0", item[0]); require(end >= 0, "Unterminated ELF section name")
        name = names[item[0]:end].decode("ascii")
        section_names.append(name)
        if item[1] != 8: require(item[4] + item[5] <= len(data), "ELF section overruns file")
        sections[name] = {"bytes": item[5], "address": item[3], "type": item[1], "flags": item[2]}
    for target, marker in MARKERS.items():
        require((marker in data) == (target == mode), f"ELF contains wrong/missing tangent class: {mode}/{target}")
        require((marker in map_data) == (target == mode), f"Map contains wrong/missing tangent class: {mode}/{target}")
    require(b"Memory Configuration" in map_data and b"Linker script and memory map" in map_data, "Firmware map lacks linker structure")
    descriptor = None
    fields = ("magic", "version", "mode", "engine_bytes", "mode_storage_bytes", "dma_strip_bytes",
              "dma_strip_count", "worker_stack_bytes", "loop_stack_bytes", "touch_queue_bytes")
    for header in headers:
        if header[1] != 2: continue
        require(header[9] == 16 and header[5] % 16 == 0 and header[6] < len(headers), "Invalid ELF symbol-table structure")
        strings_header = headers[header[6]]
        strings = data[strings_header[4]:strings_header[4] + strings_header[5]]
        for position in range(header[4], header[4] + header[5], 16):
            name_index, address, size, _, _, section_index = struct.unpack_from("<IIIBBH", data, position)
            require(name_index < len(strings), "ELF symbol name outside string table")
            end = strings.find(b"\0", name_index); require(end >= 0, "Unterminated ELF symbol name")
            if strings[name_index:end] != b"tangent_resource_descriptor": continue
            require(descriptor is None and section_index < len(headers), "Duplicate/invalid resource descriptor symbol")
            owner = headers[section_index]
            require(section_names[section_index] == ".flash.rodata" and size == 40 and
                    0x3f400000 <= address <= 0x3f800000 - size, "Resource descriptor is not a 40-byte mapped-flash object")
            within = address - owner[3]
            require(within >= 0 and within + size <= owner[5], "Resource descriptor escapes its owning section")
            descriptor = dict(zip(fields, struct.unpack_from("<10I", data, owner[4] + within)))
            descriptor.update(elf_section=section_names[section_index], elf_section_flags=owner[2], address=address)
    require(descriptor is not None, "ELF lacks compiler-emitted resource descriptor")
    require(descriptor["magic"] == 0x54474e31 and descriptor["version"] == 1 and descriptor["mode"] == MODES.index(mode), "Resource descriptor schema/mode mismatch")
    require(descriptor["dma_strip_bytes"] == 5120 and descriptor["dma_strip_count"] == 2, "Unexpected unbounded/changed DMA strip allocation")
    require(0 < descriptor["mode_storage_bytes"] <= descriptor["engine_bytes"] and descriptor["worker_stack_bytes"] > 0 and descriptor["loop_stack_bytes"] > 0, "Invalid compiler resource sizes")
    allocated = {name: item["bytes"] for name, item in sections.items() if item["flags"] & 2}
    static_dram = sum(allocated.get(name, 0) for name in (".dram0.data", ".dram0.bss", ".noinit"))
    dma = descriptor["dma_strip_bytes"] * descriptor["dma_strip_count"]
    resource_facts = {"compiler_sizeof": descriptor, "allocated_sections": allocated,
                      "static_dram_bytes": static_dram,
                      "iram_sections_bytes": sum(size for name, size in allocated.items() if name.startswith(".iram")),
                      "startup_game_allocations_bytes": descriptor["engine_bytes"] + dma,
                      "explicit_game_dma_and_task_stack_payload_bytes": descriptor["engine_bytes"] + dma + descriptor["worker_stack_bytes"] + descriptor["loop_stack_bytes"]}
    return {"machine": "Xtensa", "class_bits": 32, "bytes": len(data), "sha256": sha(data),
            "sections": {name: value for name, value in sections.items() if name.startswith((".dram", ".iram", ".flash", ".rtc"))},
            "resource_facts": resource_facts}


def verify_firmware(root, source):
    for name in ("flash_verified.py", "FLASH-GUIDE.md", "PHYSICAL-EVALUATION.md", "SOURCE.json"):
        require((root / name).is_file() and (root / name).stat().st_size > 0, f"Missing firmware root file: {name}")
    ast.parse((root / "flash_verified.py").read_text(encoding="utf-8"), filename="flash_verified.py")
    extra = source.get("extra_artifacts", {}).get("framework_boot_app0", {})
    require(extra.get("sha256") == BOOT_APP0_SHA256 and extra.get("bytes") == 8192 and extra.get("framework") == FRAMEWORK and extra.get("source_path") == "tools/partitions/boot_app0.bin", "Framework OTA-data provenance does not match pinned artifact")
    modes = {}
    for mode in MODES:
        directory = root / "modes" / mode
        required = ("bootloader.bin", "partitions.bin", "boot_app0.bin", "firmware.bin", "firmware.elf", "firmware.map", "build-receipt.json", "resources.json", "flash-layout.json")
        for name in required: require((directory / name).is_file(), f"Missing firmware artifact: {mode}/{name}")
        layout_doc = json_document(directory / "flash-layout.json")
        require(type(layout_doc.get("format")) is int and layout_doc["format"] == 1 and
                layout_doc.get("chip") == "esp32" and layout_doc.get("flash_size_bytes") == FLASH_BYTES and
                layout_doc.get("flash_mode") == "dio" and layout_doc.get("flash_frequency_hz") == 40000000,
                "Flash-layout target metadata differs from stock: " + mode)
        layout = layout_doc.get("images")
        require(isinstance(layout, list) and len(layout) == 4, f"Expected four explicit flash-layout images: {mode}")
        expected = {0x1000: "bootloader.bin", 0x8000: "partitions.bin", 0xe000: "boot_app0.bin", 0x10000: "firmware.bin"}
        actual, ranges = {}, []
        for image in layout:
            require(isinstance(image, dict), f"Bad flash layout image: {mode}")
            offset = image.get("offset"); offset = int(offset, 0) if isinstance(offset, str) else offset
            name = image.get("file"); require(type(offset) is int and isinstance(name, str), f"Bad flash offset/file: {mode}")
            require(offset not in actual and name in expected.values() and str(safe_relative(name)) == name, "Duplicate/unknown flash-layout member")
            size = (directory / name).stat().st_size; require(size > 0 and offset + size <= FLASH_BYTES, "Flash write exceeds physical capacity")
            require(all(offset + size <= low or high <= offset for low, high in ranges), "Overlapping flash writes")
            actual[offset] = name; ranges.append((offset, offset + size))
        require(actual == expected, f"Flash-layout offsets/files differ from stock: {mode}")
        boot = (directory / "bootloader.bin").read_bytes(); application = (directory / "firmware.bin").read_bytes()
        ota = (directory / "boot_app0.bin").read_bytes(); partitions = inspect_partitions((directory / "partitions.bin").read_bytes())
        require(len(boot) <= 0x7000, "Bootloader overlaps partition-table sector")
        require(len(ota) == 8192 and sha(ota) == BOOT_APP0_SHA256, "Copied framework OTA-data artifact mismatch")
        app_partition = [entry for entry in partitions if entry["type"] == 0 and entry["offset"] == 0x10000]
        ota_partition = [entry for entry in partitions if entry["type"] == 1 and entry["subtype"] == 0 and entry["offset"] == 0xe000]
        require(len(app_partition) == 1 and len(application) <= app_partition[0]["bytes"], "Application image does not fit the actual partition")
        require(len(ota_partition) == 1 and len(ota) <= ota_partition[0]["bytes"], "OTA initialization data does not fit its actual partition")
        elf = (directory / "firmware.elf").read_bytes()
        require(len(application) >= 208 and application[32:36] == b"\x32\x54\xcd\xab", "Application description is missing")
        require(application[0xb0:0xd0] == hashlib.sha256(elf).digest(), "Application image's embedded ELF digest does not match packaged ELF")
        elf_facts = inspect_elf(elf, mode, (directory / "firmware.map").read_bytes())
        resources = json_document(directory / "resources.json")
        require(type(resources.get("format")) is int and resources["format"] == 1 and resources.get("elf_sha256") == sha(elf) and
                resources.get("target") == "classic ESP32 / Xtensa ELF32", f"Resource receipt does not bind actual classic ELF: {mode}")
        for name, value in elf_facts["resource_facts"].items():
            require(resources.get(name) == value, f"Resource receipt disagrees with independently parsed ELF: {mode}/{name}")
        require(resources.get("physical_operations") == [] and str(resources.get("runtime_heap", "")).startswith("NOT MEASURED"), "Static resource receipt must not claim physical heap measurements")
        modes[mode] = {"bootloader": inspect_image(boot, mode + "/bootloader"), "application": inspect_image(application, mode + "/application"),
                       "partitions": partitions, "application_partition_free_bytes": app_partition[0]["bytes"] - len(application),
                       "elf": elf_facts, "resources": resources, "flash_layout": actual}
    return modes


def verify_package(path, args):
    archive_sha = sha(path.read_bytes())
    root, inventory, total = extract_fresh(path, args.extract_parent)
    manifest = check_manifest(root, inventory)
    require(any(name.startswith("licenses/") and value["bytes"] > 0 for name, value in inventory.items()), "Nonempty license notices are missing")
    source, source_report = verify_source(root, manifest, args.repo, args.source_prefix, args.no_git)
    details = verify_browser(root) if manifest["kind"] == "browser" else verify_firmware(root, source)
    extracted = {}
    for member in root.rglob("*"):
        require(not member.is_symlink(), "Extracted package contains a symbolic link")
        if member.is_file(): extracted[member.relative_to(root).as_posix()] = {"sha256": sha(member.read_bytes()), "bytes": member.stat().st_size}
    require(extracted == inventory, "Fresh extracted files changed or differ from the verified archive stream")
    return {"archive": str(path.resolve()), "sha256": archive_sha, "kind": manifest["kind"], "status": "PARTIAL" if args.no_git else "PASS",
            "extracted_root": str(root.resolve()), "files": len(inventory), "uncompressed_bytes": total,
            "zip_crc": "PASS", "exact_manifest_inventory": "PASS", "extracted_rehash": "PASS", "source": source_report, "details": details,
            "firmware_executed": False, "serial_access": False}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archives", nargs="+", type=Path)
    parser.add_argument("--repo", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--source-prefix", default="experiments/voxel-frontiers-003")
    parser.add_argument("--extract-parent", type=Path, default=Path(__file__).resolve().parents[1] / "build" / "package-verification")
    parser.add_argument("--report", type=Path)
    parser.add_argument("--no-git", action="store_true", help="Structure/hash inspection only; report PARTIAL instead of full source-qualified PASS")
    args = parser.parse_args(argv); safe_relative(args.source_prefix)
    results = []; failed = False
    for archive in args.archives:
        try: results.append(verify_package(archive, args))
        except (VerificationError, OSError, ValueError, zipfile.BadZipFile, SyntaxError, struct.error) as error:
            failed = True; results.append({"archive": str(archive), "status": "FAIL", "error": str(error)})
    report = {"format": 1, "utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "verifier_sha256": sha(Path(__file__).read_bytes()),
              "status": "FAIL" if failed else "PARTIAL" if args.no_git else "PASS", "packages": results}
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True); args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2)); return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
