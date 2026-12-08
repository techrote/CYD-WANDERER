# Recovery and evidence boundary

Mission started 2026-12-08 at 21:12:55 UTC. The local executor became disconnected, then failed with an HTTP 502 gateway error around 21:30 UTC. Main remains `c6e517f8e944f3591f6745862ce76149a28e50f5`; predecessor evidence remains `bbc8293f35d3035cc28ba1631884af53911c07aa`, tree `68c6e747cd3d9a570f9655adc0526e970a73049c`; actual prior delivery remains `f6bffcf0a5f635e6dd6e3819a9bf587491f6a629`, tree `eda7ee378e5e1bebbce38fc41a8dac0df15f140d`.

Local checkpoints `37746ce` and `004401f` were created before the outage. Ordinary Git push could not authenticate, so those local commit objects were not published. Recovery creates new explicitly identified Git commits from the preserved predecessor and recorded edits. It does not pretend that the local commit objects or their hashes were transferred.

Before the outage the original 19 baseline files and all 299 predecessor experiment files were verified unchanged, original 004 reproduced successfully against exact donor 8a5cab55, and the predecessor native suite passed. Local new-mode tests produced substantial passes, but flight keyboard release, a Sideworld capture calm-setting mismatch, full target builds and final browser/package qualification remained open. These are development findings; final claims must point to completed exact-source CI and artifact receipts.

Adverse events retained in this account: PlatformIO telemetry attempted an unsolicited connection and automatic approval review stopped the build. The retry disabled telemetry, but shared workspace exhaustion interrupted cached dependency copying and capture. A Mesa source tail truncated during a failed write was restored and strictly compiled before the executor failure. A stale system Chromium launcher pointed to a missing binary; another available Chromium runtime and Firefox were subsequently used for preliminary checks. No physical board, serial port, reset or flash was attempted.

Three original specialists remain assigned; no fourth worker, schedule or Codex session is used. Main, PR #1, PR #2 and all read-only donor repositories remain unchanged.
