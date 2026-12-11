# Incremental packed ray traversal

The camera renderer advances the flat packed-cell address using the selected DDA
axis. Because the validated origin is inside the volume and only one coordinate
changes per step, only that coordinate needs a fresh bounds check. The public
conservative ray implementation and the independent fine-step oracle remain.

Before changing any authored geometry, the actual final003 source e4c1ebc0 was
compiled separately in its own namespace and compared against this implementation.
All 5,619 frames, 431,539,200 RGB565 pixels, ray counts and 337,140 callbacks matched;
13,038 ordinary simulation ticks retained exact authority. The 1,873 adjacent
ABBA/BAAB pairs had median candidate/reference 0.874540 (about 12.5% lower host
projection time), p05 0.779450 and p95 1.016816, with 124 slower candidate pairs.
Both modes occupy 25,932 bytes. Raw observations and source hashes are retained
in evidence/continuation-004/incremental-vs003. These are development receipts
with dirty-source hashes, not a retrospectively relabelled clean firmware run.

The pinned Xtensa compiler changes rayPrepared's static frame from 128 to 144 bytes;
prepare remains 176 bytes. That 16-byte local-frame increase is explicit. Complete
call depth, task stack high-water, physical cycle counts and displayed FPS are
unmeasured. No persistent buffer, allocation, task or task-stack allocation was
added. The smaller target object is not a linked application-size claim.


A later independent comparison keeps the actual Crown Return volume on both sides,
changing only the reference rayPrepared to authenticated final003 arithmetic.
It matches 8,148 frames / 625,766,400 pixels / 18,808 ordinary ticks and 488,880
callbacks across all three routes and full braked views. Its 2,716 paired trials
have median ratio0.881515, p05 0.772969, p95 1.039325 and 226 adverse pairs.
The complete source recipe, raw distributions, host identity and authority checks
are in evidence/continuation-004/new-geometry. The exact tested product was efa7d68e;
this counterfactual is explicitly separate from original-source retained-geometry
qualification. Neither comparison measures the new scheduler policy physically.
