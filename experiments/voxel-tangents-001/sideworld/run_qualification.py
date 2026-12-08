#!/usr/bin/env python3
"""Build/execute the actual C++ core and package its own render evidence."""
import argparse
import hashlib
import csv
import json
import os
from pathlib import Path
import platform
import subprocess
import time

ROOT = Path(__file__).resolve().parent
BUILD = ROOT.parent / "build" / "sideworld"


def run(command, log, env=None):
    start = time.time()
    with log.open("w") as output:
        output.write("Command: " + " ".join(map(str, command)) + "\n")
        output.flush()
        result = subprocess.run(command, cwd=ROOT, stdout=output, stderr=subprocess.STDOUT, env=env)
    if result.returncode:
        raise RuntimeError(f"Command failed ({result.returncode}); see {log}")
    return round(time.time() - start, 3)


def visuals(directory):
    from PIL import Image, ImageDraw
    canvas = Image.new("RGB", (1280, 810), (12, 17, 28))
    draw = ImageDraw.Draw(canvas)
    names = ["PRISM CUT", "MYCELIAL VAULT", "RELAY FOUNDRY"]
    for scene, title in enumerate(names):
        for column, shot in enumerate([0, 2, 4, 6]):
            with Image.open(directory / f"scene-{scene}-{shot}.ppm") as image:
                canvas.paste(image, (320 * column, 270 * scene + 30))
                image.save(directory / f"scene-{scene}-{shot}.png")
            draw.text((320 * column + 8, 270 * scene + 9), f"{title} / ordinary-control view {shot}", fill=(200, 220, 225))
    canvas.save(directory / "sideworld-atlas.png")
    for name in ["locked-gate", "foundry-service-tunnel"]:
        with Image.open(directory / (name + ".ppm")) as image:
            image.save(directory / (name + ".png"))
    for prefix in ["motion-0", "motion-1", "motion-2", "slow", "descent-ascent"]:
        paths = sorted(directory.glob(prefix + "-*.ppm"))
        frames = [Image.open(path).convert("RGB") for path in paths]
        if frames:
            # The simulation advances five 1/60-second ticks between actual captures.
            frames[0].save(directory / (prefix + ".gif"), save_all=True, append_images=frames[1:],
                           duration=167 if prefix == "descent-ascent" else 83, loop=0, optimize=False)
        for frame in frames:
            frame.close()
    world_atlas = Image.new("RGB", (800, 900), (12, 17, 28))
    draw = ImageDraw.Draw(world_atlas)
    colors = [(12, 17, 28), (58, 68, 92), (138, 178, 177), (78, 107, 123),
              (74, 76, 104), (132, 218, 195), (211, 153, 119), (175, 114, 80), (241, 148, 122)]
    for scene, title in enumerate(names):
        with Image.open(directory / f"world-{scene}.pgm") as source:
            colored = Image.new("RGB", source.size)
            for y in range(64):
                for x in range(192):
                    index = source.getpixel((x, y)) // 16
                    colored.putpixel((x, y), colors[index] if index < len(colors) else (255, 255, 255))
            world_atlas.paste(colored.resize((768, 256), Image.Resampling.NEAREST), (16, scene * 300 + 32))
        draw.text((16, scene * 300 + 8), title + " / actual initial occupancy + ordinary-input trajectory", fill=(208, 225, 228))
        rows = list(csv.DictReader((directory / f"scene-{scene}-input.csv").open()))
        points = [(16 + float(row["player_x"]) * 4, scene * 300 + 32 + (float(row["player_y"]) - .8) * 4) for row in rows]
        draw.line(points, fill=(248, 232, 130), width=2)
        if scene == 2:
            rows = list(csv.DictReader((directory / "foundry-service-tunnel-input.csv").open()))
            points = [(16 + float(row["player_x"]) * 4, scene * 300 + 32 + (float(row["player_y"]) - .8) * 4) for row in rows]
            draw.line(points, fill=(109, 236, 235), width=2)
    world_atlas.save(directory / "world-occupancy-routes.png")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--skip-sanitizer", action="store_true")
    args = parser.parse_args()
    BUILD.mkdir(parents=True, exist_ok=True)
    # A new execution gets fresh output directories. Retain previous evidence,
    # but never mix its old motion frames into a new source-bound movie.
    archive = BUILD / ("history-" + time.strftime("%Y%m%dT%H%M%S", time.gmtime()) + "-" + str(os.getpid()))
    for name in ["evidence", "sanitizer-evidence"]:
        if (BUILD / name).exists():
            archive.mkdir(parents=True, exist_ok=True)
            (BUILD / name).rename(archive / name)
    flags = ["g++", "-std=c++17", "-pthread", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]
    sources = ["sideworld.cpp", "qualify.cpp"]
    compile_seconds = run(flags + sources + ["-o", str(BUILD / "sideworld-qualify")], BUILD / "compile.log")
    native_seconds = run([str(BUILD / "sideworld-qualify"), str(BUILD / "evidence")], BUILD / "native.log")
    sanitizer = {"status": "NOT RUN"}
    if not args.skip_sanitizer:
        sanitized = ["g++", "-std=c++17", "-pthread", "-O1", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
        run(sanitized + sources + ["-o", str(BUILD / "sideworld-sanitize")], BUILD / "sanitizer-compile.log")
        env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")
        seconds = run([str(BUILD / "sideworld-sanitize"), str(BUILD / "sanitizer-evidence")], BUILD / "sanitizer.log", env)
        sanitizer = {"status": "PASS", "seconds": seconds, "address": True, "undefined": True,
                     "leak_detection": False, "reason": "LeakSanitizer cannot run under this host ptrace environment; independent C++ allocation witness remains enabled."}
    visuals(BUILD / "evidence")
    tracked = [ROOT / "sideworld.hpp", ROOT / "sideworld.cpp", ROOT / "fixtures.hpp", ROOT / "qualify.cpp", ROOT / "run_qualification.py", ROOT.parent / "common" / "contracts.hpp"]
    receipt = {
        "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "compiler": subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
        "host": platform.platform(), "machine": platform.machine(),
        "source_sha256": {str(path.relative_to(ROOT.parent)): hashlib.sha256(path.read_bytes()).hexdigest() for path in tracked},
        "git_head": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
        "source_binding": "File SHA-256 values bind the tested working tree, which may not yet have been committed.",
        "native_flags": flags[1:], "compile_seconds": compile_seconds, "native_seconds": native_seconds,
        "sanitizer": sanitizer, "physical": "NOT RUN", "frame_scope": "320x240 RGB565 prepare plus raster; no LCD transport",
        "negative_evidence": ["The first LeakSanitizer run failed under ptrace; no leak pass is claimed.",
                              "Height-only columns cannot represent the tested cavern and underpass voids.",
                              "An early vertical Foundry revision trapped the robot beneath a hanging housing at an ascending stair. Housing clearance now uses the minimum floor height across its complete footprint; the failing log is retained.",
                              "Fast quality removes decoration and is not a matched-quality speed comparison."]
    }
    (BUILD / "evidence" / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print(json.dumps({"status": "PASS", "evidence": str(BUILD / "evidence"), "sanitizer": sanitizer["status"]}))


if __name__ == "__main__":
    main()
