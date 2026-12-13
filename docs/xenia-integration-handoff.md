# Embedded Xenia integration handoff — 2026-12-13

Development only. Do not package, publish or start CI from this handoff.

- Engine candidate: uaibrain-lab/xenia-canarytest@1e3c7fb747bde7483175182ed91adbeb14b64750 (branch handoff/xenia-20261213).
- Host candidate before this handoff note: 5a86aea29e40a2a37c4c088033771d532a0cfcdb.
- Last successful motor build: https://github.com/uaibrain-lab/xenia-canarytest/actions/runs/49164290078 (older revision; 12 ABI exports and staging passed).
- Last host build: https://github.com/uaibrain-lab/jadyxtest/actions/runs/49164774021 (C4458 in library_session_game_options.cpp; fixed in 5a86aea29e40a2a37c4c088033771d532a0cfcdb, not rebuilt).
- Canonical integration remains untouched. Merge with the latest central branch, retaining unrelated platform changes.

## Outstanding gates

1. Review host presenter recreation, native thread termination and failure paths. A failed release must not restore the host swap chain. Device removal recovery and second boot remain unproven.
2. Review per-game control/display settings, save durability and upload/library path. Save states/Pulse are not implemented by this handoff.
3. Consolidate exact engine and host revisions; batch the final intermediate compile/link and ABI/staging checks only after implementation review.
4. Console validation: launch, frame/audio/input, menu pause/resume, save/load, exit, second launch, cross-engine switch. No definitive APPX or console success claimed.
