// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The classic consoles (NES, SNES, Mega Drive, Master System, Game Gear, Game Boy, GBA, PlayStation)
// inside the app: a libretro core of the package plays the game, and Arara draws its picture, plays
// its sound, reads the controllers and shows the same Menu + View menu as every other engine. No
// window or program of another project is ever opened.

#include <string>
#include <string_view>

#include "jadyx/app/boot_session.h"
#include "jadyx/classic/classic_systems.h"
#include "jadyx/library/game_library.h"

namespace winrt::Windows::UI::Core {
struct CoreWindow;
}

namespace Jadyx {

inline constexpr int NativeClassicUnavailable = 10001; ///< The library's "engine unavailable" notice.
inline constexpr int NativeClassicBiosMissing = 10021;
inline constexpr int NativeClassicReleaseFailed = 10023; ///< Never returned: the restart's reason when a session stops answering.

inline bool NativeClassicCandidate(std::string_view path) {
    return ClassifyMediaPath(path) == MediaKind::ClassicRom;
}

/// The console the game is for, by its file (and, for a CD image, its folder).
const Classic::SystemInfo* NativeClassicSystem(std::string_view path);

/// The core for this game is in the package.
bool NativeClassicStaged(std::string_view path);

/// A BIOS the console needs is missing from the system folder (only the PlayStation needs one).
bool NativeClassicBiosMissingFor(std::string_view path);

/// What the library says when that BIOS is missing: which files, and how to send them.
std::wstring NativeClassicBiosText(std::string_view path);

/// The library's cover of a game: the moment it was left (the state saved on exit), as a picture
/// file. Empty when it has none yet.
std::string NativeClassicCover(std::string_view path);

/// Where the classic consoles keep their BIOS files, inside the app's own storage.
std::wstring NativeClassicSystemFolder();

/// Plays one game on the UI thread, which owns the window until it returns. RETURN_TO_LIBRARY when
/// the player left from the menu, another code for the library's notice.
int RunNativeClassic(const winrt::Windows::UI::Core::CoreWindow& window, const BootSurface& surface,
                     const std::string& path);

} // namespace Jadyx
