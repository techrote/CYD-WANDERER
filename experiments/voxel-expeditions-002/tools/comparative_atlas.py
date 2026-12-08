#!/usr/bin/env python3
"""Compose exact shared-C++/WASM frames into a source-bound comparison atlas."""
from pathlib import Path
import argparse
import hashlib
import json

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence", type=Path, default=ROOT / "evidence/browser-firefox")
    args = parser.parse_args()
    folder = args.evidence
    report = json.loads((folder / "qualification.json").read_text())
    if not report["all_passed"] or report["qualification_scope"] != "full":
        raise RuntimeError("A full passing browser qualification is required")
    frames = [
        ("mode0-scene0-opening-320x240.png", "Amber Rift Airways"),
        ("mode0-scene1-opening-320x240.png", "Crystal Tidelands"),
        ("mode0-scene2-opening-320x240.png", "Foundry Skyline"),
        ("mode1-scene0-middle-320x240.png", "Prism Cut / cliff expedition"),
        ("mode1-scene1-middle-320x240.png", "Mycelial Vault / ascent"),
        ("mode1-scene2-service-tunnel-middle-320x240.png", "Relay Foundry / service tunnel"),
        ("mode2-scene0-opening-320x240.png", "Relay Mesa / survey rover"),
    ]
    try:
        regular = ImageFont.truetype("DejaVuSans.ttf", 12)
        small = ImageFont.truetype("DejaVuSans.ttf", 10)
        title = ImageFont.truetype("DejaVuSans.ttf", 21)
        section = ImageFont.truetype("DejaVuSans.ttf", 13)
    except OSError:
        regular = small = title = section = ImageFont.load_default()
    image = Image.new("RGB", (1024, 990), (8, 15, 22))
    draw = ImageDraw.Draw(image)
    ink, muted, accent = (224, 237, 234), (139, 169, 181), (123, 226, 187)
    draw.text((16, 14), "CYD EXPEDITION LAB / THREE SPATIAL ARCHITECTURES", fill=ink, font=title)
    draw.text((16, 45), "Actual shared C++17 frames in offline Firefox " + report["browser_version"] + "  |  Experimental / Draft / HOLD", fill=muted, font=regular)
    rows = [
        (80, "VOXEL AVIATOR   |   128 x 128 HEIGHTFIELD   |   3 FLIGHT COURSES"),
        (375, "VOXEL SIDEWORLD   |   192 x 64 SOLID / EMPTY OCCUPANCY   |   3 STAGES"),
        (670, "RELAY MESA   |   32 x 32 SOLID TERRAIN COLUMNS   |   4 RELAYS + RETURN"),
    ]
    inputs = {}
    for row, text in rows:
        draw.text((16, row), text, fill=accent, font=section)
    for index, (name, caption) in enumerate(frames):
        path = folder / name
        expected = report["captures"][name]["sha256"]
        if digest(path) != expected:
            raise RuntimeError("Capture identity mismatch: " + name)
        frame = Image.open(path).convert("RGB")
        if frame.size != (320, 240):
            raise RuntimeError("Atlas requires native-size320x240frames")
        x = 16 + (index % 3) * 336
        y = rows[index // 3][0] + 22
        image.paste(frame, (x, y))
        draw.text((x, y + 245), caption, fill=ink, font=regular)
        inputs[name] = expected
    x, y = 352, 700
    draw.text((x, y), "QUALIFIED SOFTWARE SNAPSHOT", fill=ink, font=section)
    modes = [("Aviator", frames[0][0], "Heightfield flight"), ("Sideworld", frames[3][0], "Occupancy traversal"), ("Relay Mesa", frames[6][0], "Projected columns")]
    draw.text((x, y + 30), "Mode", fill=muted, font=regular)
    draw.text((x + 150, y + 30), "Mode storage", fill=muted, font=regular)
    draw.text((x + 310, y + 30), "Spatial model", fill=muted, font=regular)
    for row, (name, frame, model) in enumerate(modes):
        size = report["captures"][frame]["status"]["arena_bytes"]
        yy = y + 54 + row * 28
        draw.line((x, yy - 5, 1005, yy - 5), fill=(35, 54, 62))
        draw.text((x, yy), name, fill=ink, font=regular)
        draw.text((x + 150, yy), f"{size:,} bytes", fill=accent, font=regular)
        draw.text((x + 310, yy), model, fill=ink, font=regular)
    details = [
        f"{len(report['checks'])} browser checks; {len(report['playthroughs'])} ordinary-input full playthroughs.",
        "All seven scenes: exact Reference / Balanced pixel agreement.",
        "Arena figures exclude framework, DMA strips, worker stack and host UI.",
        "Physical classic-CYD timing, touch and display acceptance remain separate.",
        "Source manifest: " + report["build_receipt"]["source_sha256"][:24] + "...",
    ]
    for row, line in enumerate(details):
        draw.text((x, y + 150 + row * 19), line, fill=muted, font=small)
    draw.text((16, 969), "320 x 240 source frames retained at native size. Screenshot composition does not alter terrain, camera or game pixels.", fill=muted, font=small)
    output = folder / "comparative-atlas.png"
    image.save(output)
    receipt = {"format": 1, "qualification_sha256": digest(folder / "qualification.json"),
               "source_manifest_sha256": report["build_receipt"]["source_sha256"],
               "input_frames": inputs, "atlas_sha256": digest(output), "atlas_bytes": output.stat().st_size,
               "operation": "native-size frame composition with external captions; game pixels unchanged"}
    (folder / "comparative-atlas-receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print(output)


if __name__ == "__main__":
    main()
