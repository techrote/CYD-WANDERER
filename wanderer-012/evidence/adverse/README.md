# Preserved qualification findings

The first complete recovered 012 candidate is `3ce5fb5270d10e960b92a89074423d6a40e93ca5` (tree `870142d1db1e8534ff603c47f7c6a4d76b640413`). Runs [48678775373](https://github.com/techrote/CYD-WANDERER/actions/runs/48678775373) and [48678837812](https://github.com/techrote/CYD-WANDERER/actions/runs/48678837812) passed the WASM build, Linux Firefox and Chromium ordinary-input execution, actual gameplay recording, ASan/UBSan/leak checks and moving forest comparisons. Both Windows browser jobs failed while applying the complete reconstruction patch, before any browser execution. Native and target packaging were consequently skipped.

`48678775373-windows-reconstruction.log` preserves the actual failed Windows Firefox job, including checkout identity and patch rejection. The donor reconstruction already disables automatic line-ending conversion, but the outer Windows checkout converted the complete patch context. The follow-up adds a local `wanderer-012/.gitattributes` LF contract without changing global Git configuration or any qualified 011 file. The next hosted Windows execution must verify this diagnosis; this failure must not be counted as a Windows runtime result.

The workflow previously triggered once for a push and again for its open PR. The follow-up retains push and manual qualification and removes the duplicate PR trigger. This avoids duplicate equivalent campaigns while keeping commit checks attached to PR7.

The lost executor also produced a killed `cc1plus` process, and parent review encountered one local Firefox page crash amid severe host memory pressure. The raw local files were not durably published before executor loss. These events are retained as limitations, not as established product failures or proven memory-pressure causation. Parent hosted Windows and Linux Firefox review of frozen 011 (run 48677977475) passed the same VIEW sequence and independently reproduced the fine-steering zero-turn defect.

Physical device acceptance remains NOT RUN.
