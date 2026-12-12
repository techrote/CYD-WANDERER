# Test development notes

The first adversarial negative-control harness reported `overbroad-empty negative control was not caught`. Its test selector used `r % 128 == 0`, while the limit array selected `r % 8 == 0`, always a zero-distance ray. That test could not exercise the deliberately invalid skip. The selector was corrected to `r % 127 == 126`; the mutated certificate is now rejected. No production ray mismatch was observed in that run or the corrected run. The final JSON records all 2,097,152 rays and one million bound checks.

The original whole-pass prefix bake-off reported ratio 0.786, but its first control median was 12.15 ms and last control median 8.28 ms. That drift invalidates a 21% speedup claim. Raw samples remain under `prototype-*-prefix-*.us`. Per-case ABBA+BAAB replaced whole-pass ordering. All slow samples remain in the CSVs; no retroactive trimming is applied.

Address/undefined sanitizer first completed the ray workload, then LeakSanitizer failed at process shutdown with `LeakSanitizer does not work under ptrace (strace, gdb, etc)`. The runner cannot provide a leak check. The same address/undefined sanitizer executable is re-run with `ASAN_OPTIONS=detect_leaks=0`; only those supported sanitizer results are claimed. The accelerator introduces no dynamic allocations.

The first archive assembly wrongly applied a `scratch` path-component exclusion to absolute paths; the shared workspace itself is under `scratch`, so it excluded the evidence. Its 22-member inventory exposed the defect before delivery. The exclusion was removed, mandatory raw sample-count/member checks were added, and that undelivered package was replaced. No timing or correctness sample was changed.
