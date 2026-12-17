// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// One Xbox 360 game's own display settings: a whole record like the one for every game, in a file of
// its own. While that file exists the game uses it, and what its in-game menu changes goes there.

#include <optional>
#include "jadyx/library/ps2_profile_storage.h"
#include "jadyx/library/xenia_display_settings.h"

namespace Jadyx {

inline std::filesystem::path XeniaGameDisplayPath(std::string_view launch_path) {
    return Ps2LocalRoot() / L"xenia" / L"games" / Ps2GameSettingsPath(launch_path).filename().replace_extension(L".cfg");
}
/// nullopt: the game follows the settings for every game. Throws when its file is there and unreadable.
inline std::optional<XeniaDisplaySettings> ReadXeniaGameDisplay(std::string_view launch_path) {
    const auto path = XeniaGameDisplayPath(launch_path);
    const auto bytes = ReadWholeFile(path);
    if (bytes) return ParseXeniaDisplay(*bytes);
    if (std::filesystem::exists(path)) throw std::runtime_error("Xenia game settings unreadable");
    return std::nullopt;
}
inline bool WriteXeniaGameDisplay(std::string_view launch_path, const XeniaDisplaySettings& settings) {
    return WriteFileAtomically(XeniaGameDisplayPath(launch_path), SerializeXeniaDisplay(settings));
}
inline bool ForgetXeniaGameDisplay(std::string_view launch_path) {
    std::error_code ec;
    std::filesystem::remove(XeniaGameDisplayPath(launch_path), ec);
    return !ec;
}

} // namespace Jadyx
