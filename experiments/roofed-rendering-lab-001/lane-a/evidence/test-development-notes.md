# Test development notes

The first adversarial negative-control harness reported `overbroad-empty negative control was not caught`. Its test selector used `r % 128 == 0`, while the limit array selected `r % 8 == 0`, always a zero-distance ray. That test could not exercise the deliberately invalid skip. The selector was corrected to `r % 127 == 126`; the mutated certificate is now rejected. No production ray mismatch was observed in that run or the corrected run. The final JSON records all 2,097,152 rays and one million bound checks.

The original whole-pass prefix bake-off reported ratio0.786, but its first control median was12.15ms and last control median8.28ms. That drift invalidates a21% speedup claim. Raw samples remain under `prototype-*-prefix-*.us`. Per-case ABBA+BAAB replaced whole-pass ordering. All slow samples remain in the CSVs; no retroactive trimming is applied.
