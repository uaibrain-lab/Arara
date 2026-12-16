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

## Integration onto the central hub — 2026-12-16

Branch `feature/xenia-on-hub-20261216`, created from `feature/universal-hub` (cb9ec6a) with this handoff merged in. The hub and `main` were not modified.

- Xenia host path is the handoff's: shared in-game menu (hold Menu+View for 1 s), focus/neutral-input pause policy, per-title `display.txt`, checked staging. The earlier instant exit chord is no longer used for Xenia; "Back to library" lives in the shared menu.
- Preferences (all global to Xenia, not per game): `xenia/arara-display.cfg` is the single record behind Settings > Emulators > Xenia. It now holds eight rows: image filter, sharpness, screen cropping, dithering (applied live) and frame limit, VSync, async shaders, anisotropic filtering (applied at the next launch). The in-game menu shows the same eight plus the HUD toggle, and writes every change back to the file. `display.txt` stays as the handoff's legacy record, and only seeds fields an old `arara-display.cfg` never stated. The global performance HUD preference decides the FPS overlay at boot and is saved when toggled in the menu.
- Texts of the Xenia pane and in-game menu exist in Portuguese, Spanish and English.
- Portal: Xbox 360 games (`.xex`, `.iso` tagged `.x360.iso`) no longer show Switch update/DLC/save tools; the page says plainly that updates, DLC and saves cannot be sent yet. The first-steps text mentions Xbox 360. GOD/STFS packages, title updates and save transfer for Xenia are not implemented.
- Library loop reads the CoreWindow surface on every iteration (handoff) and ends when the host window closes (hub).
- Staging keeps the handoff's PE verifier (full 12-export ABI, executable targets); the shared PE regression fixture now marks its section executable and lists the full Xenia ABI.
- The Xenia workflows only trigger on `handoff/xenia-20261213` or manually.

Verified here (Linux): Xenia staging tests (9), PE export tests, pause-policy test, Xenia display preferences test (eight rows, old files, cycling, round trip), GoW3 HUD test, portal page test (including Xbox 360 handling). Host build: CI run 49811405445 on commit a47a6a7e (UWP x64 compile and link, updater and portal HTTP tests; no APPX made) passed. Not verified: engine ABI build against `xenia-canarytest@2196f14`, anything on the console. `tools/xbox/tests/game-menu.cpp` needs Windows (`localtime_s`).

## On the central branch — 2026-12-16

Merged into `feature/universal-hub` at the player's request. Where this section differs from the ones above, it is the current state.

- Engine pin: `tools/xbox/xenia-source-revision.txt` = 2196f141f88001c61e5cb7d54d4831f87f855731. It was already built with the full ABI in run 49590808810 (the note above says otherwise). `gow3-integration.yml` now builds that pin, or restores it from the cache, and stages it with the host and the God of War III engine: run 49844276619 on b844c1db, green, and the run named in the roadmap for the final commit.
- A broken engine restarts the app into the library (`app/engine_recovery.*`) for Xenia and PS2 as well as God of War III: unhandled faults, `abort`, `exit` (Xenia's `FatalError`), a refused release. A Xenia release still running after 45 s counts as one. The engine's release keeps its own rule: it refuses rather than free a running guest.
- A bare `.iso` is not guessed. The library says to name it `.ps2.iso` or `.x360.iso`, or to send it through the portal.
- Open: everything on the console (first frame, speed, sound, saves, exit, second launch); packages (GOD/STFS), title updates and DLC; saves through the portal and on the drive; achievements; Pulse; per-game settings.

## The whole Xbox 360 side — 2026-12-16 (on the central branch)

Where this differs from the sections above, it is the current state. Nothing here has run on a console.

- Engine: `xenia-canarytest@feature/arara-complete-20261216`, pinned in `tools/xbox/xenia-source-revision.txt`. New optional exports: `set_profile`, `profile_ready`, `set_achievement_sink`, `set_notice_image`. It signs one profile in by itself, reports achievements, survives a title update meant for another edition and an unlock without its own interface, answers the game's message boxes and keyboard with their default when nobody can, and reads games and package data from authorized drives.
- Accounts: each Arara profile is an Xbox 360 account of its own (`X360::PlayerFor`), so saves are separate by profile.
- Games: `.xex`, `.x360.iso`, `.x360` (one package) and the console's own layout `<title>/<type>/<name>`, with its `.data` folder. Names and icons come from the package or the executable. Discs and executables have no cover.
- Updates and DLC (`library/x360_content.*`): the package header decides what a file is and which game it belongs to; another game's, a game, an incomplete or a split package is refused with a reason. Installing an update replaces the one before it. Removal never touches saves. Console page: `x360_content_page.*`; portal: the same list, kinds `x360` and `x360save`.
- Portal: packaged games go as one file (named from the header) or as a folder through the resumable folder upload; saves are downloaded and loaded as an archive, made the current account's, and the previous one is kept in `xenia/save-backups`.
- Drive copy of saves: `Arara/saves/xbox360/<title>/<player>`. A console whose profile has another name is offered the only player found there.
- Achievements: definitions and unlocks go to the local store under `xbox360:<title>`, with the play time, and a notice over the game.
- Limits: split DLC is refused; Pulse is impossible while the engine rejects embedded save states; Arcade packages without a licence may open as a trial; no per-game Xenia settings.

Checked: portable tests (packages, install, removal, save adoption, folder upload, page in three languages) and the Windows build of host, both engines and their staging: run 49881498521 on cf65fd4d.

Test package for one Developer Mode console: `Arara.Test.GoW3.20261216` 0.4.7.0, engines Eden, PS2, Xenia and GoW III, host cf65fd4d, engine ad868600, SHA-256 5da3cbd23089e48b14c717a920ad0515d7d86b4c80fd01b832924d81e7109774, run 49886260337. Not yet installed on a console.
