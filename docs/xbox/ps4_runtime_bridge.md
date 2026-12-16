# Experimental PS4 runtime bridge

Source: [XStation-UWPtest](https://github.com/uaibrain-lab/XStation-UWPtest), inspected main revision 15a9b07c0ac02fa0451af4c69fdda216717898d6. See source/uwp_host.h, source/game_app.cpp, engines/CUSA08344/src/tlou194_uwp_entry.c, engines/manifest.json and build/stage-runtimes.ps1.

The bridge validates title identifiers, the staged runtime/Dozen and prepared game layout, resolves the actual Detroit v1 ABI and gates a single invocation in a dedicated disposable process. The source runtime redirects stdout/stderr, changes environment variables, sets a static started flag and launches persistent threads. Do not load it inside the hub or unload the module. A real Xbox-compatible isolated worker and activation/return route are prerequisites; no worker or launcher integration is claimed by this change.

Detroit CUSA08344 1.00 is the sole candidate enabled for ABI binding, not certified playable. The other four XStation title IDs are catalogued but rejected at preflight pending separate ABI and lifecycle review. Bloodborne has a different entrypoint. Game files and binaries remain external. Stage layout follows XStation: Engines/<title>/ and shared dependencies. Presence checks are not authenticity, version, hash or license validation; the existing native guard-image verification must still run.

Host test (from repository root, no guest/runtime DLL required):
```sh
c++ -std=c++20 -Wall -Wextra -pedantic -Isrc tools/xbox/ps4_bridge_test.cpp -o /tmp/ps4_bridge_test
/tmp/ps4_bridge_test
```
This is a mock ABI test, not a console or full UWP build.

Next: reconcile the existing universal hub implementation (not present on the current main snapshot) within the experimental branch only; determine supported worker activation and return strategy, package title-specific driver and dependencies without collisions, implement host callbacks and safe lifetime, verify prepared game/version and profile paths, then connect the experimental library entry and validate on Xbox. Never merge this branch without explicit approval.
