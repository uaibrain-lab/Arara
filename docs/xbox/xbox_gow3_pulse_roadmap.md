# Arara — God of War III: native lifecycle, Pulse and save states

Updated 2026-12-15. Xbox Series S Developer Mode, UWP, one APPX and library.
**Current priority: G0. Pulse and manual save states are planned, not implemented.**
A gate is complete only when its acceptance evidence exists. Code written, module
tests, DLL linking and hardware gameplay are separate evidence levels.

## Current state (2026-12-15) — read this first

This section supersedes everything below it about NX stop, sticky save failures
and mutation leases of open files. The dated round notes are history.

### Terminal stop (G0.1)

The NX design (revoking execute permission, recovering from the faults) is
**removed**, with its build flag. `src/runtime_stop.c` now does this:

1. Seal save admission, publish the stop flag, cancel semaphore waits.
2. Pause each registered guest thread for microseconds and read its RIP. In
   guest code, no host frame exists above its innermost armed boundary, so it is
   resumed in that boundary and returns to its own owner. In host code it is left
   alone and caught on its next return to the guest.
3. Repeat until no thread is inside a guest entry or callback. The host calls
   `gow3_uwp_request_guest_stop` until it returns 1.

A thread that calls any import after the stop leaves at the call itself: the
loader binds every imported function through a gate (one compare and a jump) that
takes the same boundary before a host frame exists. Step 2 is for loops that never
call one. Looking alone was not enough: a loop around a short import is nearly
always seen inside the host, and stops took up to 5 s. An evicted callback also
kept a raised priority on its way back to the guest and could starve the host
window; its priority now returns when the callback ends.

This covers loops that never call an import. It uses SuspendThread,
GetThreadContext, SetThreadContext and ResumeThread (the managed-runtime hijack
pattern). It does not terminate threads, unwind host frames or abandon locks. The
older rule "no arbitrary suspension of OS threads" still holds for host code:
nothing is redirected there, and the coordinator takes no lock while a thread is
paused. Canceled lock and semaphore imports leave directly.

While stopping, guest errors caused by canceled waits no longer change the exit
status. An access violation in original guest code ends the session with a
negative status instead of crashing Arara. Faults in host code and stack overflow
are still not contained.

### Saves and exit (G0.2)

- A writable file outside a save (log, cache) no longer blocks the exit.
- A failed write, flush or publication affects only its own save: the game gets an
  error, the stage is discarded, the last committed generation stays, the next save
  works. Before, one failure disabled every later save and the library return.
- A crash during a save no longer refuses the exit forever.
- If the game never closes a save, the pending-exit notice offers "Y  Sair mesmo
  assim" after 10 s. Only the uncommitted stage is lost.
- Superseded generations are pruned under the writer lock: the current one, its
  parent and at most one more remain.
- Renames across mounts (EXDEV) and trailing dot/space aliases are rejected.

### Second boot (G0.5)

- Direct memory size was cached from the first boot. It now follows the resolution
  chosen for each session.
- Cached `SPARTAN_*` path pointers dangled after the environment was restored.
- Other `static` developer knobs in the renderer are still read once per process.

### Input (G0.4)

Menu and View stay hidden from the game until both are released after the Arara
chord. The host retries the chord if the overlay is busy instead of losing it.

### Host integration (G0.1, G0.3)

- The isolated branch contains the central hub (`6ab83ad7`). Only the GoW III files
  differ from it. The old parallel PS2 line of this branch is out of the tree.
- The library now launches the game. Until this round every version refused it: the
  launch gate returned "unsupported" for native ports, and validation asked for
  Switch keys. It now needs the staged engine and a valid dump.
- The executable is linked with `/HIGHENTROPYVA:NO`: guest stacks must lie below
  1 TiB, and the executable decides that, not the DLL.
- Loading progress and the performance readout draw inside Arara (Portuguese).
- Found in the central hub, fixed here: `stage-embedded-xenia.py` imports
  `verify_core_exports`, which `stage-embedded-ps2.py` there no longer defines.

### Arara Portal (G0.3)

- The God of War III dump is sent as a folder (`storage/dump_upload`): resumable,
  staged outside the games folder, published whole. The title and the executable are
  checked first, so a wrong or encrypted dump is refused before the bulk is sent.
  PKG files are not accepted. Internal storage or Dev storage (D:).
- PS2 and GoW III games are listed and can be deleted, unless they are on USB.
  Memory cards and GoW III saves stay.
- GoW III saves are listed from the engine's committed generations and downloaded
  as ZIP. Restoring one from the portal is not implemented.
- Evidence: Arara run https://github.com/uaibrain-lab/Arara/actions/runs/49744084273
  (`004815ce`): host built; folder upload, resume after a dropped connection and after
  a restart, refusals, deletion routes and saves pass over real HTTP on Windows with a
  synthetic dump. Not run on a console, nor with the real game's size.

### Evidence

Engine `f6f7c6aa6add0fd85f700485c4f75979c99222d8`, Windows CI run
https://github.com/uaibrain-lab/gow3_xboxteste/actions/runs/49676649248
(clang-cl, production modules, no game data):

| Check | Result |
|---|---|
| Embedded DLL with the full renderer | compiled and linked |
| Synthetic game in the real loader: 30 boots ending by player exit, game exit, crash, crash during a save | pass; slowest stop 16 ms; handles 106 -> 106; private memory 2472 -> 2472 KiB |
| Same test: each boot loads the save the last one committed; memory is zero again; direct memory size changes between boots; 32 MiB paged out and back intact | pass |
| Boot, stop, release, rearm: 30 cycles | pass; slowest 31 ms; handles 95 -> 95 |
| Eviction: 50 sessions x 48 spinning threads on 4 cores | pass; slowest stop 16 ms |
| Save transactions with real I/O failures | pass |
| Semaphore lifecycle | pass |

Arara run https://github.com/uaibrain-lab/Arara/actions/runs/49683077987 (commit
`bbfd30b1`, that engine pin): the whole host application, Dozen and the packaged
engine built; staged together without DLL collisions; all ABI v1 exports present;
`jadyx.exe` DllCharacteristics 0x9140 (AppContainer, no high-entropy addresses).
No package was made or signed.

One signed test APPX, authorized by the owner on 2026-12-16 (no release, no deployment):
https://github.com/uaibrain-lab/Arara/actions/runs/49748212478, identity
`Arara.Test.GoW3.20261216` 0.4.5.0, engines Eden, PS2 and GoW III, SHA-256
`0ae8b92c7a8ee9876b88e80825564ca8b5dd857d64ce0e379d33372f07c7248a`. It packs the
verified binaries of runs 49744084273 and 49382381829 (PS2) and installs next to Arara.

Not covered by any test: renderer, audio, AV and pad teardown; the Arara window,
overlay and Menu+View chord. **Not done: any run on a console.**
`tests/run_embedded_win.sh` runs the module tests under Wine.

### Open

1. Console: that Xbox permits SetThreadContext inside the package. If not, only
   loops that never call an import remain, because of the gates.
2. Console: renderer, audio and AV teardown with the real game, then 50 cycles.
3. `stack_fail` (guest stack canary) still ends the process by design; the host then starts the app again
   ("A failure returns to the library" below). Not seen on a console.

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

## History: 2026-12-13 consolidated lifecycle candidate

Motor revision: `0de3c32fe631710de5fec337f62cf4fee3173317`. This candidate contains the successive G0
changes through checked synchronous exception recovery, swap failure handling,
cooperative save admission, thread admission, HLE native startup, per-descriptor
I/O serialization, and pager lock ownership. It is **not a validated G0.1 gate**.
The build script in this revision pins this exact motor.

Remaining concrete blockers: required pager operations that can leave host mapping
ownership inconsistent still fail closed; arbitrary guest stack/host-memory
corruption cannot safely recover in the same address space; terminal drain while
a guest retains a dirty save transaction needs a proven non-destructive policy.
Clean existing save mounts no longer retain mutation leases; first write-intent
or creation holds a separate lease until unmount. This conservative policy is
unvalidated and does not assume a pause in writes means a save is complete.
Explicit unmount now excludes in-flight path operations and open descriptors.
A rejected, not-yet-terminal exit becomes nonmodal, allowing the game to finish
saving or the player to cancel with Menu + View between stop attempts. Partial
NX arming remains terminal. Neither path has been validated on hardware.
Metadata and icon updates now use a flushed temporary file and replacement;
SaveDataMemory no longer truncates an existing file on open failure, and explicit
flush errors and path truncation are tracked. These are not a complete rollback
journal for arbitrary guest save transactions. SaveDataMemory range writes now
stage a full copy in bounded 64 KiB blocks and replace only after successful
flush. This costs an additional file-sized disk allocation per write and requires
Xbox timing, capacity and interruption tests.
Swap eviction now retains authoritative resident frames and tracks partial view
removal on failure; private-page release failure restores protection; alias
promotion read/integrity failures propagate an error before publishing a section.
Remaining mapping ownership failures and hardware validation still block G0.1.
No complete current-revision compilation or console run has been performed.
Do not enable the experimental NX path by default or claim a successful second boot
on the basis of source review. The historical Windows checks above remain historical.


## Critical audit backlog — 2026-12-13 (Claude static audit)

Audit baseline: motor 0de3c32; current source pin b76edff14fda8922a241325212bb35144a03e764 at this update. Host d42086836fabea978116b2637cd5eb5c1fb52dac. The audit did not inspect most GPU, VM, audio, save/file, synchronization or host menu code and did not compare upstream; do not treat unreviewed modules as passed. Confirm each finding at the live HEAD before modifying it.

| ID | Priority | Status / implementation and acceptance |
|---|---|---|
| STOP-001 | P0 | Open: cooperative stop can miss pure guest loops; add bounded progress/diagnostics, audit HLE waits, prove terminal NX safety before enabling it. No detached guest or forced thread termination. |
| STOP-002 | P0 | Source fix 66f2453 + regression 8ef2145: unknown low executable mapping disables NX, not cooperative cancellation; active save lease still defers. Test not run. |
| STOP-003 | P0 (NX) | Open: redirect rejection may become unhandled fault. Audit ownership, all entry boundaries and cross-page fetch; do NOT blindly regrant execution or skip locks. NX remains OFF until safe. |
| BOOT2-001 | P0 risk | Audit every release/rearm subsystem; verify clean state and ownership before second boot, include cross-engine cycles. |
| PAUSE-001 | Native pause validation for G0; engine pause deferred to G1 | Preserve the game's existing pause/menu button and resume behavior. Verify control routing, gameplay and audio while paused. Do not implement a duplicate engine-wide pause for G0 unless a concrete blocking defect cannot be solved by the native menu. |
| CLOCK-001 | Conditional G0 defect / G1 prerequisite | Do not virtualize clocks merely for the game's native menu. Fix demonstrated clock-related defects on Xbox suspend/resume if they block gameplay; defer a global checkpoint clock and timed-wait contract to G1. |
| UI-001 | P1 risk | Verify CoreWindow and presenter handoff; dispatcher completion before recreation, no arbitrary sleep as proof. |
| EXIT-001 | P1 | Contain explicit guest failures at proven entry boundaries; preserve negative failure status, never claim arbitrary stack/host corruption recoverable. Audit exit/abort paths. |
| THR-001 | P1 | Separate actual native termination from clean release; prove lock reclamation and no live owners before reuse. |
| TLS-001 | P1 risk | Verify low TLS slot contract across engines; consider lifetime reservation only after auditing all users and cleanup. |
| LOCK-001 | P2 | Source fix b76edff: nonblocking exit-menu coordinator acquisition; verify UI remains responsive under stop/pager load. |
| MENU-001 | P2 | Arara overlay for host actions and exit, consistent design and input ownership; preserve the game's native pause/menu control. Do not claim the overlay freezes simulation unless confirmed. |
| SAVE-001 | P2 risk | Safe retention only after durable publication and verified ownership; never delete ambiguous generations. Measure disk/latency. |
| SAVE-002 | P2 risk | Diagnose stuck leases/IO; do not clear failed accounting or override active writes unless quiescence and ownership proved. |
| ABI-001 | P2 | Reconcile HUD export with host and report capabilities truthfully; preserve other agents' HUD work. |
| ENV-001 | P3 | Session-scoped config; audit restoration on all paths; avoid process-global cross-engine contamination. |
| FOCUS-001 | P3 risk | Audit activation and suspend callbacks; do not leak menu requests into subsequent sessions. |

Execution order: (1) STOP-001/003, EXIT-001, THR-001 and save-safe cancellation; (2) BOOT2-001/TLS-001/UI-001/FOCUS-001 and ABI; (3) preserve native pause/menu input and host overlay/exit usability (MENU-001), address only confirmed blocking suspend/clock defects; (4) complete missing GPU/pager/VM/audio/AV/file/save/sync/upstream review and fix confirmed defects continuously, including SAVE-001/002 and ENV-001; (5) grouped current-revision build, isolated regression tests and staging; (6) hardware acceptance. Defer independent engine pause and checkpoint clock to G1. Parallelize independent source fixes but do not start Pulse before G0 passes. No repeated report-only rounds or rebuilding unchanged known-broken candidates.

Hardware acceptance targets: exit <5 s in normal exploration/combat/loading/cutscene (active durable save may defer explicitly); pause via the game's native menu for 10 min and resume without unwanted gameplay progression, input/audio failures or crashes (no requirement to freeze all guest clocks during native menu); 50 boot/play/return cycles, measure handle/memory deltas after warmup (target private memory within 64 MiB, no accumulating handles); 100 injected save-publication failures preserving old/new valid version; cross-engine launch and USB removal, Series S memory headroom, render/audio/input, suspend/resume. These are proposed targets, not measured results. A first consolidated user test is not the full soak certification.

## Scope correction — native game pause first

User decision: the game already provides its own pause menu. Do not spend G0 on duplicate pause ABI, global guest clock virtualization, forced guest suspension or a checkpoint barrier. Preserve and validate native pause; keep Xbox lifecycle suspend/resume distinct and address concrete stability defects. Engine-wide reversible quiescence is a G1/Pulse prerequisite, not a prerequisite for ordinary play and safe exit. This supersedes older historical notes demanding a custom pause before G0 acceptance.

## Mandatory execution order

Work on the first incomplete blocking gate. Do not implement later product features
as substitutes for earlier runtime requirements. Read-only inventory/design can run
in parallel; do not change the running motor for Pulse before G0 passes.

### G0 — Finish the native game integration (current)

| Order | Implementation work | Acceptance / exit condition |
|---|---|---|
| G0.1 | Finish terminal guest execution boundaries and NX coverage | All native entries, HLE callbacks, hooks/stubs, static/dynamic executable mappings and lazy pages accounted for. Safe owner-thread exit, no host frames/locks skipped; no late execution reactivation. Handle partial arming without false success. |
| G0.2 | Finish save-safe terminal admission and native worker drainage | File/save mutations cannot be interrupted; no timeout override; prevent new guest/HLE starts; audit AV callbacks, GPU/pager/service waits, owner locks, TLS and native handle joins. No orphan worker or live producer at release. |
| G0.3 | Close stack, address and ABI contracts | Verify actual 40-bit guest-visible addresses, committed stack sizes, TLS, calling conventions, imports and host policy. No silent fallback or impact on other engines. |
| G0.4 | Preserve native game pause/menu and host input ownership | Verify that the existing pause control opens the game menu and resumes normally. Host exit overlay remains responsive and does not steal or leak input. Fix actual suspend/resume failures if found. Independent engine pause/clock virtualization is deferred to G1 unless proven necessary for G0. |
| G0.5 | Complete terminal teardown and rearm review | Correct dependency order, failure retains ownership, all callbacks/resources closed, loader/VM/pager/TLS/session reset, return library only after verified release. Fresh second boot uses no stale state. |
| G0.6 | Integrated code review and candidate build/link | First resolve known basic-flow implementation defects. Then grouped build of latest engine and host, necessary free isolated automated tests, PE/import/export and dependency collision checks. Verify final pin and preserve PS2/Eden/Xenia. |
| G0.7 | Consolidated Series S validation | Only offer user test when integral linked candidate has no known basic-flow gaps. With specific packaging authorization: boot directly, play, audio/video/input, normal save, native pause/resume, confirm exit, return to library, second boot and repeated cycles; inspect memory and handles. No gameplay claim without hardware. |

G0.1 is first unfinished gate. G0.2/G0.3/G0.5 have partial implementations, not
accepted gates. G0.4 now validates native game pause rather than requiring a second pause implementation; the existing host exit overlay is not proof of simulation pause. Earlier DLL and synthetic results are useful engineering
evidence but do not satisfy G0.6 or G0.7 for the current candidate.

### G1 — Non-destructive checkpoint barrier

Implement the independent reversible engine pause/checkpoint clock here if needed for Pulse: inventory all reachable PS4 HLE resources and safe guest x64
continuations. Freeze all guest threads and producer activity without discarding
guest frames or retaining host stack dependencies. Define how to resume a live
game after capture rejection. Identify unsupported states (including active save
mutations, decoder callbacks and in-flight GPU work) and reject them explicitly.
Acceptance: repeated safe pause/capture-barrier/resume cycles; every thread,
continuation and producer accounted for; no unsupported live state accepted.

### G2 — CPU, memory and kernel checkpoint codec

Implement versioned logical records for x64 registers, RIP/RSP, flags, SIMD/FP,
TLS, guest stacks, image/module layout, virtual/physical mappings, aliases, swap
pages, allocations, protection, logical handles, synchronization waits, clocks
and timers. Define a fresh stopped runtime restore path, exact address/layout
compatibility or proven relocation; no copying native Win32 CONTEXT or host stack
as an archive format. Rebuild logical ownership and continuations.
Acceptance: round-trip controlled native guest execution, same guest state and
next observable progression, rejected corrupt/unsupported layouts, bounded memory.

### G3 — Devices and service checkpoint codec

Drain GPU work and read back authoritative guest data; rebuild logical graphics
resources/pipelines rather than serialize opaque driver handles. Capture pad state,
logical audio queues, file identities/offsets, save mount identities, and supported
decoder/dialog/HLE continuations. No rollback of newer normal saves.
Acceptance: complete round-trip CPU+memory+device state with valid audio, frames,
input and files; explicit rejection of any unsupported live resource.

### G4 — Persistent Pulse integration in Arara

Reuse the existing Pulse archive/store, quota, verification, notices and library
UI, with a GoW III-specific adapter and identity namespace. Do not instantiate a
fake Switch System or import PS2 CPU state. Stream bounded sections, publish
atomically, verify before terminal release, keep old valid checkpoints on failure.
Automatic session is one per game/user; consume only after successful restore.
Acceptance: capture-to-library and load-to-fresh-runtime transaction tests,
incompatible/corrupt checkpoint rejection, failed capture resumes live game or
offers informed normal exit, quota/reserve and independent normal save protection.

### G5 — End-to-end Pulse validation on Series S

Validate actual GoW III capture, return to library, resume at exact progression,
input/audio/render/saves, repeated sessions, cold app restart, USB reopen,
interrupted I/O and low-memory rejection. Measure capture/restore latency and
memory headroom against the product contract. Enable Pulse for GoW III only
after acceptance. No arbitrary host-thread suspension or simulated resume.

### G6 — Manual save states using the verified Pulse codec

Add explicit save/load slots with independent lifetime and identity. Saving a
manual slot resumes the live game after verified publication; it must not
automatically return to library. Loading validates before destructive transition
and preserves normal saves and automatic Pulse. Reuse the capture/restore engine,
do not write a second codec. Acceptance: multiple slots, repeat load/save,
failure recovery, incompatibility and hardware gameplay verification.

## Development rules

- No new integral builds while known basic-flow implementation gaps remain.
  The user's 2026-12-09 conditional authorization permits narrowly necessary
  intermediate compile/link/tests for a concrete blocker, or grouped validation
  of a sufficiently complete candidate; use free resources and isolated refs.
  Identify target, reason and expected evidence before running; report actual results.
- No canonical branch update, PR, deploy, release, signing or definitive APPX
  without specific authorization. Do not ask for partial manual tests.
- No asynchronous longjmp, TerminateThread, arbitrary suspension of OS threads,
  jumping across HLE/host locks, or falsely reporting a drain. Terminal NX discards
  guest execution only at proven boundaries and is not a resumable checkpoint.
- Keep ordinary in-game saves independent; no time-based bypass of active writes.
- Preserve other engines and coordinate shared host changes with the central agent.
- In each round report verified SHA(s), changed files, actual passed scenarios and
  outstanding blockers. Do not invent completion percentages.

### Terminal release follow-up

Guest-window teardown now records monotonic page and reservation cursors; a retry never queries already released addresses. Partial NX revocation continues within a failing range, and the synthetic regression case covers two regions in one registered range. Both changes require validation. The NX path remains experimental and disabled by default; arbitrary host corruption and permanently dirty save transactions remain outside the proven recovery contract.

Alias promotion now preallocates rollback storage and preserves a lazy private page when canonical mapping fails. Promotion is preflighted before destination replacement. Page-fault placeholder splitting re-queries partially split reservations and returns checked failures. Destination remap and protection rollback failures still fail closed; multi-page replacement is not fully transactional. No new build or console validation.

Guest mprotect now journals logical and actual OS permissions before changing them, restores earlier changes on partial failure, and may leave a swap view absent for lazy remapping while retaining its frame. GPU temporary protection retains its existing fast path. Discard reclaims unviewed resident frames. Non-recoverable protection rollback and multi-page replacement remain fail-closed. Not compiled or executed in this revision.

Fresh multi-page mappings now unwind their installed prefix on recoverable destination mapping/protection failures without overwriting prior guest mappings. Swap publishes disk ownership immediately after private release and splits placeholders lazily at page-in, tracking partial splits for retry. Existing mapped MAP_FIXED replacements and failed rollback itself still require fail-closed handling. No new build or hardware test.

Occupied mapping replacement now journals destination page identity and protections, retains direct and flexible backing until VMA commit, and restores the old logical mapping after checked detach/attach failure. Sparse unmap uses one transaction across the interval without reserving holes; batch unmap uses the checked notification path. GPU early-unmap rollback coordination and partial physical-block release across independent intervals remain to be reviewed. Snapshot memory overhead is potentially substantial for large committed private ranges; measure and bound before acceptance. If rollback itself fails, remain fail-closed. No new build or hardware test.

Guest VMA mutations and hook dispatch now share a transaction gate outside the VM table lock. Failed early GPU unmap re-registers the exact previous intervals; notifications have dynamic preflighted capacity and active-dispatch tracking for teardown. Occupied mapping journals are sparse; large unpinned private snapshots prefer existing checked temporary swap backing rather than duplicate RAM. If swap is unavailable the RAM fallback remains, so there is no universal peak-memory bound yet. Validate renderer callback reentrancy, disk pressure, and cross-thread ordering before gate acceptance. Partial physical release across independent intervals and full save-directory transaction protection remain open. No new compilation or execution.

Physical release now preflights metadata and journals all aliases across disjoint virtual intervals, detaching them as a single host transaction before committing the VMA and physical block tables. The renderer drains affected ranges before detach and re-registers them on rejection. Physical allocation shares the VMA transaction gate. Rollback failure remains fail-closed, and renderer reentrancy, concurrent guest access and memory pressure require execution tests. Save-directory transactions and genuine pause remain open. No new compilation or execution.

Embedded save-directory mounts now stage data and metadata together in private `.arara-save` generations. The current marker selects the committed generation; a checked dirty unmount publishes only after guest descriptors close durably, and failed publication retains the mount lease. Read-only mounts, search and dialog metadata resolve the marker; legacy saves are retained, logical deletion publishes a tombstone. Unpublished stages are invisible; clean stages are removed on normal unmount. Prior committed and abandoned generations are retained pending verified retention/recovery policy. Validate UWP filesystem semantics, path boundaries, external/import interoperability, disk use, concurrent I/O, and interruption at each publish step. No new build or hardware test; atomic durability on Xbox is not yet proven. Remaining G0: retention and interrupted-mount cleanup, safe terminal drain, genuine pause, teardown/rearm and grouped validation.

Save recovery now uses exclusive catalog writer ownership and explicit pending/publication-intent records. A later mount cleans only verified pending stages with no publication intent and no current-marker reference, while retaining legacy, previously committed and ambiguous generations. Delete uses the same writer lock, and mount rechecks the selected version after acquiring ownership. Fixed a stale 512-byte host-mount copy limit and serialized mount publication; sticky metadata I/O failure prevents dirty publication. No new build or console validation. Verify crash ordering, filesystem durability and cross-process locking before accepting G0.2; retention of older committed versions requires a separate policy. Next focus native worker/AV drainage and reversible pause.


### Audit implementation round 1

Motor 68aa0d4 and f12318f distinguish cooperative pre-entry/module-boundary cancellation (zero) from genuine positive loader errors. Host 11368bd accepts only an acknowledged zero status as normal return, dispatches queued CoreWindow events after successful release/rearm, and records pending stop duration/state beginning at 2 s and every 5 s thereafter. Host build pin b1cf6702 points to f12318f22574638d6e6a0afb76cf8eb07a861ad5. STOP-001 diagnostic progress and UI-001 dispatcher mitigation are partial, not accepted gates; no safe forced escalation, no confirmed pause, no GPU handoff proof. Unexpected positive and negative loader status must remain failures even if a stop was requested. No new compile or hardware test. Next: audit lock drainage, safe terminal boundaries and cooperative pause/clock domains; do not turn an arbitrary stack-canary failure into an unchecked jump.

### Terminal leaf safe points and lock drainage

Motor 88e3384, 77e61e5, f2e26b1 and 6bf9d25 implement a synchronous terminal safe point for direct guest sleep/yield leaf imports after native wait bookkeeping has ended. It selects the current armed callback before the loader/worker boundary; rejects unregistered threads, speculative fault recovery and unsafe VM lock scopes; it does not publish a fake successful guest exit or abort when no supported boundary exists. This reduces cancellation-ignoring sleep/yield loops even with NX OFF; pure guest computation/spin without an import still needs a proven mechanism. THR-001: owner-thread cleanup now attempts mutex and rwlock release independently, retaining the fail-closed drain gate if either fails. It does not forcibly unlock orphaned native locks. Host pin 0fd58f7 selects motor 6bf9d25c5920880740bb93502b39f0aa7dc4cdbb. STOP-001 and THR-001 partially mitigated, not accepted. Required regression: direct leaf cancellation on main, worker and nested callback; unchanged behavior without stop; unarmed callback and unsafe VM/fault scope reject redirect; injected lock release failure attempts both classes and cannot pass drain. No compilation or hardware test in this round. Next: audit cancellable HLE waits and AV shutdown dependencies, prove NX boundary coverage before activation, and close remaining native lock ownership defects. Native game pause scope unchanged.

### AV lifetime, callback reentry and custom file I/O

Motor a0ff04b, fc325d9, 0e2cb87 and 185db27 add resource-callback scope tracking and a per-player active-call registry for exported dereferencing APIs. Close now rejects an in-flight user rather than deleting a live object or waiting for a caller that may depend on a worker; orphan reclamation also checks active users. Registry locks are not held across API operations, callbacks or joins. Resource allocator/file callback reentry is rejected before acquiring player locks; event callback semantics are retained. AVIO now checks buffer/context allocation, frees the current custom buffer, passes a terminated filename, checks signed size range, validates reported read length and clamps seek without signed overflow. Host pin 38171ea selects motor 185db27ae54861a4712f422ca9ae2f8d8d84935b. These are source corrections only: no compile/runtime evidence. Required regression: close versus concurrent getter/source/start/stop; callback reentry into AV from allocator/read; event callback query; orphan drain after terminal stop; AVIO allocation failure and out-of-range callback counts/seek; cutscene exit, repeated AV sessions and memory. Raw pointer ABA on address reuse, arbitrary blocked callbacks, GPU/OS waits and pure guest loops remain open. Do not enable NX solely based on these changes. Native pause scope unchanged.

### Terminal GPU packet cancellation and strict retirement

Motor d253bce, 751e822, e8ac6c2, 6fe356d, f6aa0e0 and a2ef2fd introduce an irreversible per-Liverpool cancellation flag enabled only at graphics teardown after runtime_guest_stop_requested and runtime_thread_all_drained. CE/GFX/ASC packet loops, memory semaphore, rewind, register/memory and video label waits observe it. Pending guest-dependent waits no longer require a CPU producer that has already exited; nested coroutine frames are destroyed after completion; existing draw-preparation retirement and deferred actual GPU work remain intact. No fake guest fence values or forced native termination. The strict HostWorkRetired gate checks actual draw retirement, pending submits/commands, submit_done and processor busy through IRQ dispatch, independent of gameplay's idle preference. Motor 6922d8b additionally falls back to cooperative terminal stop if dynamic executable inventory cannot be collected before any NX revocation, retains save seal, and checks null exception records. Host pin c16c994 selects motor a2ef2fdfa53a9d9e81deca46625a3b2fdc1c3b30. No new build or hardware evidence. Required tests: terminal stop after guest drain with unreachable CE/GFX/ASC/VO waits; nested indirect submissions and delayed real GPU/copy work; no discard before guest drain; processor commands and final IRQ in flight; second boot. Remaining: pure guest CPU loops before drain, NX rejected redirect after revocation, synchronous device/pager/driver stalls, lock release failure recovery, fatal host paths, and full hardware validation. Do not interpret retirement of discarded guest packets as completion of gameplay. Native pause unchanged.

### Embedded semaphore terminal waits and fatal-error containment

Motor db3fd33, 668ab90, 02f7864 and 3a0b26f replace the embedded condition-variable fatal exit paths with owned Win32 auto-reset events, monotonic deadlines and bounded 20 ms wait slices. Registry ownership and token accounting remain under the semaphore lock; waits release that lock and recheck cancellation even without notification. Initialization/clock/wait errors return guest errors; a failed notification cannot strand a waiter indefinitely. Failed event closure is recorded and prevents unsafe rearm. Standalone pthread implementation remains unchanged. Added isolated gow3-sema-embedded-test (real module, synthetic stop flag and diagnostic stubs): eight cycles of signal, timeout, delete, flag-only cancellation without notification, release and reset. No Windows compilation or execution yet; this is a source-level mitigation of EXIT-001/STOP-001, not an accepted G0 result. Host pin d4bb863 selects motor 3a0b26f990bbd4540dbc9108a068996df7fee52f. Remaining critical blockers include pure CPU loops, NX rejected redirects after protection revocation, other fatal paths, device/pager stalls and failed lock cleanup. Do not redirect a corrupted stack or forcibly terminate a native thread. Native pause unchanged.

### Consolidated terminal lifecycle correction — 2026-12-14

Motor revision 8f52d6b5697c34b36f64ce2df6d8d1d55df4da97, host pin fd80e5e and host exception-path correction 1d90f90. This round addresses owner lock cleanup across all independent holdings (e7c5cda, 301655c, 4510c38); natural thread exit with outstanding locks now triggers explicit terminal failure instead of losing the owner, with checked worker TLS detach (acc6333). No false clean drain on native unlock failure. GPU queue entry/count publication now excludes the consumer and mapped queue count is atomic (960ac28, 7afec86). GPU hook allocation failure returns to the startup coordinator instead of process exit; embedded renderer publication is deferred (3d81cd3, b9eedf1, 8e8404f). Pager retains an owned native handle and reports busy rather than blocking indefinitely in the release coordinator (6a77f20); this does not guarantee cancellation of a stuck kernel I/O. Semaphore waits/polls now offer terminal safe points after releasing native resources (c71e695, 0e08080). NX boundary selection refuses to bypass an unarmed inner callback (2c6aae0, e288a49, 4789ea0, e676610); synthetic tests include cross-page pure CPU loops (80af499). Overlay toggle does not wait behind the renderer's ImGui lock (4859270). Host exceptional unwind pumps CoreWindow while keeping native worker and stop future ownership (1d90f90). No forced termination, arbitrary stack-corruption recovery or fake success. Native game pause preserved.

Consolidated CI started: isolated NX run 49208054950, DLL compile/link plus semaphore regression run 49208046889 (both in progress when recorded). These do not certify Xbox runtime. Production NX remains OFF. Remaining blockers: prove boundary coverage and safe handling of rejected NX faults after revocation, pure CPU loops with production cooperative mode, true driver/pager I/O stalls (not just coordinator polling), unrecoverable owner unlock/TLS errors, remaining VM rollback and stack-corruption fatal paths, real gameplay/exit/library/second boot. Do not report G0 accepted before evidence. Avoid repeated builds of this same revision; use exact CI outcomes to fix failures, then advance remaining source defects. Do not enable experimental NX merely because a synthetic test passes.

### Windows truncate compile gate — 2026-12-14

Motor 4c0da88d668e69c9b6027a01d3ab68a64ef9634d fixes the duplicate local status declaration in src/runtime_file.c, do_truncate_impl, reported by job 151380985748 (run 49208046889). Access translation error remains separate from resize/flush/close status; durability failure handling unchanged. G0.6 source fix only, compile/link not rerun. Isolated NX run 49208054950 passed; production NX remains OFF. STOP-001/003 and BOOT2-001 remain unvalidated. Native pause unchanged.

### Semaphore lifecycle negative regression (EXIT-001 / STOP-001 / BOOT2-001)

Motor bcc74e84eaba91c575c2f9cad5df54c35a0593dc extends the actual embedded semaphore fixture: flag-only cancellation must not authorize release/reset, creation is rejected during terminal stop, reset cannot skip release, and a fresh session rejects stale IDs while accepting a new semaphore. Windows execution remains pending; no build or console evidence. Native pause and NX default unchanged.

### Semaphore release gate and terminal-signal race — 2026-12-15 (STOP-001 / EXIT-001 / BOOT2-001)

Motor 96daaa0e986602c326491131eeffdba8f8aafdf5 requires successful module release before rearm, including empty sessions. Prior portable fixture evidence: fails on parent, passes on candidate; not rerun in this round. Motor f99f3059c5eb94d52819f23993006953475b6da3 cancels pending semaphore waits when sem_signal observes terminal stop before the coordinator seals the registry; cleanup signals remain accepted without granting tokens to those waiters. The Windows fixture models delayed observation of the terminal flag in the waiter. Source and descendant diff verified; Windows execution NOT RUN (local environment cannot resolve github.com and has no Windows runner). CloseHandle event-failure injection remains pending; do not infer host ownership validation or second boot from these changes. G0 remains open; native pause unchanged, NX OFF by default.

### Native semaphore close failure quarantine (STOP-001 / EXIT-001 / BOOT2-001)

Motor cca9903ad30bd77a8df914556a8357bbc121b583 rejects subsequent semaphore create/wait/poll with EIO after an ambiguous native event close failure, without rolling back a completed token acquisition or blocking cleanup signal/delete/cancel. Sticky failure still prevents release/reset, even with an empty registry; no blind close retry. The dedicated gow3-sema-embedded-test target alone defines GOW3_SEMA_TEST_CLOSE_EVENT, injecting failure on the actual module event and verifying rejected admission and release/reset. The test retains and closes its own deliberately unclosed event only after the negative assertions. Windows test execution remains pending; launcher ownership retention is not independently tested by this module fixture. No Xbox or full build evidence. Native pause unchanged and NX OFF by default.

### Partial swap initialization and native pager ownership (G0.1 / G0.2 / G0.5, EXIT-001 / BOOT2-001)

Motor dbe5e856c4bcab8a035f543c74bcf5648898ef10 requires the entire swap resource set before admitting swap access; an initialization failure leaves acquired file, section, or alias tracked for checked terminal release rather than forgetting resources after unchecked rollback. Reopening cannot overwrite partially acquired resources. Native pager thread close failure is sticky: return EIO, preserve started/ownership gate, never wait on or close that ambiguous handle again. Normal busy polling and successful join/close remain unchanged. Source diff verified; Windows runtime and fault injection not executed. Next: verify failure during each swap initialization stage and terminal resource release, including ambiguous close of swap file/sections, then inspect diagnostic watcher bounded join. This does not cancel blocked kernel I/O. Native pause preserved, NX OFF by default, no save changes.

### Diagnostic worker and terminal VM native release (G0.2 / G0.5, EXIT-001 / BOOT2-001)

Motor 61bf278068fbd112a5da0fefcb9202a573063b3f replaces the embedded diagnostic watcher's blocking pthread_join with native thread exit polling; busy returns EBUSY and retains path/thread ownership until actual OS exit and successful close. A failed wait/close is sticky EIO, and rearm requires a closed empty watcher. Terminal guest-window release now quarantines ambiguous native close failures on physical sections, swap file/section and swap alias unmap: subsequent release/reset fail without operating on potentially reused native values. Existing monotonic reservation release remains intact. Source diff and refs verified; no Windows execution. Acceptance: hold diagnostic I/O open and verify busy returns promptly with ownership; after thread exit, successful release/rearm; inject failed close/unmap and verify no second operation and no rearm. Next inspect terminal file I/O and owner cleanup (runtime_file.c) for concrete blockers, not a repeated build of stale revisions. No cancellation of stuck kernel I/O claimed; NX OFF, native pause and persistent saves unchanged.

### Descriptor exhaustion and read-only close failure (SAVE-001 / EXIT-001 / BOOT2-001)

Motor d01fe42481b459b94aa699f903a7bc705c8d87e6 reserves a guest descriptor before host open, preventing EMFILE from creating/truncating a file; reservations are separate from published descriptors and terminal cleanup refuses outstanding reservations. Failed CRT close is sticky even for read-only descriptors, preventing a false clean release; no blind retry. Source diff verified, Windows execution pending. Acceptance: exhaust guest slots, attempt O_TRUNC/O_CREAT and verify unchanged contents/no new file; release a slot and verify normal open; inject read-only close failure and verify release rejects. Next: runtime_file.c fd_close_serialized global table lock across fsync/close, move blocking I/O outside global lock while preserving per-FD ownership and mutation lease; alternative inspect path mutation error propagation. No full build, no console evidence, NX OFF and native pause unchanged.

### Serialized descriptor close without global I/O lock (SAVE-001 / EXIT-001 / BOOT2-001)

Motor 8eb68ae4cf70a4b7c43858aef791d4666d81c7f2 releases the global file-table lock during embedded fd_close_serialized fsync/close while holding the caller's per-FD operation lock. The used slot/path and mutation lease remain published until completion; file_closing rejects premature quiescent release, and unmount still sees the live descriptor. Close errors (including read-only) are sticky before dropping the lease or clearing the slot. Local isolated C/pthread harness using the two retrieved candidate functions and mocked I/O passed: independent descriptor close while flush is blocked, slot/path/lease retained, shutdown refused during close, sticky failure and no duplicate close. This is not a full module or Windows execution; Win64 actual I/O and save unmount concurrency tests remain pending. Next: inspect runtime_file_unmount_save publish callback under global table lock and preserve transaction ownership while reducing unrelated I/O lock contention; alternatively audit path mutation failure propagation. NX OFF, native pause unchanged, no build or console evidence.

### Save generation publication without global file-table I/O lock (G0.2 / SAVE-001 / SAVE-002 / EXIT-001)

Motor ffd1ee07ec7248b5b0fc2b14c94172e9c72cbe48 keeps mount lifetime exclusive, retains the dirty lease and marks the mount publishing while releasing the global file-table mutex during generation publication. Other descriptors can progress; path mutation/open admission still waits for mount lifetime, direct translation and dirty marking of the publishing mount reject, and shutdown uses a nonblocking mount lifetime acquisition. Mount table modifications now share that exclusive lifetime gate. A missing publication callback is an error for a dirty save; failed callback preserves its mount/lease; successful callback releases them. Local C11/pthread harness of the transcribed candidate unmount/dirty-mark functions, with mocked publication and SRW locks, compiled with -Wall -Wextra -Werror and passed: busy FD, missing callback, sticky failure, independent table access, exclusive mount lifetime, failed publication retention, successful publication release. This is not Windows runtime validation, full module build, or power-loss durability evidence. Next: audit native generation writer handle cleanup and terminal save service ownership; group known remaining basic-flow defects, then current-revision Win64 regression/link when appropriate. Native pause unchanged; NX OFF; no hardware claim.

### Save catalog writer ownership on native close failure (SAVE-001 / SAVE-002 / EXIT-001 / BOOT2-001)

Motor cf721c18fc145553a9ef8803b7381ac62e7664c8 centralizes checked writer close, retains ambiguous ownership without retry and blocks subsequent catalog acquisition/publication and terminal release after failure. Unmount propagates close failure without undoing a committed generation, or exposing an already-unmounted slot; mount rejection retains failed stage records. Delete checks close even after tombstone publication. Terminal save shutdown closes catalog owners before clearing session records. Local C11 harness (verbatim close/unlock helpers with mocked native APIs, -Wall -Wextra -Werror) passed empty, success, idempotence, injected failure, retained owner and no additional native close after failure. Full module and Windows not executed. Next: native save generation publication failure tests, verify file path aliases and cross-mount rename cannot bypass isolation; then prioritize unresolved pure guest stop and integrated validation rather than repeating checked-close patterns. NX remains OFF and native pause unchanged; no console claim.

### One central line, profile history and God of War III trophies — 2026-12-16

The hub, the PS2 staging branch and the GoW III candidate are one line. Run 49757997354 (host 2d19aed3, engine ca2d1e19) is green: portal page and game files, host compile, updater and portal HTTP gates, pinned engine, host and engine staged together.

Engine ca2d1e194d60c743df74f0d501e2f8c809ab8871 adds `gow3_uwp_bind_trophies_v1`: the host gives the trophy set and what the profile already earned, and the game is told a trophy was unlocked only after the host took it. `tests/test_trophy_bridge.c` covers refusal, retry, platinum and the next session (Windows CI run 49753360092, with the five earlier tests).

Implemented in the host:

- Play time for PS2 (its pause menu does not count) and GoW III (the exit confirmation does not count; its own pause does, because the host cannot see it).
- `achievements/play_recorder.h`, `play_library.h`: every engine's sessions into the one profile, identified by title id or disc serial, not by path; the earlier play history is taken over once; removing a game keeps its numbers. Tested on Linux against the real core (ASan/UBSan and TSan).
- `achievements/trophy_package.h`: the player's own `trophy00.trp`. Encrypted names are numbered, never guessed, and then no platinum is awarded automatically. Tested with synthetic packages only: no real package has been read.
- Profile pages show covers and trophy pictures, dates and play time; a toast on return to the library. No in-game toast.
- The only profile adopts the existing Switch account, so turning profiles on does not turn Pulse off.

The achievement core's repository is public since 2026-12-16. `tools/xbox/fetch-achievements.ps1` fetches its pinned revision (`tools/xbox/achievements-source-revision.txt`) and SQLite 3.55.0 by hash. Run 49766134803 (host f48fff9d) compiled and linked the app with profiles, achievements and recap enabled, and staged it with the engine. The enabled screens and the store have not been run inside the app.

Nothing in this entry has run on a console.

### Review before the next test package — 2026-12-16

Run 49769063522 (host 198b899c) is green, now with `play-recorder.cpp` against the pinned achievement core in CI.

- Deleting a Switch game, on the console or from the portal, removes the game and its updates/DLC only. Saves, Pulse sessions and history stay. Taken from `feature/arara-eden-profile-identity`.
- The portal gives the recap as an image, without the player's name (`/api/v1/profiles/recap.png`).
- Profile pages say why an action was refused (portal open, no network), what each edit does, and that game saves are shared by every profile. Profiles are not isolated: a second profile has no Switch account of its own and no Pulse.
- First use says how God of War III gets in. A game's options show its play time.

Compiled and staged only; none of it has run on a console. Open: in-game trophy notice for GoW III, GoW III save restore from the portal, a GoW III stack failure still closes the app, per-profile accounts and saves.

### First console findings — 2026-12-16

From the player's test of package 0.4.6.0 (host 198b899c), fixed in a2e224a8 (run 49784834389 green):

- The folder upload was refused at once and the page called it an interrupted transfer. A whole dump has about 1200 voice files per language, over the limit of 8000. The limit is now 60000; the portal gate uploads a list of 14000 names and `foreign-games.cpp` a dump of 13000 files. The exact refusal was not read from the console: the cause is inferred from the limit and reproduced in the test.
- Both library scans stop at 10000 entries and would have stopped inside such a dump. A dump is now one entry.
- The Switch system files rows ran the wrong action, and DLC closed the app (a merge error). Fixed at the source and held by a compile-time check.

Not run on a console yet.

### A failure returns to the library — 2026-12-16

Faults in the game's own code were already contained and end only the session. What is left cannot be played on from in the same process: a corrupted guest stack, a host-side fatal, a crash in the renderer or driver, an exit that never finishes. Host 5e0e4805 with engine dcb47765 (engine run 49815798165, host run 49817778363, both green):

- The engine reports a terminal failure once (`gow3_uwp_bind_terminal_v1`) and parks the failing thread for at most 30 s before ending the process. Nothing is unwound or resumed, no lock is abandoned to code that goes on running.
- `app/engine_recovery.*`: a thread made at startup records the failure through a file that is already open, asks the system to restart the app, and ends the process if it refuses. The next opening lands in the library, on that game, with a notice. Closing from the dashboard while playing is not taken for a failure.
- An exit the player confirmed, with no save holding it back, that takes over 45 s restarts the app too.
- `tools/xbox/tests/engine-recovery.cpp` runs in CI on Windows with real faults in child processes: access violation, abort, failure on the window's thread, heap lock held, unfinished teardown, restart refused. The restart itself is simulated there.

Not proven: `CoreApplication::RequestRestartAsync` on the console, and in front of a game that stopped presenting. If it is refused the app closes as before and the next opening explains. Cannot be caught: `__fastfail`, the system ending the process (memory, suspension), a frozen driver. Progress since the last native save is lost. Since c374ecfb Xenia and PS2 sessions use it too, and an engine that calls `exit`; a direct boot without the library does not.
