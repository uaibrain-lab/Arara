# PS4 runtimes — isolated Arara hub integration

## Scope and source lock

Branch: integration/ps4-detroit-hub, based on central hub/Xenia handoff
39983c004ac1796e5b524fed9fc68fd82401ec78. No merge, deployment or release.
The earlier integration/ps4-runtimes branch on main remains unchanged.

| PS4 title | ID | Prepared version | ABI | Boot/data folders |
|---|---|---|---|---|
| Detroit: Become Human | CUSA08344 | 1.00 | 1 | GameBoot / GameData |
| The Last of Us Remastered | CUSA00552 | 1.00 | 1 | GameBoot / GameData |
| God of War (2018) | CUSA07408 | 1.35 | 1 | GameBoot / GameData |
| Uncharted: The Nathan Drake Collection | CUSA02343 | 1.00 | 1 | GameBoot / GameData |
| Bloodborne | CUSA00900 | 1.09 | 2 | GameBoot109 / GameData109 |

The actual XStation UWP XAML host is derived at build time from the exact clean
checkout of uaibrain-lab/XStation-UWPtest@15a9b07c0ac02fa0451af4c69fdda216717898d6.
It performs native initialization, swapchain attachment, input, text dialog,
and engine-specific configuration. Four engines implement TLOU ABI 1;
Bloodborne uses its own ABI 2 and host structure. Engine DLL and Dozen are
selected by title ID, not by filename shared by several engines. GoW III
Remastered remains a separate native port. Preserve upstream GPL notices and
source availability on redistribution.

## Launch

Place your own compatible prepared files in **internal** storage:
LocalState/games/<CUSA-ID>/<boot folder>/boot-linked.bin and content.bin,
plus the corresponding data folder. Bloodborne also requires boot-memory.bin,
patches.bin and patches-540p.bin in GameBoot109, all matching the pinned
preparation recipes. Each candidate uses the exact expected boot SHA-256;
the additional Bloodborne guard/patch inputs are also checked. This does not
hash each game data asset. No original game binaries, keys, packages, or
prepared patch payloads are bundled. The catalog skips guest data and exposes
one entry per title only if its expected layout exists.

A launch request contains the title ID and selected universal profile.
It is consumed before starting normal Arara or XAML; the new process verifies
the prepared image, picks Engines/<CUSA-ID>, and runs the real upstream host.
Missing per-title staging disables Play for that title. A stale or malformed
one-shot request is deleted, so crash recovery cannot continually replay it.

Saves/configuration/cache live at LocalState/ps4/profiles/<profile-id>/<CUSA-ID>
(default profile if universal achievements are not built). Source-controlled
defaults seed new profiles without overwriting existing configuration.
Detroit supports a profile-local ICD; the other pinned engines expect a
generated dzn_icd.x86_64.json in their prepared game folder. Preserve an existing
different manifest as .arara-original; do not modify guest data. Uncharted's
existing trimmed-assets marker determines runtime mip-skipping. Bloodborne
must use layout 109. No external/developer/USB launch or XStation mount table.

Hold Menu+View three seconds to request guest shutdown. The worker waits for
its actual entrypoint return before requesting restart back to Arara.
If a runtime does not honor the closed callback, safe exit is not yet verified.
Do not force restart while a save is writing.

## Windows build and package gate

1. Checkout the pinned source (tracked files clean). Build each desired runtime
   and its own Dozen under XStation's documented procedure. Stage using
   build/stage-runtimes.ps1 and the appropriate -Titles selection. Include the
   actual CLANG64 dependencies/license tree. A subset of the five is supported.
2. Configure Arara's ordinary UWP preset with
   -DJADYX_DETROIT_SOURCE_DIR=C:/path/to/XStation-UWPtest (legacy option name).
   Empty by default; a standard Arara build does not compile this worker.
3. For an experimental local library APPX, use regular package flags and
   -Ps4StageDir <stage> -Ps4SourceDir <checkout> (legacy Detroit flags also
   accepted). Stage validates x64 PE and title-appropriate ABI/driver exports,
   mandatory pinned defaults, dependency collisions and licensing. Publishes
   PS4-Native-Dependencies.json and each engine's readiness marker only after
   successful staging; abort rolls back new files. Synthetic tests verify
   structure, not binary provenance, so preserve actual runtime build logs.
4. On an isolated Xbox Dev Mode installation with backed-up LocalState, verify
   each title's boot, first frames, audio, gamepad, dialogs, saves, stop/relaunch,
   switching titles/profile, and performance before any release.

## Evidence and limitations

- Linux C++20 tests: all five layouts, catalog names/versions and native routes,
  per-title readiness, single-use launch records, profile isolation PASS.
- Existing portable game-library regression PASS.
- Eight synthetic PE/stage tests PASS including all five, mixed ABI and
  Bloodborne layout rejection, dependency collision rollback and architecture.
- Generator applied to exact pinned host source; isolated CI configured for
  Windows UWP compile/link (no APPX/deployment).

No real runtime DLL staging, Xbox execution, actual performance, game completion
or save durability is certified by these tests. Uncharted's collection entry
does not certify all three campaigns. Portal import, art, native achievements,
and retrospective integration remain to be validated. This is a source-level
integration, not a playable PS4 certification.
