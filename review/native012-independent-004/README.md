# Native012 independent exact-source inspection

This isolated review closes the fresh direct-donor reconstruction gap for frozen product `38d90e7ac1bfb149c77f94e0fc65c147fb64da58`, tree `324b217bfb0af8ada7effcba2d9a454e6ddd99a0`. It downloads the exact evaluation artifact16471579701 and Windows artifact16474080015 from run48683779544; validates complete inventories and outputs; independently applies the packaged complete patch directly to donor `8a5cab55e814993361ba0aa3724746eacaa110a4`; compares all materialized source bytes with the frozen reconstruction recipe; and recomputes firmware/browser input fingerprints.

No compiler, product test matrix, browser, native executable or board is run. The firmware image/table parser is the independently authored Voxel verifier from pinnedf64, authenticated by its complete SHA-256 before import. Its standard-format routines are separate from the Native012 package builder. ELF sections/symbols, app-embedded ELF hash, actual embedded WASM, native PE identity, retained boot/partition components, launcher targets and existing Win32 proof bindings are checked without rebuilding.

The workflow publishes [RESULT.json](generated/RESULT.json), full package inventories, source input populations and reconstruction logs. [MANIFEST.json](MANIFEST.json) binds the small evidence files. The expected published identities are copied from the specialist's durable final receipt and serve only as frozen comparison targets; fresh downloads and fresh source reconstruction determine PASS.

**Physical acceptance NOT RUN / Draft / HOLD. Product source remains unchanged.**

## Retained reviewer correction

Run48690277429 reached the frozen reconstruction script but failed when its shared clone tried to use a partial/promisor donor repository: upload-pack disabled lazy fetching of a missing object. This was the review's donor materialization boundary. The retry fetches the complete object population for exactly the same pinned donor before using the unchanged reconstruction recipe. All source checks remain. The failed artifact and concise error record are retained in `reviewer-adverse.json`; no product change is involved.
