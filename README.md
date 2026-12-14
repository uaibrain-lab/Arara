<!--
SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
SPDX-License-Identifier: GPL-3.0-or-later
-->

<p align="center">
  <img src="https://raw.githubusercontent.com/uaibrain-lab/jadyxtest/feature/universal-hub/dist/uwp/Assets/AraraLockup.svg" alt="Arara" width="300">
</p>

<h1 align="center">Arara</h1>

<p align="center">
  <b>One library. Multiple systems.</b><br>
  An independent, controller-first gaming and emulation hub for Xbox Series X|S in Developer Mode.
</p>

<p align="center">
  <a href="https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub">Source code</a> ·
  <a href="https://github.com/uaibrain-lab/jadyxtest/releases">Releases</a> ·
  <a href="https://github.com/uaibrain-lab/jadyxtest/actions">Development builds</a> ·
  <a href="https://github.com/uaibrain-lab/jadyxtest/issues">Issues</a> ·
  <a href="https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/docs/arara-navigation-roadmap.md">Roadmap</a>
</p>

> **Active development — experimental builds.** Arara is not a finished multi-platform emulator. Support, performance and session features vary by engine, game and build. Xbox hardware validation remains necessary.

## About Arara

Arara brings multiple emulation engines together in a single Xbox-oriented UWP application, with a shared library, consistent navigation, local game management and a unified visual identity. It is designed around a controller and a television, rather than a desktop interface or a collection of separate emulator launchers.

The project evolves from the original Jadyx/Eden Xbox port, but its scope is now multi-system. Each engine is a peer: Nintendo Switch is not the primary platform around which the other systems are organized.

## Platforms

| Platform | Engine | Current development status |
| --- | --- | --- |
| Nintendo Switch | Eden, with the inherited native Direct3D 12 Xbox backend | Existing playable foundation; compatibility and stability vary by title. |
| PlayStation 2 | XBSX2 / PCSX2-derived embedded engine | Integrated gameplay path and library; graphics, memory cards, controls and safe return to the hub are under active refinement and testing. |
| Xbox 360 | Xenia | Integration in development; complete on-console gameplay and lifecycle validation are not established. |
| God of War III | Dedicated game runtime | Experimental integration in development; gameplay, safe shutdown and repeated launch require further validation. This is not a general PlayStation 3 emulator. |

## The Arara experience

- **Unified library:** organize games across systems, browse covers, favorites and per-game options, and launch from a single interface.
- **Controller-first navigation:** a shared home screen, library, settings and player profile, built for use on a TV.
- **Arara Portal:** a paired local-network web interface for managing compatible games, files and saves from a phone or computer. Supported operations depend on the engine and build.
- **Per-engine configuration:** graphics, audio, controller and system settings organized by platform, with game-specific overrides where supported.
- **PlayStation 2 memory cards:** management, backup, save import/export and selected-card editing are being refined with integrity and recovery checks.
- **Pulse:** persistent game sessions, with save-and-resume support inherited from the Switch engine and engine-specific work elsewhere. A Pulse session is distinct from a normal in-game save; universal support is not guaranteed.
- **Player profiles and achievements:** local identities, avatars, achievement tracking and play statistics are in development. External achievement services and synchronization depend on engine support; local play does not require a RetroAchievements account.

## Getting started on Xbox

1. Enable Developer Mode on an Xbox Series X or Series S and open Dev Home.
2. Obtain a compatible, signed Arara UWP package produced by this repository. Check [Releases](https://github.com/uaibrain-lab/jadyxtest/releases) or the artifacts of the relevant [Actions build](https://github.com/uaibrain-lab/jadyxtest/actions). Preview artifacts may expire or require repository access.
3. From a computer on the same network, open the Xbox Device Portal using the address shown in Dev Home and install the package with its required dependencies.
4. Set the application type to **Game** in Dev Home when required by the build, then launch Arara.
5. Configure the desired engine using your own legally obtained games and any required BIOS, firmware or keys. Import supported files through Arara Portal or supported local-storage options.

**Updating:** install a compatible signed update over the existing package when possible. Back up saves, memory cards and Pulse sessions first. Uninstalling an application can remove its local data. The in-app updater is not part of the current Arara release plan.

There is no guarantee that an upstream Jadyx package or a package with a different identity/signing certificate can update an installed Arara build.

## Development

The active integration branch is [`feature/universal-hub`](https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub). The repository's default `main` branch still contains the historical upstream foundation; use the integration branch for current Arara source. Packaging and experimental engine work may be maintained in separate branches.

Arara targets x64 UWP and uses C++ with CMake, Visual Studio 2022 and the Windows SDK. The engines share the front end and storage workflows while retaining their own runtime and graphics implementations.

| Component | Location |
| --- | --- |
| Shared front end, library and settings | [src/jadyx](https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub/src/jadyx) |
| Engine boot and session integration | [src/jadyx/app](https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub/src/jadyx/app) |
| Portal and storage | [src/jadyx/storage](https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub/src/jadyx/storage) |
| Profiles and achievements | [src/jadyx/achievements](https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub/src/jadyx/achievements) |
| Switch Direct3D 12 renderer | [src/video_core/renderer_d3d12](https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub/src/video_core/renderer_d3d12) |
| UWP build and packaging | [tools/xbox](https://github.com/uaibrain-lab/jadyxtest/tree/feature/universal-hub/tools/xbox) |

For local builds, see [build-arara-local.ps1](https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/tools/xbox/build-arara-local.ps1), [UWP build documentation](https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/docs/xbox/uwp_build.md) and [deployment documentation](https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/docs/xbox/xbox_deploy.md). Follow the instructions and dependency requirements of the selected branch; upstream-only commands do not necessarily build every embedded engine.

## Documentation

- [Arara navigation and profile roadmap](https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/docs/arara-navigation-roadmap.md)
- [God of War III Pulse roadmap](https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/docs/xbox/xbox_gow3_pulse_roadmap.md)
- [Xbox / UWP technical documentation](https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/docs/xbox/README.md)
- [Switch compatibility reports](https://github.com/uaibrain-lab/jadyxtest/blob/feature/universal-hub/docs/xbox/xbox_compatibility.md) — historical upstream results, not a new Arara compatibility certification.
- [Original Jadyx technical README](https://github.com/uaibrain-lab/jadyxtest/blob/a6fadc661d5ca260f3adfcd97e356f37f3fe4ed2/README.md) — preserved reference for the inherited renderer, shader translation, memory management, Pulse and upstream attribution.

## Acknowledgements

Arara is an independent project by [uaibrain-lab](https://github.com/uaibrain-lab), built on the work of open-source projects and contributors.

- [Jadyx](https://github.com/JulianDr14/jadyx), [Eden](https://git.eden-emu.dev/eden-emu/eden) and [eden-xbox](https://github.com/juanresendiz813/eden-xbox) — the original Xbox/UWP foundation, including the Switch runtime and Direct3D 12 work.
- [XBSX2](https://github.com/TheRhysWyrill/XBSX2) and [PCSX2](https://github.com/PCSX2/pcsx2) — PlayStation 2 emulation.
- [Xenia](https://github.com/xenia-project/xenia) and [Xenia Canary](https://github.com/xenia-canary/xenia-canary) — Xbox 360 emulation.
- [Mesa](https://gitlab.freedesktop.org/mesa/mesa), [AMD FidelityFX FSR](https://github.com/GPUOpen-Effects/FidelityFX-FSR), [Inter](https://rsms.me/inter/) and [Kenney's Input Prompts](https://kenney.nl/assets/input-prompts) — shader, graphics and interface technologies.

Additional credits, original artwork attribution and third-party notices are preserved in the [historical README](https://github.com/uaibrain-lab/jadyxtest/blob/a6fadc661d5ca260f3adfcd97e356f37f3fe4ed2/README.md) and the corresponding source files and license directories.

Arara is not affiliated with or endorsed by the upstream projects, Nintendo, Sony or Microsoft. Report Arara-specific issues to this repository, not to upstream maintainers.

## Legal and license

Arara does not distribute commercial games, console BIOS files, firmware, encryption keys or proprietary game assets. Use only content you have the legal right to use. Piracy is not supported.

The inherited project is licensed under the GNU General Public License v3.0 or later; see [LICENSE.txt](LICENSE.txt) and [LICENSES](LICENSES). Embedded and third-party components retain their respective licenses, copyright notices and source-distribution obligations. Platform and game names are used only for identification.
