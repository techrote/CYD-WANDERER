# Roofed 003 — physical comparison execution kit (HOLD)

**No physical execution was possible in the cloud session.** No serial port is exposed. No reset, flash, ROM entry or device modification was performed. The historical COM9 backup with SHA-256 `9e5787d706d9222c00b2d55ead67a2ad5f3f0bf1798d02acbb38912d1bae763b` is referenced in the predecessor report but its actual bytes were not recovered here. That report explicitly says the original restore was pending. A new backup of the currently installed experiment does not settle that debt.

This owner-local tool leaves the exact qualified firmware source and app bytes unchanged. It supports **offline** package, full-flash readback, bootloader/partition, historical rollback and app-arm verification; explicit owner-local query-only capture; analysis of balanced blocks; and offline restoration verification. It never issues a reset, erase, write_flash, ROM command, control or automatic port discovery. Opening serial may pulse control lines on some drivers. Owner must select/confirm the device. A same-source fingerprint is not sufficient to distinguish arms.

## Exact intake and first useful campaign

Use the [frozen official 15-app-only archive](https://github.com/techrote/CYD-WANDERER/actions/runs/48999331793/artifacts/16627084244), not a repack or new rebuild. Outer SHA-256 `ba1a2822da4a410fa4002123a2ed4d0a09b2d48a0af6d9e60873d33f5a0cdf3c`. Source ef91b4449745d3366a6ba6ab213474d2aff6b970, tree 2fbf423d816f70c12178334fe83c131468c37512. The selected profiles remain Crystal combined, Atlas combined-ablation, Nightwood combined-ablation; A is each scene's empty-prefix image, B its selected profile. See [continuation results](../CONTINUATION-RESULTS.md). Run commands from this directory, using Python 3.10+. No external dependency is needed for offline checks; the optional capture command requires pyserial 3.5 installed by the owner.

    python campaign.py verify-kit --kit ORIGINAL.zip --out verified-kit.json

**Stage zero (mandatory before new installations):** on the actual authorised Windows machine, independently identify the classic CYD board and ROM MAC, current serial port, chip/flash and verified app0 boot selection. Preserve full 4MiB flash twice from the same board in a stable ROM state, along with local boot log. Both snapshots must be identical, including NVS, OTA state and non-app partitions. Keep dumps private; they can contain secrets. Use the existing separately authorised local hardware procedure. The tool does not provide a new flash utility. The exact installed partition and bootloader bytes must match the linked receipt; different bytes require separate review, not an override. If using the historical board, first locate and verify/restore its original exact affected span and verify its old app identity. If a different board is available, explicitly identify it as such; do not use a reference board without permission. No old COM number is a default. Require the supplied bootloader log to show actual app0 selection in its latest observed boot epoch (Loaded app from partition at offset 0x10000); if the bootloader does not expose it, obtain separate explicit evidence and review before proceeding.

    python campaign.py preflight --kit ORIGINAL.zip --before BEFORE.bin --repeat BEFORE-SECOND.bin --boot-log BEFORE-BOOT.txt --mac VERIFIED_MAC --port VERIFIED_PORT --role historical --historical-rollback EXACT-OLD-SPAN.bin --out lease.json

For a separately authorised new board use `--role separate` and omit the historic span argument. This is supplied-byte verification plus operator attestation, not proof that the machine really read the specified device. Do not upload full flash dumps, boot logs with personal details, or MAC. The lease hashes the MAC but retains the local port.

**Per block:** after independently approved app-only install, obtain a full readback and boot log for the actual arm; verify app bytes and equality of all bytes outside app0 with the pre-test snapshot. The existing pending bounded-wait and save-format blockers are not fixed or waived. No experiment should proceed until the owner has approved the local rollback and compatibility plan. Do not change the saved progress, clocks or board during the comparisons.

    python campaign.py verify-arm --kit ORIGINAL.zip --lease lease.json --before BEFORE.bin --readback ARM.bin --boot-log ARM-BOOT.txt --scene crystal-run --arm empty --out arm-A.json

The source string is identical across 15 builds; actual readback bytes distinguish them. If the ROM bootloader's output or app readback cannot be obtained, retain HOLD rather than guessing.

## Balanced stationary windows

Per scene use ABBA (or BAAB) with four blocks, each using the appropriate actual installed arm. Each case includes 3 distinct observed warmup frames then 20 retained unique status presents per block. A quiet wait of 2.8 seconds follows each complete response; no rapid polling. First useful evaluation is Crystal H/128, then A/64, H/64 and A/128. All groups are checked for actual requested/presented native 76800 samples, surface32 vertex lighting, 40 MHz LCD, 240 MHz CPU, two joined worker paths, four-row jobs (60 projection jobs), no edge/interlace/adaptive sampling, and correct stationary pose. No automatic pose, save, input, clock or worker commands are sent.

Prepare the named pose/range in the existing console manually, disconnect its serial monitor, then run capture. Crystal keys A/H and 6/7 select the named pose and 64/128 ranges, J hybrid geometry, N native; the lab defaults already use HUDless dual4 surface32. Do not send toggles blindly. Atlas only supports ranges 24/48 and uses a manually matched unchanged spawn state, not A/H or cap128. Nightwood A/64 and G/96 use A/G and 6/9. Confirm actual telemetry. See CASES in campaign.py for exact expected poses. Any mismatch stops rather than silently sampling another mode.

    python campaign.py capture --kit ORIGINAL.zip --lease lease.json --before BEFORE.bin --readback ARM.bin --boot-log ARM-BOOT.txt --scene crystal-run --case H128 --order ABBA --block 0 --port VERIFIED_PORT --out H128-0.json

For subsequent blocks use actual arm readback and boot evidence and block 1/2/3; B uses `combined` for Crystal. The user explicitly types CAPTURE plus the verified port before opening. Do not touch controls during a stationary window. Capture only sends '?'. A timeout, incomplete/duplicate status, changed pose/settings, or reset stops the window and retains failure evidence. The sample is last completed firmware present observed after quiet interval, not a contiguous frame trace. No device work is scheduled or initiated by CI.

    python campaign.py analyze H128-0.json H128-1.json H128-2.json H128-3.json --out H128-analysis.json

Reports observed p50/p95/p99/max, window work identity, actual interval, sample gaps, cumulative lifetime memory/stack/input extrema and per-window dropped tick/drop deltas. With 40 observed presents per arm empirical p99 is essentially the max, not a qualified population tail. Comparison screen uses median projection <=0.99, observed p95 <=1.05, max <=1.10, median completed interval <=1.00, observed p95 <=1.05 vs prefix. Any captured queue drop/abort/field failure/save-write delta, pending save, or save error retains HOLD. Proposed narrow performance screen only; separate moving route, visual correctness, touch/optical latency, runtime margin, inherited save and bounded-wait checks and restoration remain necessary. No synthetic or historical measurement can substitute for new board observations.

After the separately authorised restore, read back the full flash again and verify:

    python campaign.py verify-restore --lease lease.json --before BEFORE.bin --after RESTORED.bin --out restored.json

Actual boot and control recovery also require local observation. Return only the sanitized capture/analysis/restore receipts; keep raw readbacks on the local machine. No release or merge authorisation.

## Software-only qualification

The CI independently downloads the exact frozen official app-only artifact, validates all 15 compiled images and linked receipt identities, recomputes historical quiet measurements from PR #19, and executes explicit synthetic negative/positive tests. Synthetic fixture rows are not hardware evidence. A local file comparison cannot authenticate the physical acquisition process or demonstrate boot compatibility on a particular board. Keep the physical status NOT RUN.
