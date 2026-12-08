# Actual classic ESP32 build resources

The `ci/` directory identifies the preferred delivered firmware, built in the
clean f6bffcf0 checkout by CI run 48146207444 and independently downloaded,
extracted and verified. Its application sizes are 411,216 /407,920 /404,720 bytes.
The original local mode directories remain unchanged as earlier build evidence;
their application sizes are 411,520 /408,224 /405,024 bytes. Both sets bind the
same production input hashes but retain distinct binary/ELF/build identities.

Each mode directory contains the untouched post-build source/output receipt and
`resources.json` decoded from that exact ELF. `artifacts.json` records application,
bootloader, partition, ELF and map sizes/hashes. Complete binary/ELF/map artifacts
are in the firmware ZIP; they are not replaced with old experiment binaries.

The compiler emits a resource descriptor into flash; the independent parser reads
it from the actual ELF 32 Xtensa symbol. Static DRAM and IRAM sections are separately
recorded. Engine/DMA/task stack payloads are explicit, but RTOS control blocks,
semaphores, allocator overhead, driver state and actual minimum/free heap remain
unmeasured physical runtime costs. A successful compile is not a heap-margin test.

Build contexts retain their original dirty-tree flags and original Git HEAD.
Their complete per-file input maps are separately verified against the final
package's candidate commit. This honest two-part binding avoids relabeling a
previous build as if it had been made from a later checkout.

All three applications fit the actual 1,310,720-byte first OTA slot. The default
partition image and pinned framework `boot_app0.bin` have distinct roles. The
distribution guide lists all four offsets and the package verifier parses image
checksums, digests, chip identity, partition MD 5/ranges and matching ELF identity.
Physical operations: none.
