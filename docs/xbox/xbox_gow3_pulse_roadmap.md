# Arara — God of War III: save states and Pulse sessions

Status 2026-12-05: **roadmap / not implemented**. Requested by the user.
Scope: native GoW III Remastered port on Xbox Series S UWP; one APPX, one library.
Do not advertise support, enable a capture action, or serialize a running game before
the respective gates pass. Normal in-game saves remain independent.

## Product contract

- After the embedded game is stable, offer a persistent Pulse session per game and user:
  return to library captures and verifies the checkpoint before releasing the guest;
  selecting the game resumes exactly that checkpoint in a fresh runtime.
- Provide an explicit exit without capture, confirmation before discarding a session,
  visible status/progress and understandable rejection reasons. Failed capture must
  leave the live game recoverable or offer an informed normal exit; no silent data loss.
- Save state (explicit checkpoint / load) is a later capability of the same capture
  engine, not an alias for normal game saves or a suspended host thread. Keep manual
  slots distinct from the one consumable automatic Pulse session.
- Reuse existing Pulse archive/store, quota, publication/verification, notices and
  library UI where compatible. Existing implementation is Switch-specific at
  `PulseSessions::Save/Resume(Core::System&)`; introduce an engine-specific
  adapter and namespace/identity discriminator, not a fake Switch System.
- Fingerprint the original dump, linked/prepared image, exact motor revision,
  patches/settings, runtime schema and user. Never silently load an incompatible
  state or overwrite/roll back newer normal saves. Preserve old states for explicit
  discard or compatible migration; review existing Prune policy before sharing it.
- LocalState first; check external content can be reopened and verified. Follow
  existing Pulse budget: 20 GiB configurable quota, 1 GiB reserve, target <=32 MiB
  additional capture memory (measure on Series S). Stream in bounded blocks;
  no full RAM copy, no periodic capture, no gameplay capture workers.
- No host pointers, COM objects, HANDLEs, Vulkan handles, raw CRT/pthread objects,
  decrypted game files or shader-cache binaries included as a substitute for state.
  No publishing user checkpoints, dumps or saves in source control.

## Ordered milestones and acceptance gates

| Gate | Deliverable | Required evidence |
|---|---|---|
| G0 | Finish native boot, pause, cooperative stop and return, fresh second boot | Actual Series S gameplay, saves, render/input/audio; repeated return without app restart or leak |
| G1 | Inventory every reachable PS4 HLE resource and establish quiescence | Guest x64 safe points, all threads/continuations, no live host stack dependencies; complete producer barrier and explicit unsupported-resource rejection |
| G2 | CPU/memory and kernel state codec | Registers, RIP/RSP, flags, SIMD/FP, guest TLS, stacks, image/module layout, mapped/aliased/swap pages, allocations, permissions, logical handles, mutex/cond/semaphore waits, clocks and timers; restore into fresh stopped runtime; no memcpy of native contexts |
| G3 | Device and service serialization | GPU idle + authoritative guest readback, logical GPU state/resources rebuilt from existing caches, pad state, audio logical queues, open file offsets and save mount identities, decoder/dialog and other HLE continuation contracts; reject unsupported live states |
| G4 | Integrate storage and library | Existing archive/store with engine discriminator and versioned sections, atomic publish, verify, quota, corruption/incompatible rejection, preserve normal saves and previous valid checkpoint; consume automatic session once after successful restore |
| G5 | Series S Pulse resume | Restore same frame/game progression, input/audio/saves after return and fresh launch; repeat cycles, cold app restart, USB re-open, injected I/O failures, low-memory rejection and measured capture/restore latency/headroom |
| G6 | Manual save states | Explicit save/load slots via the verified codec; preserve automatic Pulse semantics and normal saves; test multiple slots and compatibility failures |

The guest executes native x64 code through the existing loader. Arbitrarily suspending
OS threads or copying host thread stacks cannot provide portable resumability. First
establish safe guest/HLE boundaries with logical continuations; refuse unsupported
states rather than restoring partially. GPU pipelines and host devices are recreated,
not deserialized as opaque driver objects. Temporary swap is not a save state.

## Development rules

G0 is the current priority. Do not start implementing capture before its prerequisites
are understood; inventory and design can proceed in parallel without changing boot.
No compilation, link, packaging, PR or CI-triggering ref update without explicit
user authorization. Static review only; record build/hardware NOT RUN.
