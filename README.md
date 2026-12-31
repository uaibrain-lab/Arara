<!--
SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
SPDX-License-Identifier: GPL-3.0-or-later
-->

<p align="center">
  <img src="docs/assets/readme/arara-card.png" alt="Arara: one library, multiple systems, for Xbox Series X|S in Developer Mode" width="860">
</p>

<h1 align="center">Arara</h1>

<p align="center">
  <b>One library. Multiple systems.</b><br>
  An independent, controller-first gaming and emulation hub for Xbox Series X|S in Developer Mode.
</p>

<p align="center">
  <a href="https://uaibrain-lab.github.io/Arara/">Website</a> ·
  <a href="https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub">Source code</a> ·
  <a href="https://github.com/uaibrain-lab/Arara/releases">Releases</a> ·
  <a href="https://github.com/uaibrain-lab/Arara/actions">Development builds</a> ·
  <a href="https://github.com/uaibrain-lab/Arara/issues">Issues</a> ·
  <a href="https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/docs/arara-navigation-roadmap.md">Roadmap</a>
</p>

> **Test releases.** [Arara 0.5.0.2](https://github.com/uaibrain-lab/Arara/releases/latest) is the latest package, made for testing on real hardware (Xbox Series S). Support, performance and session features still vary by engine and game. Everything added to the development branch since then (PC Engine, Saturn and Nintendo DS, up to four players, RetroAchievements, the TV-lines picture, the two-tab Portal and the larger interface text) is built and tested by the CI but has not yet been seen on a console, and of the classic consoles only PlayStation has.

## About Arara

Arara brings multiple emulation engines together in a single Xbox-oriented UWP application, with a shared library, consistent navigation, local game management and a unified visual identity. It is designed around a controller and a television, rather than a desktop interface or a collection of separate emulator launchers.

The project evolves from the original Jadyx/Eden Xbox port, but its scope is now multi-system. Each engine is a peer: Nintendo Switch is not the primary platform around which the other systems are organized.

## A look inside

<p align="center">
  <img src="docs/assets/readme/platforms.png" alt="Every platform in Arara, with its engine and status" width="860">
</p>

| Settings > Emulators | A classic console's page | Its buttons |
| --- | --- | --- |
| <img src="docs/assets/readme/settings-emulators.png" alt="Settings, Emulators: Switch, PS2, Xbox 360, God of War III and each classic console with its emulator" width="280"> | <img src="docs/assets/readme/settings-playstation.png" alt="The PlayStation page: buttons, BIOS, BIOS import and emulator options" width="280"> | <img src="docs/assets/readme/settings-playstation-buttons.png" alt="The PlayStation buttons page: which Xbox button plays each console button" width="280"> |

<sub>Illustrations drawn from the interface code (its layout, colours, fonts and text), not screenshots taken on a console. The scripts that draw them are in <code>tools/xbox/readme-art</code>.</sub>

## Platforms

| Platform | Engine | Current development status |
| --- | --- | --- |
| Nintendo Switch | [Eden](https://git.eden-emu.dev/eden-emu/eden), through the Direct3D 12 Xbox port made by [Jadyx](https://github.com/JulianDr14/jadyx) | Playable foundation; compatibility varies by title. Updates, DLC, mods and cheats are managed in the app. |
| PlayStation 2 | [XBSX2](https://github.com/XboxEmulationHub/XBSX2), the Xbox version of [PCSX2](https://github.com/PCSX2/pcsx2) | Games run on console; memory cards, save import, per-game settings and reopening games are being tested. Online games reach community servers through the PS2 network adapter, turned on under System > Network, not yet tested on console. |
| Xbox 360 | [Xenia Canary](https://github.com/xenia-canary/xenia-canary), from [Xenia](https://github.com/xenia-project/xenia) | Integrated, with package games, title updates and DLC; gameplay inside Arara is not yet confirmed on console. |
| God of War III Remastered (PS4) | [SpartanPort](https://github.com/FelipePrado0/SpartanPort), through its Xbox port [gow3_xbox](https://github.com/Cosmo/gow3_xbox) | Runs on console from the player's own dump, also from a USB drive; leaving and reopening the game are being tested. A runtime for this one game, not a PlayStation emulator. |
| Classic consoles: NES, SNES, Mega Drive, Master System, Game Gear, Game Boy, Game Boy Color, Game Boy Advance, PlayStation, Dreamcast, PSP, GameCube, Wii, PC Engine (and CD), Sega Saturn, Nintendo DS, Nintendo 64 | [libretro](https://www.libretro.com/) cores loaded by Arara itself: [Mesen](https://github.com/libretro/Mesen), [bsnes](https://github.com/libretro/bsnes), [clownmdemu](https://github.com/Clownacy/clownmdemu-libretro), [Gearsystem](https://github.com/drhelius/Gearsystem), [mGBA](https://github.com/libretro/mgba), [SwanStation](https://github.com/libretro/swanstation), [parallel-dc](https://github.com/libretro/flycast), [PPSSPP](https://github.com/hrydgard/ppsspp), [Dolphin](https://github.com/libretro/dolphin), [Beetle PCE Fast](https://github.com/libretro/beetle-pce-fast-libretro), [Beetle Saturn](https://github.com/libretro/beetle-saturn-libretro), [melonDS](https://github.com/libretro/melonds) and [ParaLLEl-N64](https://github.com/libretro/parallel-n64) | In development. The picture, sound, controllers, saves, save states with pictures and the Menu + View menu are Arara's own; no other program or window opens. Each console has its own button map and emulator options, set in the game's menu or in Settings > Emulators; 3D consoles change resolution while the game runs, and multi-disc games swap discs from the menu. PlayStation, Dreamcast, PSP, GameCube and Wii draw on the console's GPU (Direct3D 11) at a resolution made for a 1080p TV. PlayStation, Saturn and PC Engine CD need a BIOS, sent from the Portal or found on the USB drive; Saturn and PC Engine CD discs (.cue, .chd) go in a saturn or pcecd folder, or are picked in the Portal. A disc in several files (a .cue, .gdi or .m3u with its tracks, or an .m3u of .chd discs, with a PlayStation .sbi file) is sent from the Portal as its folder, under Games in a folder; a game on several discs is one entry in the library, and the Portal writes its .m3u when none was sent. The Nintendo DS shows both screens, one above the other, with the stylus on the right stick (R3 touches). Up to four players: Dreamcast and GameCube on their own ports, the SNES and others through the four-player adapter their emulator offers, PlayStation through its multitap option. The Nintendo 64 is drawn on the CPU (angrylion), without OpenGL, and starts on the interpreter; its x64 recompiler, faster, is one choice away in its System options until it is proven on the console. Its speed is not yet measured on the Series S. PlayStation games run on an Xbox Series S; the other classic consoles are not yet tested on console. |

## Tested versions of single-game ports

A port made for one game runs only the release it was built for. These are the copies that have been seen running:

| Game | Copy | Where it ran | Arara version | Date |
| --- | --- | --- | --- | --- |
| God of War III Remastered | CUSA01715 | Xbox Series S | 0.4.7.0 (test build) | 2026-12-17 |

The original port, [SpartanPort](https://github.com/FelipePrado0/SpartanPort), was tested on PC with CUSA01623 and CUSA01715, versions 01.00 and 01.02.

## The Arara experience

- **Unified library:** organize games across systems, browse covers, favorites and per-game options, and launch from a single interface. Search by name, show one platform, and see the collection as one grid or a section for each platform; the portal's library does the same. Classic games get their box art automatically, by the file's name.
- **Controller-first navigation:** a shared home screen, library, settings and player profile, built for use on a TV, with text sized for a TV that also follows the console's own text size setting. A first-use assistant (three steps, each one skippable) says what each engine still needs and takes games from the Portal or a USB drive; it reopens from Settings > Controls.
- **Languages:** the interface is in Portuguese (Brazil), English and Spanish. By default it follows the console's language, and Settings > General can fix one of them instead. The language Switch games are asked to use is a separate choice in the Switch's own system settings, also automatic by default.
- **Arara Portal:** a paired local-network web interface for a phone or computer, in two tabs. Games starts with a card that sends new games; each game's card has a pencil (its updates, DLC, saves, name and cover) and a bin that asks first and offers to export the saves. System starts with a checklist of what each engine needs (Switch keys and firmware, the BIOS files), each missing file with its own send button, then the profile, backups, RetroAchievements and logs. Supported operations depend on the engine and build.
- **Per-engine configuration:** Settings > Emulators lists every engine: Switch, PlayStation 2, Xbox 360, God of War III and each classic console, with graphics, audio, controller and system settings organized by platform and game-specific overrides where supported.
- **Classic consoles:** six pictures in the game's menu (sharp pixels, smooth, TV lines like a CRT, an old curved TV, a handheld's LCD grid, and full screen), up to four players, a button map for each console (the Wii's apart from the GameCube's), the emulator's own options in groups (Picture, Sound, Controls, System, then Advanced) with the main ones in the player's language and a way back to the defaults, the BIOS status and import (PlayStation, Saturn, PC Engine CD), ten save states with pictures, resolution changes while the game runs, disc swapping, fast-forward and rewind, cheats and RetroAchievements. PSP games play together over the network (ad hoc), online through a public server or with one console of the network as the server, set under Network play. Dreamcast games go online with the modem or the Broadband Adapter through DCNet, in the same group. GameCube games go online with Dolphin's built-in Broadband Adapter, or play LAN games through XLink Kai, there too. The other classic consoles play together on two Xbox consoles: one chooses Host and the other Join in the same group, and the game is kept in step frame by frame, over the internet when both are in the same online room (the Online tab, as for the Switch) or on the same network.
- **RetroAchievements:** optional, with each player's own free [RetroAchievements](https://retroachievements.org/) account, signed in from Settings > Emulators or the Portal's System tab. The console keeps the account's name and token, never the password. Classic games are recognized by their file, each unlock shows over the game and goes to the player's profile, and the game's menu lists its achievements. Softcore by default, so save states, rewind and cheats stay available; a player who turns on hardcore (in the same places) plays without loading states, rewind or cheats, and leaderboards count. Unlocks show with their badge, and the Portal lists each classic game's achievements as it last played. Compressed discs (.chd) are recognized too. The achievements built into Xbox 360 games and God of War III's trophies are kept as they are.
- **PlayStation 2 memory cards:** management, backup, save import/export and selected-card editing are being refined with integrity and recovery checks.
- **Pulse:** persistent game sessions, with save-and-resume support inherited from the Switch engine and engine-specific work elsewhere. A Pulse session is distinct from a normal in-game save; universal support is not guaranteed.
- **Player profile:** a local profile with a name, an avatar or a photo sent from the Portal, its achievements (RetroAchievements for classic games, local achievements for Xbox 360 games, God of War III's trophies), play time for every engine in its statistics and a recap of everything played, opened from the avatar at the top left. For now there is one profile per console: saves kept apart for each profile are planned, not built. Local play does not require a RetroAchievements account.
- **Games on a USB drive:** play without filling the console's storage, with a copy of the saves kept on the drive.

## Getting started on Xbox

1. Enable Developer Mode on an Xbox Series X or Series S and open Dev Home.
2. Obtain a compatible, signed Arara UWP package produced by this repository. Check [Releases](https://github.com/uaibrain-lab/Arara/releases) or the artifacts of the relevant [Actions build](https://github.com/uaibrain-lab/Arara/actions). Preview artifacts may expire or require repository access.
3. From a computer on the same network, open the Xbox Device Portal using the address shown in Dev Home and install the package with its required dependencies.
4. Set the application type to **Game** in Dev Home when required by the build, then launch Arara.
5. Configure the desired engine using your own legally obtained games and any required BIOS, firmware or keys (among the classic consoles, PlayStation, Sega Saturn and PC Engine CD need a BIOS). Import supported files through Arara Portal or supported local-storage options.

**Updating:** install a compatible signed update over the existing package when possible. Back up saves, memory cards and Pulse sessions first. Uninstalling an application can remove its local data. The in-app updater is not part of the current Arara release plan.

There is no guarantee that an upstream Jadyx package or a package with a different identity/signing certificate can update an installed Arara build.

## Development

The active integration branch is [`feature/universal-hub`](https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub). The repository's default `main` branch still contains the historical upstream foundation; use the integration branch for current Arara source. Packaging and experimental engine work may be maintained in separate branches.

Arara targets x64 UWP and uses C++ with CMake, Visual Studio 2022 and the Windows SDK. The engines share the front end and storage workflows while retaining their own runtime and graphics implementations.

| Component | Location |
| --- | --- |
| Shared front end, library and settings | [src/jadyx](https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub/src/jadyx) |
| Engine boot and session integration | [src/jadyx/app](https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub/src/jadyx/app) |
| Portal and storage | [src/jadyx/storage](https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub/src/jadyx/storage) |
| Profiles and achievements | [src/jadyx/achievements](https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub/src/jadyx/achievements) |
| Switch Direct3D 12 renderer | [src/video_core/renderer_d3d12](https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub/src/video_core/renderer_d3d12) |
| UWP build and packaging | [tools/xbox](https://github.com/uaibrain-lab/Arara/tree/feature/universal-hub/tools/xbox) |

For local builds, see [build-arara-local.ps1](https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/tools/xbox/build-arara-local.ps1), [UWP build documentation](https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/docs/xbox/uwp_build.md) and [deployment documentation](https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/docs/xbox/xbox_deploy.md). Follow the instructions and dependency requirements of the selected branch; upstream-only commands do not necessarily build every embedded engine.

## Documentation

- [Arara navigation and profile roadmap](https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/docs/arara-navigation-roadmap.md)
- [God of War III Pulse roadmap](https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/docs/xbox/xbox_gow3_pulse_roadmap.md)
- [Xbox / UWP technical documentation](https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/docs/xbox/README.md)
- [Switch compatibility reports](https://github.com/uaibrain-lab/Arara/blob/feature/universal-hub/docs/xbox/xbox_compatibility.md) — historical upstream results, not a new Arara compatibility certification.
- [Original Jadyx technical README](https://github.com/uaibrain-lab/Arara/blob/a6fadc661d5ca260f3adfcd97e356f37f3fe4ed2/README.md) — preserved reference for the inherited renderer, shader translation, memory management, Pulse and upstream attribution.

## Credits and original projects

Arara is an independent project by [uaibrain-lab](https://github.com/uaibrain-lab). The emulation itself is the work of the projects below; Arara adapts them, brings them together in one app and adds the shared library, portal, profiles and interface. Thank you to everyone who made and maintains them.

**Nintendo Switch and the Xbox foundation**

- [Jadyx](https://github.com/JulianDr14/jadyx) by JulianDr14 — the project Arara is forked from: the UWP app, the native Direct3D 12 renderer, the library and Pulse.
- [Eden](https://git.eden-emu.dev/eden-emu/eden) — the Switch emulator underneath, which continues the work of the yuzu project.
- [eden-xbox](https://github.com/juanresendiz813/eden-xbox) — earlier Xbox porting work.
- [nx-cheats-db](https://github.com/sthetix/nx-cheats-db) by sthetix and the authors it credits — the cheat database.

**PlayStation 2**

- [PCSX2](https://github.com/PCSX2/pcsx2) — the PlayStation 2 emulator.
- [XBSX2](https://github.com/XboxEmulationHub/XBSX2) by SirMangler, TheRhysWyrill and contributors — PCSX2 for UWP and Xbox.
- [mymc](https://github.com/ps2dev/mymc) by Ross Ridge — the reference for checking imported memory card saves.
- [ps2-covers](https://github.com/xlenore/ps2-covers) by xlenore — the cover collection the app looks up.

**Xbox 360**

- [Xenia](https://github.com/xenia-project/xenia) by Ben Vanik and contributors — the original Xbox 360 emulator.
- [Xenia Canary](https://github.com/xenia-canary/xenia-canary) — the fork that Arara embeds.
- [x360db](https://github.com/xenia-manager/x360db) by Xenia Manager — the archive of names and covers the app looks up.

**God of War III Remastered**

- [SpartanPort](https://github.com/FelipePrado0/SpartanPort) (formerly gow3_pc) by Felipe Prado and contributors — the PC port.
- [gow3_xbox](https://github.com/Cosmo/gow3_xbox) by Cosmo — the Xbox version that Arara embeds, with the memory pager that follows [KytyPS5 for Xbox](https://github.com/Cosmo/KytyPS5).
- [bloodborne_pc](https://github.com/Supermedo/bloodborne_pc) by Supermedo, based on deadinside28's work — what SpartanPort started from.
- [shadPS4](https://github.com/shadps4-emu/shadPS4) — the PS4 graphics emulation, shader recompiler and Vulkan renderer.
- Game patches by cuesta4 and kvicken, some building on illusion0001's.

**Classic consoles**

- [libretro](https://github.com/libretro/libretro-common) — the API Arara speaks to the cores (`libretro.h`, MIT).
- [Mesen](https://github.com/libretro/Mesen) by Sour and contributors (GPL-3.0) — NES.
- [bsnes](https://github.com/libretro/bsnes) by byuu (Near) and contributors (GPL-3.0), with [SameBoy](https://github.com/LIJI32/SameBoy) by Lior Halphon (MIT) inside for the Super Game Boy — SNES.
- [mGBA](https://github.com/libretro/mgba) by endrift and contributors (MPL-2.0) — Game Boy, Game Boy Color and Game Boy Advance.
- [clownmdemu](https://github.com/Clownacy/clownmdemu-libretro) by Clownacy (AGPL-3.0) — Mega Drive.
- [Gearsystem](https://github.com/drhelius/Gearsystem) by Ignacio Sánchez (GPL-3.0) — Master System and Game Gear.
- [SwanStation](https://github.com/libretro/swanstation) by the libretro team, from DuckStation by Stenzek (GPL-3.0), with [OpenBIOS](https://github.com/grumpycoders/pcsx-redux) from PCSX-Redux (MIT) inside — PlayStation.
- [parallel-dc](https://github.com/libretro/flycast), libretro's fork of [Flycast](https://github.com/flyinghead/flycast) (from reicast and nullDC), by the libretro team and contributors (GPL-2.0-or-later) — Dreamcast.
- [PPSSPP](https://github.com/hrydgard/ppsspp) by Henrik Rydgård and contributors (GPL-2.0-or-later), with its own assets (fonts, shaders) — PSP.
- [Dolphin](https://github.com/libretro/dolphin), libretro's core of [Dolphin](https://dolphin-emu.org/) by the Dolphin Emulator Project (GPL-2.0-or-later), with its Sys files — GameCube and Wii.
- [Beetle PCE Fast](https://github.com/libretro/beetle-pce-fast-libretro), libretro's port of Mednafen's PC Engine emulator (GPL-2.0) — PC Engine, SuperGrafx and PC Engine CD.
- [Beetle Saturn](https://github.com/libretro/beetle-saturn-libretro), libretro's port of Mednafen's Saturn emulator (GPL-2.0) — Sega Saturn.
- [melonDS](https://github.com/libretro/melonds), libretro's core of [melonDS](https://melonds.kuribo64.net/) by Arisotura and its contributors (GPL-3.0) — Nintendo DS.
- [ParaLLEl-N64](https://github.com/libretro/parallel-n64) by the libretro team and contributors, from [Mupen64Plus](https://github.com/mupen64plus) (GPL-2.0), with angrylion's RDP and cxd4's RSP — Nintendo 64.
- [libretro-thumbnails](https://github.com/libretro-thumbnails/libretro-thumbnails) by the libretro team and contributors — the box art collection the app looks up for classic games.
- [rcheevos](https://github.com/RetroAchievements/rcheevos) by the RetroAchievements team (MIT) — RetroAchievements' own library, which recognizes a game and follows its achievements.
- [libchdr](https://github.com/rtissera/libchdr) by Romain Tisserand and contributors (BSD-3-Clause), with miniz (MIT) and the LZMA SDK (public domain) — reads compressed discs (.chd) for RetroAchievements.

**Shared technology**

- [Mesa](https://gitlab.freedesktop.org/mesa/mesa) (Dozen and spirv_to_dxil), [DirectX Shader Compiler](https://github.com/microsoft/DirectXShaderCompiler), [AMD FidelityFX FSR](https://github.com/GPUOpen-Effects/FidelityFX-FSR), [Inter](https://rsms.me/inter/) and [Kenney's Input Prompts](https://kenney.nl/assets/input-prompts).

Additional credits, original artwork attribution and third-party notices are preserved in the [historical README](https://github.com/uaibrain-lab/Arara/blob/a6fadc661d5ca260f3adfcd97e356f37f3fe4ed2/README.md) and the corresponding source files and license directories.

Arara is not affiliated with or endorsed by the upstream projects, Nintendo, Sony or Microsoft. Report Arara-specific issues to this repository, not to upstream maintainers.

## Legal and license

Arara does not distribute commercial games, console BIOS files, firmware, encryption keys or proprietary game assets. Use only content you have the legal right to use. Piracy is not supported.

The inherited project is licensed under the GNU General Public License v3.0 or later; see [LICENSE.txt](LICENSE.txt) and [LICENSES](LICENSES). Embedded and third-party components retain their respective licenses, copyright notices and source-distribution obligations. Platform and game names are used only for identification.
