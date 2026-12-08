#!/usr/bin/env python3
"""Reproduce the actual local/CI ELF/map size difference without execution.

This identifies changed string-pool sizes and linker fill. It does not assert
binary identity or hardware acceptance. Inputs are the preserved firmware ZIPs.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import zipfile

RECORD = re.compile(r"^ (\.[^\s]+)[ \t]*(?:\n[ \t]*)?(0x[0-9a-f]+)[ \t]+(0x[0-9a-f]+)[ \t]+([^\n]+)$", re.M)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def sections(data):
    assert data[:6] == b"\x7fELF\x01\x01"
    offset = struct.unpack_from("<I", data, 32)[0]
    size, count, strings_index = struct.unpack_from("<HHH", data, 46)
    headers = [struct.unpack_from("<10I", data, offset + i * size) for i in range(count)]
    strings = headers[strings_index]
    names = data[strings[4]:strings[4] + strings[5]]
    result = {}
    for entry in headers:
        name = names[entry[0]:names.find(b"\0", entry[0])].decode("ascii")
        result[name] = {"address": entry[3], "bytes": entry[5],
                        "data": data[entry[4]:entry[4] + entry[5]] if entry[1] != 8 else b""}
    return result


def rodata_map(data):
    text = data.decode("utf-8")
    start = text.index("\n.flash.rodata ")
    end = text.index("\n.flash.rodata_noload", start)
    body = text[start:end]
    result = {}
    for section, address, size, owner in RECORD.findall(body):
        key = section + " " + owner.split("/")[-1]
        assert key not in result
        result[key] = {"address": int(address, 16), "bytes": int(size, 16)}
    fills = [int(value, 16) for value in re.findall(r"^ \*fill\*[ \t]+0x[0-9a-f]+[ \t]+(0x[0-9a-f]+)", body, re.M)]
    return result, sum(fills)


def string_payload(section, record):
    offset = record["address"] - section["address"]
    return section["data"][offset:offset + record["bytes"]]


def nonempty_strings(data):
    return [value for value in data.split(b"\0") if value]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--local", required=True, type=Path)
    parser.add_argument("--ci", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--local-prefix", default="/workspace/scratch/0dad073861ae/toolchains/pio-core")
    parser.add_argument("--ci-prefix", default="/home/runner/.platformio")
    args = parser.parse_args()
    local_prefix, ci_prefix = args.local_prefix.encode(), args.ci_prefix.encode()
    report = {"format": 1, "local_archive_sha256": sha(args.local.read_bytes()),
              "ci_archive_sha256": sha(args.ci.read_bytes()), "local_framework_prefix": args.local_prefix,
              "ci_framework_prefix": args.ci_prefix, "prefix_length_difference": len(local_prefix) - len(ci_prefix),
              "witness_script_sha256": sha(Path(__file__).read_bytes()), "modes": {},
              "interpretation": "Framework log/assertion file-path strings and linker fill account exactly for the 304-byte rodata/application size difference. These are separately built, nonidentical firmware binaries; relocated address literals and ELF/debug identities also differ. No bit-identical machine-code or physical-behavior claim."}
    with zipfile.ZipFile(args.local) as local, zipfile.ZipFile(args.ci) as ci:
        for mode in ("aviator", "sideworld", "isometric"):
            prefix = "CYD-VOXEL-TANGENTS-001-FIRMWARE/modes/" + mode + "/"
            lelf, celf = local.read(prefix + "firmware.elf"), ci.read(prefix + "firmware.elf")
            lmap, cmap = local.read(prefix + "firmware.map"), ci.read(prefix + "firmware.map")
            ls, cs = sections(lelf), sections(celf)
            lr, lf = rodata_map(lmap)
            cr, cf = rodata_map(cmap)
            assert lr.keys() == cr.keys()
            changed = []
            for key in lr:
                if lr[key]["bytes"] == cr[key]["bytes"]:
                    continue
                assert ".str1.4 " in key
                ld, cd = string_payload(ls[".flash.rodata"], lr[key]), string_payload(cs[".flash.rodata"], cr[key])
                assert ld.count(local_prefix) == cd.count(ci_prefix) == 1
                assert nonempty_strings(ld.replace(local_prefix, ci_prefix)) == nonempty_strings(cd)
                changed.append({"section_object": key, "local_bytes": lr[key]["bytes"], "ci_bytes": cr[key]["bytes"],
                                "delta_local_minus_ci": lr[key]["bytes"] - cr[key]["bytes"],
                                "strings_identical_after_prefix_normalization_and_null_padding_removal": True})
            string_delta = sum(value["delta_local_minus_ci"] for value in changed)
            rodata_delta = ls[".flash.rodata"]["bytes"] - cs[".flash.rodata"]["bytes"]
            assert len(changed) == 11 and string_delta == 297 and lf - cf == 7 and rodata_delta == 304
            assert string_delta + lf - cf == rodata_delta
            lres = json.loads(local.read(prefix + "resources.json"))
            cres = json.loads(ci.read(prefix + "resources.json"))
            equal_resource_keys = [key for key in lres if key not in ("elf_sha256", "allocated_sections")]
            assert all(lres[key] == cres[key] for key in equal_resource_keys)
            assert all(lres["allocated_sections"][key] == cres["allocated_sections"][key]
                       for key in lres["allocated_sections"] if key != ".flash.rodata")
            lreceipt = json.loads(local.read(prefix + "build-receipt.json"))
            creceipt = json.loads(ci.read(prefix + "build-receipt.json"))
            assert lreceipt["inputs"] == creceipt["inputs"] and lreceipt["source_sha256"] == creceipt["source_sha256"]
            lbin, cbin = local.read(prefix + "firmware.bin"), ci.read(prefix + "firmware.bin")
            assert len(lbin) - len(cbin) == rodata_delta and lbin != cbin
            report["modes"][mode] = {"local_application_bytes": len(lbin), "ci_application_bytes": len(cbin),
                "local_application_sha256": sha(lbin), "ci_application_sha256": sha(cbin),
                "local_elf_sha256": sha(lelf), "ci_elf_sha256": sha(celf), "local_map_sha256": sha(lmap), "ci_map_sha256": sha(cmap),
                "source_manifest_sha256": creceipt["source_sha256"], "production_input_maps_identical": True,
                "ci_build_clean": not creceipt["dirty"], "local_build_clean": not lreceipt["dirty"],
                "rodata_input_sections_compared": len(lr), "changed_string_sections": changed,
                "string_pool_bytes_reduced": string_delta, "linker_fill_bytes_reduced": lf - cf,
                "rodata_bytes_reduced": rodata_delta, "all_other_allocated_section_sizes_identical": True,
                "resource_contracts_identical": equal_resource_keys,
                "binary_section_identity": {name: ls[name]["data"] == cs[name]["data"] for name in
                    (".iram0.text", ".flash.text", ".dram0.data", ".flash.rodata", ".flash.appdesc")}}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps({"status": "PASS", "modes": len(report["modes"]), "string_delta": 297,
                      "fill_delta": 7, "total_delta": 304, "output": str(args.output)}))


if __name__ == "__main__":
    main()
