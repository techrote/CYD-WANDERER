#!/usr/bin/env python3
"""Registered native RGB565 pairs from the shared Crystal witness, host only.

Requires Pillow. It checks source-frame names and raw byte equality before
converting either image to a PNG preview. Large hit transcripts are not stored.
"""
import argparse
import csv
import hashlib
import json
import struct
import subprocess
import tempfile
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw

POSES = [
    (90, "view0-g3-r128-t0-clean", "Crystal spawn / hybrid / range 128"),
    (666, "view6-g3-r128-t0-clean", "Hard H / hybrid / range 128"),
    (782, "stacked1-g3-clean", "Stacked upper room / pitch -0.35"),
    (790, "stacked2-g3-clean", "Stacked lower room / pitch +0.60"),
    (724, "fullturn8-pitch0.600000-clean", "Full-turn heading 0 / pitch +0.60"),
]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def preview(data):
    if len(data) != 153600:
        raise RuntimeError("Not one native 320x240 RGB565 frame")
    values = struct.unpack("<76800H", data)
    rgb = bytearray()
    for value in values:
        red, green, blue = value >> 11, (value >> 5) & 63, value & 31
        rgb.extend(((red << 3) | (red >> 2), (green << 2) | (green >> 4), (blue << 3) | (blue >> 2)))
    return Image.frombytes("RGB", (320, 240), bytes(rgb))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--control", type=Path, required=True)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=False)
    binaries = {name: path.resolve() for name, path in (("control", args.control), ("candidate", args.candidate))}
    records = []
    sheet = Image.new("RGB", (984, 40 + len(POSES) * 268), "#171c22")
    draw = ImageDraw.Draw(sheet)
    for column, title in enumerate(("Pinned scalar control", "Exact empty-prefix candidate", "Absolute RGB difference (black = equal)")):
        draw.text((8 + column * 328, 12), title, fill="white")
    with tempfile.TemporaryDirectory(prefix="rooflab-visual-") as work:
        for index, (case, expected_name, label) in enumerate(POSES):
            data, metadata, images = {}, {}, {}
            for name, executable in binaries.items():
                destination = Path(work) / (str(case) + "-" + name)
                subprocess.run([str(executable), "--out", str(destination), "--case", str(case), "--dump"], check=True, capture_output=True, text=True)
                with (destination / "frames.csv").open() as source:
                    rows = list(csv.DictReader(source))
                if len(rows) != 1 or rows[0]["name"] != expected_name:
                    raise RuntimeError("Shared workload identity changed: " + expected_name)
                metadata[name] = rows[0]
                data[name] = (destination / "frames.rgb565").read_bytes()
                images[name] = preview(data[name])
            differing_bytes = sum(a != b for a, b in zip(data["control"], data["candidate"]))
            if data["control"] != data["candidate"]:
                raise RuntimeError("Exact visual pair is unequal: " + expected_name)
            difference = ImageChops.difference(images["control"], images["candidate"])
            for column, image in enumerate((images["control"], images["candidate"], difference)):
                sheet.paste(image, (8 + column * 328, 64 + index * 268))
            draw.text((8, 44 + index * 268), label + " | HUD off | 76,800 fresh samples | RGB565 differing bytes: " + str(differing_bytes), fill="white")
            prefix = str(case) + "-" + expected_name
            for name, image in images.items():
                image.save(args.out / (prefix + "-" + name + ".png"))
            difference.save(args.out / (prefix + "-difference.png"))
            records.append({
                "case": case, "name": expected_name, "differing_rgb565_bytes": differing_bytes,
                "sha256": {name: sha(value) for name, value in data.items()}, "frame_metadata": metadata,
            })
    sheet.save(args.out / "registered-native-pairs.png")
    manifest = {
        "host_only": True, "physical_run": False,
        "rgb565_preview": "little-endian RGB565 expanded by bit replication; equality is checked on original 16-bit bytes",
        "executables": {name: {"path": str(path), "sha256": sha(path.read_bytes())} for name, path in binaries.items()},
        "poses": records,
    }
    (args.out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(json.dumps({"pairs": len(records), "all_rgb565_equal": True, "sheet": str(args.out / "registered-native-pairs.png")}))


if __name__ == "__main__":
    main()
