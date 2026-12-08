# Exact-source flight media review: 3a851530

**Disposition: software media PASS; physical acceptance NOT RUN.** This review concerns source **3a8515308dca8377aa9d3e894c9e65fe1e55ff52**, tree **adc38218988eaed51472ffba251e2d080874919b**. The [actual media job](https://github.com/techrote/CYD-WANDERER/actions/runs/48186818200/job/147905739211) completed successfully. Full release/package qualification remains a separate parent-owned claim.

The recorded game code is the previously reviewed 114f3f3 production implementation. This source adds host recording evidence and corrects the finish-hold bookkeeping described in [recording-boundary-review.md](recording-boundary-review.md). Every new native frame sequence and frame count matches the corresponding 114f3f3 recording hash. Eight H.264/MP4 files nevertheless have different byte hashes; the idle clip is byte-identical. No deterministic encoding claim is made. The current files each have their own complete byte/SHA-256 receipt in [3a85153-media-review.json](3a85153-media-review.json).

## Complete flight coverage and timing

The five new courses and one single-contact Basalt journey use actual Engine controller events and real game state. Each finishes all five objectives, lands and records another 120 simulation ticks. All six have zero terrain/boundary contacts. Every frame CSV passed independent schema, contiguous frame-number, exact tick-stride, count, finite-value and recomputed native sequence-hash checks. FFprobe independently read each actual MP4's H.264 codec, native 320×240 dimensions, frame rate, frame count and duration.

| Recording | Actual simulation window | First / last emitted tick | Frames | Encoded fps | Encoded seconds |
|---|---:|---:|---:|---:|---:|
| Basalt Crown, keys | 0–2703 | 1 / 2703 | 1352 | 30 | 45.066667 |
| Lantern Archipelago, keys | 0–3939 | 1 / 3939 | 1970 | 30 | 65.666667 |
| Aurora Escarpment, keys | 0–4023 | 1 / 4023 | 2012 | 30 | 67.066667 |
| Cinder Transit Works, keys | 0–3964 | 1 / 3963 | 1982 | 30 | 66.066667 |
| Summit of Quiet, keys | 0–3589 | 1 / 3589 | 1795 | 30 | 59.833333 |
| Basalt Crown, one contact | 0–2741 | 1 / 2741 | 1371 | 30 | 45.700000 |
| Aurora slow yaw | 1–721 | 2 / 721 | 720 | 60 | 12.000000 |
| Summit pitch extremes | 1–601 | 2 / 601 | 600 | 60 | 10.000000 |
| Basalt stationary hover | 1–721 | 2 / 721 | 720 | 60 | 12.000000 |

Cinder has one final unsampled simulation tick because the movie samples every second tick. Its endpoint is explicitly reported independently from its last captured frame. The other complete journeys finish on a captured tick. The three probes exclude their one initial cruise-stop setup tick from the recorded window. These are accelerated simulation and encoded playback durations, including each journey's two-second finish hold; they are not measured human play times or device LCD cadence.

The slow-yaw probe changes all 719 adjacent frame pairs and has no zero-yaw increment. The stationary probe changes no frame. The new recorder's exact simulation-window and sampling assertions passed; the formerly unrecorded extra hold update is absent.

## Actual turn, approach and descent

![Actual Basalt approach, eight decoded recorded frames](3a85153-basalt-landing-motion.png)

This is an eight-frame selection from the actual Basalt keyboard MP4, not a reconstructed camera path. It preserves each 320×240 frame's native size in chronological row order. The image pixels are FFmpeg-decoded, lossy H.264; native RGB565 hashes and poses are retained separately in the frame CSV and JSON.

The selected frames span simulation ticks 1983–2553. The craft begins beside the rust inspection face at about altitude 28, turns from heading 155 degrees toward 236 degrees, crosses the stepped basin and then stops horizontally near x24.09/z85.71. The final two frames show stationary descent from altitude 18.69 to 11. The final sample has clearance 3, speed 0 and an active landing hold 16/45. Actual objective completion occurs later, after satisfying the required hold.

The visual review finds a coherent change of heading, terrain-relative travel and stationary final descent. The lowered stepped outer rim, cool lane and rust foreground remain distinguishable through the turn. The actual landing pad becomes visible along the approach. Close faces can occupy much of the view, as expected for this canyon; they do not show the previous uniform purple exterior wall.

The target altitude and hold cue help explain the transition from inspection to landing. The landing cue's hover instruction is a requirement; actual stopping is visible in the speed readout. Human touch precision, unaided novice discovery, comfort and LCD contrast remain unmeasured. No additional game or rendering change is selected from this scoped review.

The retained contact sheet is 294,637 bytes, SHA-256 **81349aa3f399f7480143ad39d4727b810373db843f004993ab0991a7307e6217**, Git blob **a939abd9ab39b7a3a1a046ab5a5e6d3b82e91713**. The JSON records its exact selected frame indices, ticks, poses, native hashes and source MP4 hash.

## Independent Sideworld recorder review

The flight specialist independently reviewed the full-stage Sideworld recorder and pipeline before execution, then checked the successful emitted receipts from the same media job. Reviewed source blobs are **4c564960054e494c0c95814e4f9489436106ca86** for the recorder and **eac0f68f0aa2ae10a07928c47aa4a99e465855a0** for the pipeline.

The recorder streams bounded RGB565/RGB24 rows and replays qualified CSV input through Engine keys. It checks every authoritative position and progress value against that CSV. It includes the initial frame, every even simulation tick and the final completion frame if that final tick is odd. The pipeline guards Git/source, trace and recorder-binary identities, requires successful recorder and encoder exits, and uses FFprobe's decoded frame count.

| Whole stage | Input rows / simulation ticks | Recorded frames | Simulation seconds | Encoded seconds | Final position | Objectives |
|---|---:|---:|---:|---:|---|---|
| Scene 3 | 3768 | 1885 | 62.800000 | 62.833333 | x470.062103271, y66, z−66 | 3/3, complete |
| Scene 7 | 4615 | 2309 | 76.916667 | 76.966667 | x502.119903564, y70, z−70 | 3/3, complete |

Both actual decoded movie counts equal one plus the ceiling of the simulation tick count divided by two. The 1/30-second and 1/20-second encoded boundary overheads agree with the reviewed initial/even/final sampling. Dimensions are 320×240 and both nominal/average rates are 30/1. The final z=-y mapping agrees with the actual Sideworld status implementation.

The earlier 32687be0 media job failed its strict compiler gate on an attributed FILE-deleter function-pointer type. The correction uses a small noexcept closing functor; no warning suppression or controller change was introduced. That failed source is not relabelled as a successful movie delivery.

## Limits

This review independently reads actual source and successful Actions log/preview output. It is not an independent extracted-package download, a human full-length interactive playthrough, a physical FreeRTOS/DMA qualification or an owner's display/comfort acceptance. Those claims require their separate receipts. The selected software recordings, frame coverage and source bindings are accepted for the Draft/HOLD evaluator.
