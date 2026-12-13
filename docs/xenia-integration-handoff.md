# Embedded Xenia integration handoff — 2026-12-13

Development only. Do not package, publish or start CI from this handoff.

- Engine candidate: uaibrain-lab/xenia-canarytest@69f3fc3f229099b8638866c018979ef130f815a8 (branch handoff/xenia-20261213).
- Host candidate before this handoff note: e8e2b40d932c3fbda2ae8d754f29b64dd982e61b.
- Last successful motor build: https://github.com/uaibrain-lab/xenia-canarytest/actions/runs/49164290078 (older revision; 12 ABI exports and staging passed).
- Last host build: https://github.com/uaibrain-lab/jadyxtest/actions/runs/49164774021 (C4458 in library_session_game_options.cpp; fixed in 5a86aea29e40a2a37c4c088033771d532a0cfcdb, not rebuilt).
- Canonical integration remains untouched. Merge with the latest central branch, retaining unrelated platform changes.

## Outstanding gates

1. Host now reports GPU loss distinctly, refreshes CoreWindow surface for each library recreation, and only restores presentation after release success. Review native thread termination and failure paths. A failed release must not restore the host swap chain. Device removal recovery and second boot remain unproven.
2. Review per-game control/display settings, save durability and upload/library path. Save states/Pulse are not implemented by this handoff.
3. Consolidate exact engine and host revisions; batch the final intermediate compile/link and ABI/staging checks only after implementation review.
4. Console validation: launch, frame/audio/input, menu pause/resume, save/load, exit, second launch, cross-engine switch. No definitive APPX or console success claimed.

## Conventional saves and Pulse

The engine flushes dirty files at explicit NtFlushBuffersFile, native guest close, indirect file destruction and final kernel shutdown. These paths still need execution tests and are not a guarantee of durability for every storage device.

Pulse remains disabled. The desktop SaveToFile path ignores serializer failures, uses a fixed 2 GiB map, unconditionally resumes the guest and uses debugger stepping. RestoreFromFile terminates the title before validating identity and attempts to restore into the same kernel; embedded termination now joins the audio, GPU and dispatch workers. Both desktop paths are deliberately rejected for embedded sessions. Before exposing a save-state ABI, implement bounded serialization with atomic publication, a versioned title/revision identity, strict validation before mutation, and fresh-runtime restore with worker and device reconstruction. Validate same-title resume, failure recovery, and the effect on conventional saves before enabling Pulse.

Serialization foundation: ByteStream now validates ranges and string lengths before copying or allocating, including release builds; guest heap save checks the output range before altering page protection and propagates protection failures. Added regression tests (not run). These changes do not enable embedded SaveToFile or RestoreFromFile; safe-point capture, complete kernel serialization and fresh-runtime restoration remain unresolved.

Pulse storage foundation: version 1 envelope (128-byte canonical header), title ID, caller-provided content digest, exact engine revision, payload length (maximum 2 GiB) and XXH3 checksum. Writes stage in a unique same-filesystem directory, check all writes and flush before rename; failed publication never removes the previous snapshot. Validation returns an owning read-only mapping, not a reopened path. Checksum detects accidental corruption, not tampering. Regression tests cover replacement, wrong media/revision, corruption and truncation; not executed. The media digest producer, complete safe-point capture, fresh-runtime restoration and UI integration remain missing. No claim of crash-proof filesystem durability or working Pulse.

Media identity and strict kernel serialization: Windows SHA-256 streams a single file in 1 MiB chunks, denying concurrent writes/deletes during hashing. Test vectors added, not run. Full mounted media/patch/DLC identity is not implemented. Strict KernelState::Save rejects running guest threads until coordinated safe-point capture exists, propagates object and thread serialization failures, and uses bounded stream writes for count backpatches. This is a fail-closed foundation, not a functioning snapshot of a running title. Pulse remains disabled.

CPU capture foundation: opt-in volatile HIR capture barriers at PPC synchronizing instructions, exact x64 machine-code marker offsets, and a read-only probe of a caller-suspended native thread. No debugger stepping or native resume in the probe. Marker instrumentation defaults off and is not activated by the runtime. ARM64 has no marker consumer. ThreadSavedState is value-initialized to avoid serializing uninitialized fields. A marker match is only a candidate, not proof of restorable execution: whole-title rendezvous, outstanding native calls/APCs, GPU/audio/dispatch quiescence, full register coverage and restore semantics remain unsolved. No tests/build run.
