#!/usr/bin/env python3
"""Build the real successor C++ witness and package source-bound pixel evidence."""
import argparse
import base64
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import shutil
import subprocess
import time
import zipfile

from record_journeys import record_journeys

ROOT = Path(__file__).resolve().parent
NAMES = {3: "GLASS STRATA", 4: "FUNGAL AQUEDUCT", 5: "COUNTERWEIGHT WORKS",
         6: "AURORA CAUSEWAY", 7: "LANTERN ENGINE VAULT"}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def execute(command, log, env=None):
    started = time.monotonic()
    with log.open("w", encoding="utf-8") as handle:
        handle.write("Command: " + " ".join(map(str, command)) + "\n")
        handle.flush()
        result = subprocess.run(command, cwd=ROOT, stdout=handle, stderr=subprocess.STDOUT, env=env)
    if result.returncode:
        raise RuntimeError(f"Command failed ({result.returncode}); retained log: {log}")
    return time.monotonic() - started


def visuals(directory):
    from PIL import Image, ImageDraw
    atlas = Image.new("RGB", (1920, 5 * 270), (10, 17, 28))
    draw = ImageDraw.Draw(atlas)
    for row, (scene, name) in enumerate(NAMES.items()):
        steps = sorted(directory.glob(f"scene-{scene}-step-*.ppm"))
        choices = [directory / f"scene-{scene}-opening.ppm",
                   directory / f"scene-{scene}-landmark-0.ppm", steps[0],
                   directory / f"scene-{scene}-landmark-1.ppm",
                   directory / f"scene-{scene}-landmark-2.ppm",
                   directory / f"scene-{scene}-final.ppm"]
        for col, path in enumerate(choices):
            with Image.open(path) as frame:
                atlas.paste(frame, (col * 320, row * 270 + 30))
                frame.save(directory / (path.stem + ".png"))
            draw.text((col * 320 + 8, row * 270 + 9),
                      f"{name} / {['opening', 'route structure', 'upper route', 'interior', 'late route', 'complete'][col]}",
                      fill=(213, 229, 229))
    atlas.save(directory / "sideworld-expeditions-atlas.png")
    shaft = directory / "scene-5-shaft.ppm"
    if shaft.exists():
        with Image.open(shaft) as frame:
            frame.save(directory / "scene-5-shaft.png")
    for raw_landmark in sorted(directory.glob("scene-*-landmark-*.ppm")):
        with Image.open(raw_landmark) as frame:
            frame.save(directory / (raw_landmark.stem + ".png"))
    # Source pixel previews for independent review when a local executor is absent.
    def emit_preview(path):
        if path.exists():
            with Image.open(path) as picture:
                width, height = picture.size
            print("SIDEWORLD_VISUAL_PREVIEW " + json.dumps({"file": path.name, "width": width,
                  "height": height, "sha256": sha(path),
                  "png_base64": base64.b64encode(path.read_bytes()).decode("ascii")}))
    for name in ["scene-3-step-0.png", "scene-3-landmark-0.png",
                 "scene-4-step-0.png", "scene-4-landmark-1.png", "scene-5-shaft.png",
                 "scene-5-landmark-1.png",
                 "scene-6-step-0.png", "scene-6-landmark-0.png",
                 "scene-7-step-0.png", "scene-7-landmark-1.png", "scene-7-landmark-2.png"]:
        emit_preview(directory / name)
    movies = []
    for prefix, fps in [("scene-3-motion", 30), ("scene-7-motion", 30), ("slow-motion", 30)]:
        paths = sorted(directory.glob(prefix + "-*.ppm"))
        if not paths:
            raise RuntimeError(f"Missing implementation motion frames: {prefix}")
        frames = [Image.open(path).convert("RGB") for path in paths]
        if prefix == "slow-motion":
            sheet = Image.new("RGB", (960, 520), (10, 17, 28))
            notes = ImageDraw.Draw(sheet)
            for slot in range(6):
                frame_index = round(slot * (len(frames) - 1) / 5)
                ox, oy = (slot % 3) * 320, (slot // 3) * 260
                sheet.paste(frames[frame_index], (ox, oy + 20))
                notes.text((ox + 6, oy + 5), f"Actual native frame {frame_index} / {frame_index / fps:.3f} s",
                           fill=(213, 229, 229))
            sheet.save(directory / "slow-motion-contact-sheet.png")
            emit_preview(directory / "slow-motion-contact-sheet.png")
            sheet.close()
        # GIF stores centiseconds: a repeating schedule preserves mean 30 fps.
        durations = [round((i + 1) * 1000 / fps / 10) * 10 -
                     round(i * 1000 / fps / 10) * 10 for i in range(len(frames))]
        # One palette for the complete sequence; per-frame adaptive palettes can
        # create recording flicker that is absent from the actual RGB565 renderer.
        sample_indices = sorted({round(i * (len(frames) - 1) / max(1, min(30, len(frames)) - 1))
                                 for i in range(min(30, len(frames)))})
        samples = Image.new("RGB", (320, 240 * len(sample_indices)))
        for i, source_index in enumerate(sample_indices):
            samples.paste(frames[source_index], (0, i * 240))
        palette = samples.quantize(colors=256, method=Image.Quantize.MEDIANCUT,
                                   dither=Image.Dither.NONE)
        indexed = [frame.quantize(palette=palette, dither=Image.Dither.NONE) for frame in frames]
        indexed[0].save(directory / (prefix + ".gif"), save_all=True, append_images=indexed[1:],
                        duration=durations, loop=0, optimize=False, disposal=2,
                        palette=palette.getpalette(), include_color_table=False)
        palette_hash = hashlib.sha256(bytes(palette.getpalette())).hexdigest()
        for frame in indexed + frames:
            frame.close()
        samples.close()
        palette.close()
        item = {"name": prefix, "complete_journey": False,
                "scope": "precision-walk study" if prefix == "slow-motion" else "short ordinary-route excerpt",
                "source_frames": len(paths), "simulation_capture_fps": fps,
                "seconds": len(paths) / fps, "source": "actual C++ RGB565 rows",
                "gif_quality": "lossy preview; one global palette; dithering disabled",
                "global_palette_sha256": palette_hash,
                "motion_authority": "MP4 when available; exact source frames remain in PPM ZIP"}
        if shutil.which("ffmpeg"):
            output = directory / (prefix + ".mp4")
            subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-framerate", str(fps),
                            "-i", str(directory / (prefix + "-%04d.ppm")), "-an",
                            "-c:v", "libx264", "-crf", "15", "-pix_fmt", "yuv420p",
                            str(output)], check=True)
            item["mp4"] = output.name
        movies.append(item)
    occupancy = Image.new("RGB", (1056, 5 * 228), (10, 17, 28))
    draw = ImageDraw.Draw(occupancy)
    colors = [(10,17,28),(45,59,76),(139,178,166),(73,104,110),(59,76,104),
              (139,219,207),(211,159,91),(172,101,74),(234,116,123),(241,206,117),
              (57,148,165),(140,160,176),(140,160,176),(140,160,176),(140,160,176),(140,160,176)]
    for row, (scene, name) in enumerate(NAMES.items()):
        with Image.open(directory / f"world-{scene}.pgm") as source:
            color = Image.new("RGB", source.size)
            color.putdata([colors[p // 16] for p in source.getdata()])
            occupancy.paste(color.resize((source.width * 2, source.height * 2),
                                         Image.Resampling.NEAREST), (16, row * 228 + 28))
        draw.text((16, row * 228 + 8), name + " / actual occupancy and ordinary control traces",
                  fill=(213,229,229))
        for suffix, tint in [("", (251,228,126)), ("-exploration", (108,233,226)),
                             ("-high-road", (233,148,225))]:
            path = directory / f"scene-{scene}{suffix}-keys.csv"
            if path.exists():
                with path.open(newline="") as handle:
                    points = [(16 + float(r["player_x"]) * 2,
                               row * 228 + 28 + (float(r["player_y"]) - .8) * 2)
                              for r in csv.DictReader(handle)]
                draw.line(points, fill=tint, width=1)
    occupancy.save(directory / "occupancy-and-routes.png")
    return movies


def benchmark_summary(directory):
    with (directory / "benchmark-raw.csv").open(newline="") as handle:
        rows = list(csv.DictReader(handle))
    result = []
    for scene in NAMES:
        scene_rows = [r for r in rows if int(r["scene"]) == scene]
        if len(scene_rows) != 64 or len({r["frame_hash"] for r in scene_rows}) != 1:
            raise RuntimeError(f"Matched benchmark work/pixels differ for scene {scene}")
        for quality in (0, 1):
            samples = [r for r in scene_rows if int(r["quality"]) == quality]
            values = sorted(float(r["total_us"]) for r in samples)
            if any(v <= 0 for v in values):
                raise RuntimeError("Invalid/negative timing retained in raw data; no timing claim admitted")
            rank = lambda q: values[max(0, min(len(values) - 1, math.ceil(q * len(values)) - 1))]
            result.append({"scene": scene, "quality": "Reference" if quality == 0 else "Balanced",
                           "samples": len(values), "p50_us": rank(.5), "p95_us": rank(.95),
                           "p99_us": rank(.99), "min_us": values[0], "max_us": values[-1],
                           "prepare_median_us": sorted(float(r["prepare_us"]) for r in samples)[len(samples)//2],
                           "raster_median_us": sorted(float(r["raster_us"]) for r in samples)[len(samples)//2]})
    data = {"scope": "host prepare plus raster, no LCD/SPI/display transport",
            "design": "same source/scene/seed/pose/alpha/calm/output; 8 warmups then 64 ABBA samples",
            "percentile": "nearest rank; 32 samples per quality, p99 equals maximum",
            "quality": "Reference and Balanced exact pixels; Fast is a different nearest-sampled quality",
            "results": result}
    (directory / "benchmark-summary.json").write_text(json.dumps(data, indent=2) + "\n")
    return data


def slow_motion_summary(directory):
    with (directory / "slow-camera.csv").open(newline="") as handle:
        rows = list(csv.DictReader(handle))
    deltas = [float(row["delta_camera"]) * 8 for row in rows]
    changed = [int(row["changed_pixels"]) for row in rows]
    longest = run = 0
    for count in changed:
        run = 0 if count else run + 1
        longest = max(longest, run)
    summary = {"samples": len(rows), "fixed_hz": 60,
               "precision_walk_cells_per_second": 1.2,
               "camera_delta_pixels_min": min(deltas), "camera_delta_pixels_max": max(deltas),
               "changed_pixels_min": min(changed), "changed_pixels_max": max(changed),
               "longest_identical_frame_run_ticks": longest,
               "source": "actual fixed-step positions and RGB565 frame comparison",
               "physical_motion_feel": "NOT RUN"}
    (directory / "slow-camera-summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("SIDEWORLD_SLOW_CAMERA_SUMMARY " + json.dumps(summary))
    return summary


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path, default=ROOT.parent / "build" / "sideworld-expeditions" / "evidence")
    parser.add_argument("--build-dir", type=Path, default=ROOT.parent / "build" / "sideworld-expeditions")
    parser.add_argument("--skip-sanitizer", action="store_true")
    parser.add_argument("--keep-raw", action="store_true", help="Keep raw PPM/PGM outputs (the default; preserves caller receipts).")
    parser.add_argument("--remove-raw", action="store_true", help="Remove raw files only after archiving; do not use with caller receipts.")
    parser.add_argument("--existing", action="store_true",
                        help="Package caller-generated evidence; caller's build receipt binds its executable.")
    args = parser.parse_args()
    output = args.output.resolve()
    build = args.build_dir.resolve()
    build.mkdir(parents=True, exist_ok=True)
    runs = {}
    if not args.existing:
        if output.exists():
            archive = output.with_name(output.name + "-previous-" + time.strftime("%Y%m%dT%H%M%S", time.gmtime()))
            output.rename(archive)
        output.mkdir(parents=True)
        flags = ["g++", "-std=c++17", "-pthread", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]
        sources = [str(ROOT / "sideworld.cpp"), str(ROOT / "qualify_expeditions.cpp")]
        executable = build / "qualify-experiments"
        runs["native_compile_seconds"] = execute(flags + sources + ["-o", str(executable)], build / "native-compile.log")
        runs["native_seconds"] = execute([str(executable), str(output)], build / "native.log")
        runs["native_binary_sha256"] = sha(executable)
        runs["native_flags"] = flags
        if not args.skip_sanitizer:
            executable = build / "qualify-sanitizer"
            flags = ["g++", "-std=c++17", "-pthread", "-O1", "-g",
                     "-fsanitize=address,undefined,float-cast-overflow", "-fno-omit-frame-pointer"]
            runs["sanitizer_compile_seconds"] = execute(flags + sources + ["-o", str(executable)], build / "sanitizer-compile.log")
            env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")
            runs["sanitizer_seconds"] = execute([str(executable), str(build / "sanitizer-evidence"), "--quick"],
                                                build / "sanitizer.log", env)
            runs["sanitizer_binary_sha256"] = sha(executable)
            runs["sanitizer"] = "PASS: address, undefined, float-cast-overflow; LeakSanitizer disabled"
        else:
            runs["sanitizer"] = "NOT RUN by this invocation"
    qualification = json.loads((output / "qualification.json").read_text())
    if qualification["status"] != "PASS" or len(qualification["routes"]) != 11:
        raise RuntimeError("Incomplete native campaign evidence")
    movies = visuals(output)
    complete_journeys = record_journeys(output, build)
    benchmark_summary(output)
    slow_motion_summary(output)
    sources = [ROOT / x for x in ["sideworld.cpp", "sideworld.hpp", "expedition_world.hpp",
                                  "expedition_fixtures.hpp", "qualify_expeditions.cpp", "run_expeditions.py",
                                  "capture_journey.cpp", "record_journeys.py"]]
    sources += [ROOT.parent / "common" / x for x in ["contracts.hpp", "input.hpp"]]
    raw = sorted(list(output.glob("*.ppm")) + list(output.glob("*.pgm")))
    raw_hashes = {p.name: sha(p) for p in raw}
    with zipfile.ZipFile(output / "native-raw-frames.zip", "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for path in raw:
            archive.write(path, path.name)
    with zipfile.ZipFile(output / "native-raw-frames.zip") as archive:
        if archive.testzip() is not None or set(archive.namelist()) != set(raw_hashes):
            raise RuntimeError("Raw capture archive inventory/CRC failure")
    # Keep complete raw captures in the verified ZIP, with independent SHA-256s.
    if args.remove_raw and not args.keep_raw:
        for path in raw:
            path.unlink()
    receipt = {"timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
               "git_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
               "git_tree": subprocess.check_output(["git", "rev-parse", "HEAD^{tree}"], cwd=ROOT, text=True).strip(),
               "source_sha256": {str(p.relative_to(ROOT.parent)): sha(p) for p in sources},
               "compiler": subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
               "host": platform.platform(), "machine": platform.machine(), "processor": platform.processor(),
               "qualification": qualification, "runs": runs, "movies": movies,
               "complete_journeys": [{"scene": j["scene"], "metadata": f'scene-{j["scene"]}-journey.json',
                   "metadata_sha256": sha(output / f'scene-{j["scene"]}-journey.json'),
                   "mp4": j["mp4_file"], "mp4_sha256": j["mp4_sha256"],
                   "simulation_ticks": j["simulation_ticks"], "recorded_frames": j["recorded_frames"],
                   "capture_hz": j["capture_hz"]} for j in complete_journeys],
               "binding_scope": "caller build receipt required for executable" if args.existing else "compiled from the enumerated source in this invocation",
               "raw_frame_sha256": raw_hashes,
               "raw_archive_sha256": sha(output / "native-raw-frames.zip"),
               "physical": "NOT RUN",
               "adverse_evidence": [
                   "The first local full capture harness changed calm only for the direct model and failed controller camera-hash parity. All compared models now share the same calm setting.",
                   "The source executor became unavailable after the local 225126-check quick pass. Reconstructed source and post-recovery changes require exact-commit CI qualification.",
                   "The 512x96 dense occupancy arena uses 24576 bytes, four times the predecessor occupancy. It remains one mode-owned arena, without a framebuffer or stream cache.",
                   "No LCD, touchscreen ergonomics, physical FPS, heap/stack high water or owner comfort pass is established."
               ]}
    (output / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    inventory = {p.relative_to(output).as_posix(): {"bytes": p.stat().st_size, "sha256": sha(p)}
                 for p in sorted(output.rglob("*")) if p.is_file() and p != output / "MANIFEST.json"}
    (output / "MANIFEST.json").write_text(json.dumps(inventory, indent=2) + "\n")
    print(json.dumps({"status": "PASS", "output": str(output), "routes": 11,
                      "checks": qualification["checks"], "physical": "NOT RUN"}))


if __name__ == "__main__":
    main()
