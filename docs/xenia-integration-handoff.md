# Embedded Xenia integration handoff — 2026-12-13

Development only. Do not package, publish or start CI from this handoff.

- Engine candidate: uaibrain-lab/xenia-canarytest@93ed049b434239a7c35c2674cd380c263dd7fb7a (branch handoff/xenia-20261213).
- Host candidate before this handoff note: e8e2b40d932c3fbda2ae8d754f29b64dd982e61b.
- Last successful motor build: https://github.com/uaibrain-lab/xenia-canarytest/actions/runs/49164290078 (older revision; 12 ABI exports and staging passed).
- Last host build: https://github.com/uaibrain-lab/jadyxtest/actions/runs/49164774021 (C4458 in library_session_game_options.cpp; fixed in 5a86aea29e40a2a37c4c088033771d532a0cfcdb, not rebuilt).
- Canonical integration remains untouched. Merge with the latest central branch, retaining unrelated platform changes.

## Outstanding gates

1. Host now reports GPU loss distinctly, refreshes CoreWindow surface for each library recreation, and only restores presentation after release success. Review native thread termination and failure paths. A failed release must not restore the host swap chain. Device removal recovery and second boot remain unproven.
2. Review per-game control/display settings, save durability and upload/library path. Save states/Pulse are not implemented by this handoff.
3. Consolidate exact engine and host revisions; batch the final intermediate compile/link and ABI/staging checks only after implementation review.
4. Console validation: launch, frame/audio/input, menu pause/resume, save/load, exit, second launch, cross-engine switch. No definitive APPX or console success claimed.
