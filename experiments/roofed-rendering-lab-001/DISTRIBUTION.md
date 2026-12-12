# Delivery profiles and immutable identities

**Draft/HOLD. All application bytes and runtime source pins remain unchanged. No physical operation, merge or promotion.**

## Owner applications

`CYD-Roofed-Lab001-Owner-Essentials.zip` is 7,398,112 bytes, SHA-256
`a374655c9ae331cc1605f7bca544c3700e14a0a90e3256c9533942e39f443544`.

It contains all thirteen final application images and both authenticated historical control binaries. All 359 retained original members were hash-checked. The parent independently compared all fifteen application SHA-256 values with the final target manifest and retained baseline identities.

The compact package retains every original per-app member except ELF and linker maps: source/build/compiler receipts, expanded flags and compilation database, source fingerprint, partition assumptions, strict protocol, resource/stack audits, selected disassembly and licences. Its opening guide and omission manifest are authoritative about the compact contents. Preserved per-app guides and manifests describe the original full packages and may list omitted debug files.

This ZIP was delivered separately to the owner. Its [verification receipt](evidence/Owner-Essentials.receipt.json) is retained here. The [build matrix](BUILD-MATRIX.md) lists every unchanged firmware hash.

## Complete numeric evidence and runnable Longwood comparison

The [raw-measurement archive](evidence/Roofed-Lab001-Raw-Measurements-Small.tar.xz) is committed directly in this research branch:

- Size: **3,960,340 bytes**.
- SHA-256: `57d01a73f5ffdfbab03110797d975f74e8d9ccb95bfe95ba03fc65ce46dce343`.
- Git blob: `f984b74cf30ed3d375057e7e34ec0e264765d5c8`.
- **6,699 retained source members plus five packaging records**, all reopened and verified by size and SHA-256.
- Every CSV, JSON, LOG, US, TXT and MD source member, scripts and other textual measurement evidence retained, including nested package text, rejected trials and failed runs.
- No timing population was filtered, shortened or rerun to make this archive.
- All three final plain-Longwood Linux host executables are included at `B/campaigns/quality-final-plain-longwood-large/{original,scalar,mesh}.bin`. They require the recorded Linux x86-64/glibc 2.41 environment; source rebuild instructions are included.

The archive's retention and omission manifests bind original archive names, original member names and hashes. Its 216 omitted or expanded members include binary/visual/debug assets and the expanded nested ZIP envelope. [The verification receipt](evidence/Raw-Measurements-Small.receipt.json) records the exact scope. The original A/B/C archives remain unchanged.

## Registered visual review

`CYD-Roofed-Lab001-Visual-Review.html` is the separately delivered offline 22-pose viewer, SHA-256
`c3c83ca67d23ddc0ccaaa1fff64f405c1450760d6bcb2932495e434261ca0dac`.
It provides registered reference/candidate images, RGB differences, two depth counterexamples, four actual Atlas poses and a clearly labelled host walkthrough. Its 10 fps playback is not measured device cadence.

The compact owner package and numeric archive do not claim to contain every raw visual. Selected pairs, source/camera custody and full per-case result tables are preserved in the published lane evidence and the separately delivered viewer.

## Full debug inventory

The unchanged full archive `CYD-Roofed-Lab001-ESP32-Test-Kit.zip` is 150,431,806 bytes, SHA-256
`54dbc01b56a02b1987fa2941c5beb2f409848f8fc929b9026fb33f293d8c369b`.
It includes the original thirteen app-only ZIP envelopes, ELF/maps, all three complete lane archives, authenticated controls and registered visuals. This full debug archive is distinct from the compact distributions above; its contents must not be inferred to be inside the smaller ZIP or tar.xz.

The immutable thirteen-target manifest remains SHA-256
`3251eceee742a2a1d7b2f29784563d5abacc1ea72cd045f85610774e3581663c`.
Read [SOURCE-PINS.json](SOURCE-PINS.json) for runtime commits and [EVIDENCE-PINS.json](EVIDENCE-PINS.json) for evidence-only lane successors. This distribution note changes no build input or measurement.
