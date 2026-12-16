# Detroit: Become Human — isolated Arara hub integration

## Scope and source lock

Branch: `integration/ps4-detroit-hub`. Base is the central-hub/Xenia handoff
`feature/xenia-on-hub-20261216` at `39983c004ac1796e5b524fed9fc68fd82401ec78`.
The earlier `integration/ps4-runtimes` branch was built on main, which does not
contain the universal hub; its ABI review remains useful but its ref is unchanged.
No merge or release is authorized by this integration.

The only supported prepared-game candidate is Detroit PS4 CUSA08344 1.00. The
worker is the actual XStation standalone UWP XAML host, derived at build time
from `uaibrain-lab/XStation-UWPtest@15a9b07c0ac02fa0451af4c69fdda216717898d6`,
not the PC game. XStation's own host performs ABI version 1 validation, runtime
initialization, swapchain attachment via ISwapChainPanelNative, gamepad input,
rumble, text input, environment and driver setup, and the native runtime's
guarded-image verification. Its GPL-2.0-or-later source and notices must accompany
redistribution under compatible terms.

## Launch

Place your own compatible prepared files in the **internal** app storage:

```
LocalState/games/CUSA08344/
  GameBoot/boot-linked.bin
  GameBoot/content.bin
  GameData/
```

No fake-PKG reader, preparation keys, original title files, executable image or
copyrighted game assets are bundled. The library sees one entry, verifies the
known boot image SHA-256 (not every data byte), and refuses launch if the runtime
was not built/staged. No other PS4 title, external USB game or developer-storage
game is admitted by this first integration.

Play queues a one-use request with selected profile, stops the library presenter
and asks UWP to restart the same app. Before constructing CoreApplication or
starting any hub render/network workers, the next process consumes (deletes) the
request and enters the XStation XAML app in that new process. No runtime is
loaded into the live library process. Launch failures cannot replay forever;
normal launches without a pending request remain in Arara.

Worker files remain at `LocalState/ps4/profiles/<profile-id>/CUSA08344` (a
single default profile if universal achievements are not built). The
prepared game stays read-only; a generated local ICD points to the package's
title-specific Dozen. Defaults are seeded without overwriting existing save
data. The worker does not read XStation's mount table or kill other processes.
Hold Menu+View three seconds to request guest stop. It waits for the actual
entrypoint return before requesting a second restart back into Arara. If the
runtime never honors its closed callback, this is not yet a validated safe exit
or a guaranteed return. Do not force a restart while a save is writing.

## Windows build and package gate

1. Checkout the pinned XStation revision (tracked checkout must be clean) and
   follow its documented runtime/Dozen build procedure for CUSA08344 only.
   Stage the runtime using its `build/stage-runtimes.ps1 -Titles CUSA08344`
   and the actual CLANG64 MSYS root. The stage must include engine dependencies
   and the dependency-license tree.
2. In the Arara branch, configure the ordinary UWP preset with
   `-DJADYX_DETROIT_SOURCE_DIR=C:/path/to/XStation-UWPtest`.
   The option is empty by default; default Arara builds do not compile the worker.
   Build `jadyx` with the normal UWP toolchain.
3. For a local test APPX only, use the regular library packaging arguments
   plus `-DetroitStageDir <XStation runtime-stage> -DetroitSourceDir <checkout>`.
   The stager checks x64 PE headers and required ABI/ICD exports, prohibits
   overwriting different existing dependencies, copies only runtime dependencies,
   source defaults and notices, and publishes a readiness marker after staging.
   This does not prove binary equivalence to the pinned source: preserve the
   motor build logs and provenance. Do not package a stage from another build.
4. Test on an isolated Xbox Dev Mode install with backed-up LocalState:
   library entry, native initialization, actual frames, audio/gamepad, text input,
   save/load, Menu+View exit, clean return/relaunch, and engine switch.

## Evidence for this commit

- Linux C++20 prepared-library routing and one-shot request/profile tests PASS.
- Existing game-library regression PASS.
- Five Python synthetic PE/staging tests PASS (missing export, wrong
  architecture, collision rollback, identical dependency, permitted payload).
- Generator applied successfully to the exact pinned upstream host source.
- Isolated CI host gate configured to compile/link UWP on Windows; it does not
  package or deploy. Its result must be checked before an APPX is considered.

Not verified here: actual UWP compile/link result, stage with real built DLLs,
Xbox activation/restart, first playable frame, game completion, save durability,
full portal integration, cover art, native accomplishments/retrospective or
performance. This is a connected source-level integration, not a playable
Detroit certification.
