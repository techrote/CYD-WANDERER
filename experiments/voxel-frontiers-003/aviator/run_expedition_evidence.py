#!/usr/bin/env python3
"""Regenerate exact-source flight research, real captures and motion on CI."""
from __future__ import annotations
import argparse
import base64
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import shlex
import struct
import subprocess
import sys
import time
import zlib

ROOT = Path(__file__).resolve().parent.parent
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def source_map():
    result = {}
    for directory in (ROOT / "aviator", ROOT / "common"):
        for path in sorted(directory.rglob("*")):
            if path.is_file() and path.suffix in {".cpp", ".hpp", ".h", ".py"}:
                result[str(path.relative_to(ROOT))] = sha(path)
    path = ROOT / "vendor/visions/include/visions/compute.h"
    result[str(path.relative_to(ROOT))] = sha(path)
    return result

def png(path, width, height, pixels):
    assert len(pixels) == width * height * 3
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)
    rows = b"".join(b"\0" + pixels[y * width * 3:(y + 1) * width * 3] for y in range(height))
    data = b"\x89PNG\r\n\x1a\n"
    data += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    data += chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b"")
    path.write_bytes(data)

def read_ppm(path):
    magic, dimensions, maximum, pixels = path.read_bytes().split(b"\n", 3)
    assert magic == b"P6" and maximum == b"255"
    width, height = map(int, dimensions.split())
    assert len(pixels) == width * height * 3
    return width, height, pixels

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path, default=ROOT / "build/aviator-expedition-evidence")
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--no-video", action="store_true", help="Explicitly omit movies; never label that scope as recorded")
    parser.add_argument("--emit-previews", action="store_true", help="Print high-survey and close-exit frames plus the native-size atlas for remote visual review")
    args = parser.parse_args()
    output = args.output.resolve()
    if output.exists() and any(output.iterdir()):
        parser.error("evidence output must be empty; choose a fresh directory to preserve source custody")
    for name in ("bin", "stills", "camera", "traces", "motion"):
        (output / name).mkdir(parents=True, exist_ok=True)
    report = {
        "scope": "Shared C++ core and actual Engine controllers; native captures, not device timing",
        "source_before": source_map(), "commands": [], "physical_acceptance": "NOT RUN",
        "cpu": platform.processor(), "machine": platform.machine(), "platform": platform.platform(),
        "python": platform.python_version(), "videos_requested": not args.no_video,
    }
    studies = {}
    try:
        report["git_head"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
        report["git_tree"] = subprocess.check_output(["git", "rev-parse", "HEAD^{tree}"], cwd=ROOT, text=True).strip()
        report["compiler"] = subprocess.check_output(shlex.split(args.cxx) + ["--version"], text=True).splitlines()[0]
        if Path("/proc/cpuinfo").exists():
            for line in Path("/proc/cpuinfo").read_text().splitlines():
                if line.startswith("model name"):
                    report["cpu"] = line.split(":", 1)[1].strip()
                    break
        def run(command, stdout=None, stderr=None):
            started = time.monotonic()
            result = subprocess.run([str(v) for v in command], cwd=ROOT, stdout=stdout, stderr=stderr)
            report["commands"].append({"argv": [str(v) for v in command], "returncode": result.returncode,
                                       "elapsed_seconds": time.monotonic() - started})
            if result.returncode:
                if stderr is not None and hasattr(stderr, "name"):
                    stderr.flush()
                    failure = Path(stderr.name).read_text(errors="replace")[-16000:]
                    if failure:
                        print("AVIATOR_FAILURE_STDERR", Path(stderr.name).name, failure, flush=True)
                raise RuntimeError(f"command failed ({result.returncode}): {command[0]}")
        compiler = shlex.split(args.cxx)
        flags = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-fno-fast-math",
                 "-ffp-contract=off", "-I.", "-Ivendor/visions/include"]
        programs = {
            "record-expedition": ("aviator/record_expedition.cpp", True),
            "inspect-storage": ("aviator/inspect_storage.cpp", False),
            "inspect-camera": ("aviator/inspect_camera.cpp", False),
            "bench-expedition": ("aviator/bench_expedition.cpp", False),
            "test-discoveries": ("aviator/test_discoveries.cpp", True),
            "test-contour-counters": ("aviator/test_contour_counters.cpp", True),
        }
        for name, (source, engine) in programs.items():
            command = compiler + flags + (["-DTANGENT_ONLY=0"] if engine else [])
            command += [source, "aviator/aviator.cpp"] + (["common/engine.cpp"] if engine else [])
            run(command + ["-o", output / "bin" / name])
        jobs = [
            ("inspect-storage", [output / "storage-samples.csv"], "storage-study.json"),
            ("inspect-camera", [output / "camera"], "camera-study.json"),
            ("bench-expedition", [output / "flight-phase-samples.csv"], "flight-phase-summary.json"),
            ("test-discoveries", [output / "traces"], "optional-routes.json"),
            ("test-contour-counters", [], "contour-counters.json"),
        ]
        for name, arguments, filename in jobs:
            with (output / filename).open("wb") as out, (output / (name + ".stderr.txt")).open("wb") as err:
                run([output / "bin" / name, *arguments], stdout=out, stderr=err)
            studies[name] = json.loads((output / filename).read_text())
        videos = []
        if not args.no_video:
            report["ffmpeg"] = subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]
            requests = [(scene, "keys", 30) for scene in range(3, 8)]
            requests += [(3, "pointer", 30), (5, "slow", 60), (7, "pitch", 60), (3, "idle", 60)]
            for scene, kind, rate in requests:
                stem = f"aviator-{scene}-{kind}"
                movie = output / (stem + ".mp4")
                controls = output / "traces" / (stem + "-controls.csv")
                recorder = [output / "bin/record-expedition", str(scene), kind, output / "stills", controls]
                # Dedicated key/pointer witnesses remain the complete browser
                # replay qualification. Motion probes additionally record their
                # decoded controls and actual pose/pixel changes at every frame.
                encode = ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "image2pipe",
                          "-vcodec", "ppm", "-framerate", str(rate), "-i", "-", "-an",
                          "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-pix_fmt", "yuv420p",
                          "-movflags", "+faststart", str(movie)]
                started = time.monotonic()
                with (output / (stem + "-recording.json")).open("wb") as metadata, \
                     (output / (stem + "-encode.stderr.txt")).open("wb") as errors:
                    producer = subprocess.Popen([str(v) for v in recorder], cwd=ROOT, stdout=subprocess.PIPE, stderr=metadata)
                    consumer = subprocess.Popen(encode, cwd=ROOT, stdin=producer.stdout, stderr=errors)
                    producer.stdout.close()
                    encode_status = consumer.wait()
                    producer_status = producer.wait()
                report["commands"].append({"argv": [str(v) for v in recorder], "pipeline": encode,
                                           "producer_returncode": producer_status, "encoder_returncode": encode_status,
                                           "elapsed_seconds": time.monotonic() - started})
                if producer_status or encode_status:
                    for suffix in ("-recording.json", "-encode.stderr.txt"):
                        detail = (output / (stem + suffix)).read_text(errors="replace")
                        print("AVIATOR_MOVIE_FAILURE", stem + suffix, detail[-12000:], flush=True)
                    raise RuntimeError(f"movie failed: {stem}: producer {producer_status}, encoder {encode_status}")
                metadata = json.loads((output / (stem + "-recording.json")).read_text())
                assert metadata["frames"] > 0 and metadata["frame_trace_written"]
                metadata["control_trace"] = str(controls.relative_to(output))
                metadata["frame_trace"] = str(Path(str(controls) + ".frames.csv").relative_to(output))
                metadata["control_trace_scope"] = (
                    "actual pointer events after known-released scene initialization" if kind == "pointer" else
                    "actual keyboard vectors after known-released scene initialization" if kind == "keys" else
                    "decoded ordinary pointer vectors after one cruise-stop key edge and anchor contact")
                if kind in {"keys", "pointer"}:
                    assert metadata["complete"]
                if kind == "idle":
                    assert metadata["changed_frames_vs_first"] == 0
                # Check every captured frame's simulation tick and native hash,
                # independently of encoder settings or the recorder's row count.
                stride = 60 // rate
                assert metadata["simulation_end_tick"] - metadata["simulation_start_tick"] == metadata["ticks"]
                assert metadata["first_frame_tick"] == metadata["simulation_start_tick"] + 1
                assert 0 <= metadata["simulation_end_tick"] - metadata["last_frame_tick"] < stride
                assert metadata["frames"] == (metadata["ticks"] + stride - 1) // stride
                assert metadata["finish_hold_ticks"] == (120 if kind in {"keys", "pointer"} else 0)
                sequence_hash, rows = 1469598103934665603, 0
                schema = ["frame", "tick", "x", "altitude", "z", "heading_radians",
                          "pitch_radians", "speed", "clearance", "vertical_speed", "yaw_speed",
                          "stage", "frame_hash", "changed_pixels", "heading_delta_radians",
                          "horizontal_displacement", "unchanged_frame_run"]
                with (output / metadata["frame_trace"]).open(newline="") as frame_csv:
                    reader = csv.DictReader(frame_csv)
                    assert reader.fieldnames == schema
                    for row in reader:
                        assert int(row["frame"]) == rows
                        assert int(row["tick"]) == metadata["first_frame_tick"] + rows * stride
                        assert all(math.isfinite(float(row[key])) for key in schema)
                        frame_hash = int(row["frame_hash"])
                        assert 0 <= frame_hash <= 0xffffffffffffffff
                        sequence_hash = ((sequence_hash ^ frame_hash) * 1099511628211) & 0xffffffffffffffff
                        rows += 1
                assert rows == metadata["frames"]
                assert metadata["last_frame_tick"] == metadata["first_frame_tick"] + (rows - 1) * stride
                assert f"{sequence_hash:016x}" == metadata["sequence_hash"]
                metadata["frame_csv_verified"] = True
                metadata["sampling_contract"] = "first post-update frame, then every simulation stride; at most stride-1 unsampled final ticks"
                # Independently read the actual MP4 track, including frame count
                # and cadence; encoder arguments alone are not the container receipt.
                probe_path = output / (stem + "-container.json")
                with probe_path.open("wb") as probe:
                    run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
                         "stream=codec_name,width,height,avg_frame_rate,nb_frames,duration",
                         "-of", "json", movie], stdout=probe)
                stream = json.loads(probe_path.read_text())["streams"][0]
                numerator, denominator = map(int, stream["avg_frame_rate"].split("/"))
                assert stream["codec_name"] == "h264" and (stream["width"], stream["height"]) == (320, 240)
                assert numerator == rate * denominator and int(stream["nb_frames"]) == metadata["frames"]
                duration = float(stream["duration"])
                assert abs(duration - metadata["frames"] / rate) < .001
                assert abs(duration - metadata["ticks"] / 60) <= 1 / rate + .001
                metadata["container"] = {
                    "codec": stream["codec_name"], "width": stream["width"], "height": stream["height"],
                    "fps": stream["avg_frame_rate"], "frames": int(stream["nb_frames"]),
                    "duration_seconds": duration,
                    "simulation_seconds": metadata["ticks"] / 60,
                    "probe": probe_path.name,
                }
                videos.append({"path": movie.name, "bytes": movie.stat().st_size, "sha256": sha(movie), **metadata})
        report["videos"] = videos
        if videos:
            # A chronological sheet from the real encoded Basalt landing approach.
            # Native frame CSVs choose the interval; decoded H.264 pixels are
            # explicitly labelled lossy and are not used for exactness assertions.
            baseline = next(video for video in videos if video["path"] == "aviator-3-keys.mp4")
            with (output / baseline["frame_trace"]).open(newline="") as trace:
                records = list(csv.DictReader(trace))
            assert len(records) == baseline["frames"]
            completed_tick = baseline["simulation_end_tick"] - baseline["finish_hold_ticks"]
            landing_frames = [int(row["frame"]) for row in records
                              if int(row["stage"]) == 4 and int(row["tick"]) <= completed_tick]
            assert len(landing_frames) >= 8
            rate = baseline["recording_fps"]
            first = max(0, landing_frames[0] - rate)
            last = max(first + 7, landing_frames[-1] - rate // 2)
            selected = [round(first + (last - first) * sample / 7) for sample in range(8)]
            assert len(set(selected)) == 8 and selected[-1] < len(records)
            select = "select=" + "+".join(f"eq(n\\,{frame})" for frame in selected)
            pattern = output / "motion" / "basalt-landing-%02d.ppm"
            run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i",
                 output / baseline["path"], "-vf", select, "-vsync", "0",
                 "-frames:v", "8", pattern])
            width, height, gap = 1300, 492, 4
            sheet = bytearray(bytes((7, 17, 28)) * width * height)
            selected_records = []
            for index, frame in enumerate(selected):
                path = output / "motion" / f"basalt-landing-{index + 1:02d}.ppm"
                fw, fh, pixels = read_ppm(path)
                assert (fw, fh) == (320, 240)
                left, top = gap + index % 4 * (320 + gap), gap + index // 4 * (240 + gap)
                for y in range(240):
                    start = ((top + y) * width + left) * 3
                    sheet[start:start + 320 * 3] = pixels[y * 320 * 3:(y + 1) * 320 * 3]
                png(path.with_suffix(".png"), fw, fh, pixels)
                path.unlink()
                row = records[frame]
                selected_records.append({
                    "frame": frame, "video_time_seconds": frame / rate,
                    "simulation_tick": int(row["tick"]), "stage": int(row["stage"]),
                    "x": float(row["x"]), "altitude": float(row["altitude"]), "z": float(row["z"]),
                    "heading_radians": float(row["heading_radians"]),
                    "pitch_radians": float(row["pitch_radians"]),
                    "native_rgb565_frame_hash": row["frame_hash"],
                })
            sheet_path = output / "flight-basalt-landing-motion.png"
            png(sheet_path, width, height, sheet)
            report["motion_sheet"] = {
                "path": sheet_path.name, "source_movie": baseline["path"],
                "source_movie_sha256": baseline["sha256"], "layout": "four columns, two rows, chronological row order",
                "pixel_source": "FFmpeg-decoded H.264 from actual Engine RGB565 output; codec pixels are lossy",
                "native_size_per_frame": [320, 240], "frame_authority": baseline["frame_trace"],
                "frames": selected_records,
            }
            (output / "motion-sheet.json").write_text(json.dumps(report["motion_sheet"], indent=2) + "\n")
        # Lossless conversion preserves native pixels. Engine captures already
        # carry their actual course title and UI; the atlas does not rescale.
        atlas_frames = []
        for scene in range(3, 8):
            for label in ("keys-opening", "keys-stage-2", "keys-stage-3", "keys-final"):
                path = output / "stills" / f"aviator-{scene}-{label}.ppm"
                if path.exists():
                    atlas_frames.append((scene, label, read_ppm(path)[2]))
        if len(atlas_frames) == 20:
            width, height, gap = 1300, 1224, 4
            atlas = bytearray(bytes((7, 17, 28)) * width * height)
            for index, (scene, label, pixels) in enumerate(atlas_frames):
                left = gap + (index % 4) * (320 + gap)
                top = gap + (index // 4) * (240 + gap)
                for y in range(240):
                    start = ((top + y) * width + left) * 3
                    atlas[start:start + 320 * 3] = pixels[y * 320 * 3:(y + 1) * 320 * 3]
            png(output / "flight-campaign-atlas.png", width, height, atlas)
            report["atlas"] = {"path": "flight-campaign-atlas.png",
                               "rows": ["BASALT CROWN", "LANTERN ARCHIPELAGO", "AURORA ESCARPMENT",
                                        "CINDER TRANSIT WORKS", "SUMMIT OF QUIET"],
                               "columns": ["departure", "high survey completed", "second contour completed", "landed finish"],
                               "native_size_per_frame": [320, 240]}
        for directory in (output / "stills", output / "camera"):
            for path in directory.glob("*.ppm"):
                width, height, pixels = read_ppm(path)
                png(path.with_suffix(".png"), width, height, pixels)
                path.unlink()
        report["source_after"] = source_map()
        if report["source_before"] != report["source_after"]:
            raise RuntimeError("compiled/evidence inputs changed during execution")
        report["outputs"] = {
            str(path.relative_to(output)): {"bytes": path.stat().st_size, "sha256": sha(path)}
            for path in sorted(output.rglob("*")) if path.is_file() and "bin" not in path.relative_to(output).parts
            and path.name != "receipt.json"
        }
        report["result"] = "PASS"
        if args.emit_previews:
            for scene in range(3, 8):
                for label in ("keys-stage-2", "keys-stage-3"):
                    path = output / "stills" / f"aviator-{scene}-{label}.png"
                    if path.is_file():
                        print("AVIATOR_PREVIEW_BASE64", path.name, base64.b64encode(path.read_bytes()).decode("ascii"), flush=True)
            path = output / "flight-campaign-atlas.png"
            if path.is_file():
                print("AVIATOR_PREVIEW_BASE64", path.name, base64.b64encode(path.read_bytes()).decode("ascii"), flush=True)
            path = output / "flight-basalt-landing-motion.png"
            if path.is_file():
                print("AVIATOR_PREVIEW_BASE64", path.name, base64.b64encode(path.read_bytes()).decode("ascii"), flush=True)
    except Exception as error:
        report["result"] = "FAIL"
        report["error"] = f"{type(error).__name__}: {error}"
    (output / "receipt.json").write_text(json.dumps(report, indent=2) + "\n")
    camera = studies.get("inspect-camera", {})
    phases = studies.get("bench-expedition", {})
    summary = {
        "result": report["result"], "git_head": report.get("git_head"),
        "cpu": report.get("cpu"), "compiler": report.get("compiler"),
        "storage": studies.get("inspect-storage"),
        "camera": {
            "poses": camera.get("pose_count"),
            "stable_pixels": camera.get("stable_pixel_comparisons"),
            "dense_ray_samples": camera.get("dense_ray_samples"),
            "terrain_disagreements": camera.get("terrain_disagreements"),
            "sky_disagreements": camera.get("sky_disagreements"),
            "pose_rows": [
                {key: pose.get(key) for key in ("scene", "pose", "pitch_degrees",
                    "reference_prepare_rows_hash_ms", "direct_ray_kernel_with_clock_ms",
                    "terrain_without_ray_hit", "sky_with_eroded_ray_hit")}
                for pose in camera.get("poses", [])
            ],
            "scope": camera.get("scope"),
            "comparison_is_not_like_for_like_speedup": True,
        },
        "phases": {
            "raw_records": phases.get("raw_records"),
            "exact_frames": phases.get("reference_balanced_exact_frames"),
            "fast_changed_frames": phases.get("fast_changed_frames_including_warmup"),
            "scenes": [
                {"scene": scene["scene"], "name": scene["name"],
                 "qualities": [
                    {key: quality[key] for key in ("quality", "prepare_us_p50",
                        "rows_us_p50", "total_us_p50", "total_us_p95", "total_us_p99")}
                    for quality in scene["qualities"]
                 ]}
                for scene in phases.get("scenes", [])
            ],
        },
        "optional_routes": studies.get("test-discoveries"),
        "prolonged_contour": studies.get("test-contour-counters"),
        "videos": report.get("videos", []), "motion_sheet": report.get("motion_sheet"),
        "error": report.get("error"),
        "physical_acceptance": "NOT RUN",
    }
    print("AVIATOR_EVIDENCE_SUMMARY", json.dumps(summary, separators=(",", ":")), flush=True)
    print(json.dumps({"result": report["result"], "output": str(output), "error": report.get("error")}))
    return 0 if report["result"] == "PASS" else 1

if __name__ == "__main__":
    sys.exit(main())
