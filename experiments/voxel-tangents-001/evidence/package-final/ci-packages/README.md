# Downloaded clean-CI distribution audit

Both actual inner distribution ZIPs downloaded from the source-pinned GitHub
Actions artifact passed the independent verifier. The candidate is
`f6bffcf0a5f635e6dd6e3819a9bf587491f6a629`, tree
`eda7ee378e5e1bebbce38fc41a8dac0df15f140d`. Every build receipt records
`dirty: false`; every production and package-only input matches that Git tree.

| Archive | Bytes | SHA256 |
| --- | ---: | --- |
| Browser | 5,987,531 | `a47d18f068ea409272cc2f93e3df74722985981c67628d4af3d940038dd47004` |
| Firmware | 16,180,575 | `32c8c213c59e1cbb2f74350e14b79981f8214c3e530812d4d88d80fa5a7a8f0c` |

`verification.json` records fresh extraction and the complete structural,
manifest, CRC, source, copied-file, firmware and embedded-WASM checks. The
browser has 54 files and 7,273,088 uncompressed bytes; firmware has 42 files and
73,797,856 uncompressed bytes. These identities differ from the separately
qualified local-build archives in the parent directory.

## Actual local-only helper execution

The actual downloaded firmware helper was invoked without `--write` for
Aviator, Sideworld and Isometric. All three local validation commands exited
successfully. The exact file inventory and all hashes still matched afterward.
`default-validation.json` records commands, stdout, exit codes and source/archive
bindings. No port was opened, no esptool/device subprocess was invoked, and no
firmware image was executed.

## Resource comparison with the local build

`resource-comparison.json` compares independent parses of the actual ELF and
application files from both packages.

| Candidate | Local application bytes | CI application bytes | CI bytes remaining in app0 |
| --- | ---: | ---: | ---: |
| Aviator | 411,520 | 411,216 | 899,504 |
| Sideworld | 408,224 | 407,920 | 902,800 |
| Relay Mesa | 405,024 | 404,720 | 906,000 |

All compiler resource descriptors, static DRAM, IRAM section sizes, explicit
game/DMA/task payloads and partition tables are identical. The sole allocated
section-size difference is `.flash.rodata`, which is 304 bytes smaller in each
CI image. The initial `resource-comparison.json` recorded eleven shorter
framework paths and a partial alignment inference. The subsequent
`firmware-context-comparison.json` resolves the exact difference from the actual
linker map and ELF: eleven changed string sections shrink by 297 bytes in total,
and linker fill shrinks by seven bytes. Every changed section's null-delimited
string payload is identical after path-prefix normalization and null-padding
removal. The reproducer is `../compare_firmware_context.py`.

The source hashes, matching compiler resources and complete artifact checks
qualify the independently built CI candidates. ELF/map/debug metadata and
read-only address data differ across environments, so hashes remain distinct.
No hosted comparison establishes physical LCD timing, free/minimum heap or
resistive-touch acceptance.

## Browser and platform execution

The exact browser ZIP above passed all 28 checks and eight complete ordinary
routes in Firefox 153.0 at 19:53:03–19:53:30 UTC on 2026-12-08; `browser/` records
the execution and archive binding. Windows Chromium 151.0.7922.34 also passed all
28 checks/eight routes at 19:51:03–19:51:11 UTC; `../windows/` records its
independently downloaded artifact and same-ZIP identity. All eight final states
match and all seven raw game scenes are pixel-identical. The Windows launcher
smoke step is separately identified. The archive verifier itself does not
execute browsers, packaged scripts or firmware. Disposition remains
Experimental / Draft / HOLD.
