// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include "jadyx/library/x360_content.h"

namespace Jadyx::X360 {

/// Who plays: the active local profile as an Xbox 360 account, so each profile has saves of its own.
struct Player {
    std::uint64_t id{};
    std::string gamertag; ///< 1 to 15 letters or digits.
};
/// Any worker. Without profiles in this build there is one player for the console.
Player CurrentPlayer();

/// Xenia's folder in this app's storage (native_xenia.h), and its installed content.
std::filesystem::path EngineFolder();
ContentStore Store();
/// The console's number for the interface's language, for the names inside packages.
unsigned ContentLanguage();

} // namespace Jadyx::X360
