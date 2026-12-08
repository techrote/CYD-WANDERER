# Actual native gameplay recordings

These recordings come from the same C++ mode simulation/render implementations
used by the evaluator and firmware, driven by ordinary Input values. No camera
track, direct progress mutation or JavaScript terrain imitation is involved.
Recording samples are taken at 10 frames per simulated second from fixed60Hz
ticks. Video cadence does not measure displayed board FPS.

`aviator/` contains all three flight courses. `aviator/evidence/*-video.json`
records scene, seed, frame/tick counts and ffprobe metadata; the associated source
receipt also binds the original artifacts. The browser package copies those
receipts alongside these videos. A course recording includes neutral completion
frames beyond the native completion witness.

`isometric/` contains the completed survey route, slow motion and stable idle
recordings, plus exact ordinary-input JSONL traces and the original source/media
receipt. That receipt preserves its original repository-relative artifact paths;
the files here are byte-identical copies. Native route replay checks state and
render hashes independently of the waypoint authoring fixture.

Sideworld's native gameplay, descent/ascent and slow-camera GIF sequences remain
in `sideworld/evidence/`; the browser distribution includes them under
`media/sideworld/`. Lossless PNG atlases and raw render hashes, rather than lossy
MP4 pixels, are the image correctness evidence. Every distributed copy is bound
both to its package manifest and its exact committed source/artifact file.
