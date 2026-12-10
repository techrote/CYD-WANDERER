#!/usr/bin/env python3
"""Complete Engine.key journeys, streamed to ffmpeg without raw movie frame files."""
import argparse
import csv
from fractions import Fraction
import hashlib
import json
import math
from pathlib import Path
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parent
MAX_TICKS = 15000


def digest(path):
    h = hashlib.sha256()
    with Path(path).open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def identity():
    return {name: subprocess.check_output(["git", "rev-parse", rev], cwd=ROOT, text=True).strip()
            for name, rev in [("commit", "HEAD"), ("tree", "HEAD^{tree}")]}


def source_snapshot():
    # Actual TANGENT_ONLY=1 translation units, transitive local headers and
    # the two Python producers. Legacy witnesses are not movie dependencies.
    names = [
        "common/engine.cpp", "common/engine.hpp", "common/contracts.hpp",
        "common/input.hpp", "common/progress.hpp", "common/overlay.hpp",
        "sideworld/capture_journey.cpp", "sideworld/sideworld.cpp",
        "sideworld/sideworld.hpp", "sideworld/expedition_world.hpp",
        "sideworld/expedition_fixtures.hpp", "sideworld/record_journeys.py",
        "sideworld/run_expeditions.py", "vendor/visions/include/visions/compute.h",
    ]
    return {name: digest(ROOT.parent / name) for name in sorted(names)}


def print_log_tail(path, limit=16384):
    """Preserve full logs on disk; expose a bounded diagnostic in Actions."""
    try:
        with Path(path).open("rb") as handle:
            handle.seek(0, 2)
            handle.seek(max(0, handle.tell() - limit))
            tail = handle.read(limit).decode("utf-8", errors="replace")
    except OSError as error:
        tail = f"Could not read diagnostic: {error}"
    print(f"SIDEWORLD_JOURNEY_LOG_TAIL {Path(path).name}\n{tail}", flush=True)


def trace_summary(path):
    count, last = 0, None
    expected = ["tick", "x", "y", "held", "pressed", "player_x",
                "player_y", "collected", "complete"]
    with path.open(newline="") as handle:
        reader = csv.DictReader(handle)
        if reader.fieldnames != expected:
            raise RuntimeError("Unexpected qualified key-trace schema")
        for row in reader:
            if count >= MAX_TICKS or int(row["tick"]) != count:
                raise RuntimeError("Trace is oversized or has a discontinuous tick sequence")
            if last is not None and int(last["complete"]):
                raise RuntimeError("Qualified trace continues after completion")
            if not all(math.isfinite(float(row[k])) for k in ("x", "y", "player_x", "player_y")):
                raise RuntimeError("Non-finite trace value")
            count += 1
            last = row
    if not count or int(last["complete"]) != 1:
        raise RuntimeError("Qualified trace does not end at completion")
    return {"rows": count, "first_tick": 0, "last_tick": count - 1,
            "last_x": float(last["player_x"]), "last_y": float(last["player_y"]),
            "last_collected": int(last["collected"])}


def stop(process):
    if process is None or process.poll() is not None:
        return
    process.terminate()
    try:
        process.wait(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait(timeout=5)


def probe_movie(path, expected_frames):
    command = ["ffprobe", "-v", "error", "-count_frames", "-select_streams", "v:0",
               "-show_entries", "stream=width,height,nb_read_frames,r_frame_rate,avg_frame_rate:format=duration",
               "-of", "json", str(path)]
    result = json.loads(subprocess.check_output(command, text=True))
    streams = result.get("streams", [])
    if len(streams) != 1:
        raise RuntimeError("Full journey must contain exactly one selected video stream")
    stream = streams[0]
    rate = Fraction(stream["avg_frame_rate"])
    nominal = Fraction(stream["r_frame_rate"])
    frames = int(stream["nb_read_frames"])
    duration = float(result["format"]["duration"])
    if (stream["width"], stream["height"]) != (320, 240):
        raise RuntimeError("Encoded journey has the wrong native dimensions")
    if rate != 30 or nominal != 30 or frames != expected_frames:
        raise RuntimeError("Encoded journey count/cadence differs from source frame coverage")
    if not math.isfinite(duration) or abs(duration - expected_frames / 30) > .01:
        raise RuntimeError("Encoded duration differs from its exact frame count")
    return {"width": 320, "height": 240, "frames": frames,
            "rate_num": rate.numerator, "rate_den": rate.denominator,
            "nominal_rate_num": nominal.numerator, "nominal_rate_den": nominal.denominator,
            "duration_seconds": duration}


def record_journeys(directory, build):
    directory, build = Path(directory).resolve(), Path(build).resolve()
    for name in ("ffmpeg", "ffprobe", "g++"):
        if shutil.which(name) is None:
            raise RuntimeError(f"{name} is required for complete ordinary-keyboard journeys")
    before_identity, before_source = identity(), source_snapshot()
    traces = {scene: directory / f"scene-{scene}-keys.csv" for scene in (3, 7)}
    before_traces = {scene: digest(path) for scene, path in traces.items()}
    trace_info = {scene: trace_summary(path) for scene, path in traces.items()}
    work = directory / "journey-receipts"
    if work.exists() and any(work.iterdir()):
        raise RuntimeError("Existing journey evidence must be preserved; use a fresh output directory")
    for scene in traces:
        if (directory / f"scene-{scene}-journey.mp4").exists() or (directory / f"scene-{scene}-journey.json").exists():
            raise RuntimeError("Refusing to replace an existing full journey")
    work.mkdir(parents=True, exist_ok=True)
    build.mkdir(parents=True, exist_ok=True)
    executable = build / "capture-journey-native"
    flags = ["g++", "-std=c++17", "-O2", "-pthread", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
             "-fno-fast-math", "-ffp-contract=off", "-DTANGENT_ONLY=1",
             "-I" + str(ROOT.parent / "vendor" / "visions" / "include")]
    command = flags + [str(ROOT / "capture_journey.cpp"), str(ROOT / "sideworld.cpp"),
                       str(ROOT.parent / "common" / "engine.cpp"), "-o", str(executable)]
    try:
        with (work / "compile.log").open("w") as log:
            log.write("Command: " + json.dumps(command) + "\n")
            log.flush()
            subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT,
                           check=True, timeout=180)
    except Exception:
        print_log_tail(work / "compile.log")
        raise
    binary_sha = digest(executable)
    compiler = subprocess.check_output(["g++", "--version"], text=True).splitlines()[0]
    ffmpeg_version = subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]
    ffprobe_version = subprocess.check_output(["ffprobe", "-version"], text=True).splitlines()[0]

    def guard_sources():
        if identity() != before_identity or source_snapshot() != before_source:
            raise RuntimeError("Source or Git identity changed during full-journey recording")
        if digest(executable) != binary_sha:
            raise RuntimeError("Recorder executable changed during recording")
        if {scene: digest(path) for scene, path in traces.items()} != before_traces:
            raise RuntimeError("Qualified input trace changed during recording")

    guard_sources()
    reports = []
    for scene, trace in traces.items():
        native_result = work / f"scene-{scene}-native.json"
        video = directory / f"scene-{scene}-journey.mp4"
        metadata = directory / f"scene-{scene}-journey.json"
        encode_command = ["ffmpeg", "-y", "-nostdin", "-v", "error",
                          "-f", "rawvideo", "-pixel_format", "rgb24",
                          "-video_size", "320x240", "-framerate", "30", "-i", "pipe:0",
                          "-an", "-c:v", "libx264", "-preset", "fast", "-crf", "15",
                          "-pix_fmt", "yuv420p", "-r", "30", "-movflags", "+faststart", str(video)]
        record_command = [str(executable), str(scene), str(trace), str(native_result)]
        try:
            encoder = recorder = None
            started = time.monotonic()
            with (work / f"scene-{scene}-ffmpeg.log").open("wb") as encode_log, \
                    (work / f"scene-{scene}-recorder.log").open("wb") as record_log:
                encode_log.write(("Command: " + json.dumps(encode_command) + "\n").encode())
                record_log.write(("Command: " + json.dumps(record_command) + "\n").encode())
                encode_log.flush()
                record_log.flush()
                try:
                    encoder = subprocess.Popen(encode_command, stdin=subprocess.PIPE,
                                               stdout=subprocess.DEVNULL, stderr=encode_log)
                    recorder = subprocess.Popen(record_command, stdout=encoder.stdin, stderr=record_log)
                    encoder.stdin.close()  # EOF comes from the recorder, not this parent handle.
                    record_code = recorder.wait(timeout=300)
                    encode_code = encoder.wait(timeout=60)
                    if record_code or encode_code:
                        raise RuntimeError(f"Journey recording failed (recorder={record_code}, encoder={encode_code}); logs retained")
                finally:
                    stop(recorder)
                    stop(encoder)
            wall = time.monotonic() - started
            raw = json.loads(native_result.read_text())
            info = trace_info[scene]
            expected_frames = 1 + (info["rows"] + 1) // 2
            if raw["simulation_ticks"] != info["rows"] or raw["trace_rows"] != info["rows"] or \
                    raw["trace_last_tick"] != info["last_tick"] or raw["recorded_frames"] != expected_frames:
                raise RuntimeError("Native recorder did not cover the complete qualified input trace")
            final = raw["final"]
            if not final["complete"] or final["ticks"] != info["rows"] or \
                    final["collected"] != info["last_collected"] or final["collected"] != final["total"]:
                raise RuntimeError("Full journey did not end with all required objectives")
            if abs(final["x"] - info["last_x"]) > 1e-5 or abs(final["y"] - info["last_y"]) > 1e-5 or \
                    abs(final["z"] + final["y"]) > 1e-5:
                raise RuntimeError("Full journey endpoint differs from its native Sideworld trace")
            if raw["last_frame_tick"] != info["rows"] or not raw["initial_included"] or \
                    not raw["completion_included"] or raw["stream_bytes"] != expected_frames * 320 * 240 * 3:
                raise RuntimeError("Full-frame initial/completion/stream coverage differs")
            probe = probe_movie(video, expected_frames)
            guard_sources()
            receipt = dict(raw, source_commit=before_identity["commit"], source_tree=before_identity["tree"],
                           trace_file=trace.name, trace_sha256=before_traces[scene],
                           trace_matches_every_tick=True,
                           source_sha256=before_source, recorder_binary_sha256=binary_sha,
                           recorder_binary_role="host build intermediate; not packaged",
                           compile_command=command,
                           compiler=compiler, compile_flags=flags,
                           ffmpeg_version=ffmpeg_version, ffprobe_version=ffprobe_version,
                           encoder="libx264 preset fast CRF15 yuv420p",
                           mp4_file=video.name, mp4_bytes=video.stat().st_size, mp4_sha256=digest(video),
                           ffprobe=probe, capture_and_encode_wall_seconds=wall,
                           stream_contract="bounded RGB24 pipe; one RGB565 row and one RGB24 row; no raw full-journey frame files",
                           playback_scope="whole selected stage, fresh scenario selection; no progress or pose setter")
            metadata.write_text(json.dumps(receipt, indent=2) + "\n")
            reports.append(receipt)
            print("SIDEWORLD_COMPLETE_JOURNEY " + json.dumps({
                key: receipt[key] for key in ["scene", "source_commit", "trace_file", "trace_sha256",
                    "trace_rows", "trace_last_tick", "simulation_ticks", "simulation_duration_seconds",
                    "recorded_frames", "capture_hz", "final", "mp4_file", "mp4_bytes",
                    "mp4_sha256", "ffprobe", "capture_and_encode_wall_seconds"]}), flush=True)
        except Exception:
            print_log_tail(work / f"scene-{scene}-recorder.log")
            print_log_tail(work / f"scene-{scene}-ffmpeg.log")
            raise
    guard_sources()
    inventory = {p.relative_to(directory).as_posix(): {"bytes": p.stat().st_size, "sha256": digest(p)}
                 for p in sorted(work.rglob("*")) if p.is_file()}
    (work / "MANIFEST.json").write_text(json.dumps({
        "source_commit": before_identity["commit"], "source_tree": before_identity["tree"],
        "recorder_binary": {"build_file": executable.name, "sha256": binary_sha,
                            "role": "host build intermediate; not packaged"},
        "files": inventory, "physical_timing": "NOT RUN"}, indent=2) + "\n")
    return reports


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--evidence", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, default=ROOT.parent / "build" / "sideworld-expeditions")
    args = parser.parse_args()
    record_journeys(args.evidence, args.build_dir)
