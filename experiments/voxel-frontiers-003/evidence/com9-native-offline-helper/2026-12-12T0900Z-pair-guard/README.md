# Native COM9 linked-pair admission guard

Independent custody check for the [matched-link preflight](https://github.com/techrote/CYD-WANDERER/commit/ac598dc44ddbcb2ea64abe29390444f29581657f). Checks target/package versions, matched tool manifests and qualification, one-source-file delta, distinct app/source identities, matching partition and bootloader receipt hashes, and archived app, ELF, map and resource-report hashes. Bootloader and partition hashes are receipt comparisons, not readbacks.

`python3 check_pair.py --self-test build-receipt.json scalar-app.bin` uses the [archived scalar DDA app and single authentic receipt](https://github.com/techrote/CYD-WANDERER/tree/ac598dc44ddbcb2ea64abe29390444f29581657f/experiments/voxel-frontiers-003/evidence/com9-native-dda-023/2026-12-12T0245Z). The lookup-side receipt is deliberately synthetic. Seven negative controls rejected.

After linking both real apps, run `python3 check_pair.py /absolute/out/control /absolute/out/lookup` and separately verify the candidate's parent/tree and ESP image header. HOLD until then and until approval. No renderer change, link result, FPS measurement or device operation this run.
