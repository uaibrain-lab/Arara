// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>
#include <string_view>
#include "jadyx/library/game_library.h"
#include "jadyx/storage/storage_path.h"

namespace Jadyx {

// Use the same boot.cfg path resolution for the UI-thread native dispatch
// and the Eden worker. Keep authorized USB tokens as logical identities.
inline std::string ResolveConfiguredGamePath(std::string_view local, std::string_view game) {
    if (game.empty()) return {};
    if (IsStoragePath(game)) return std::string{game};
    if (local.empty()) return {};
    return std::string{local} + "\\games\\" + std::string{game};
}

// Only these adapters are currently callable on the CoreWindow thread.
inline bool HasNativeWindowAdapter(std::string_view path) {
    const auto media = ClassifyMediaPath(path);
    return media == MediaKind::PS2Disc || media == MediaKind::Xbox360Executable ||
           media == MediaKind::Xbox360Disc || media == MediaKind::NativePortExecutable ||
           media == MediaKind::DetroitPrepared;
}

} // namespace Jadyx
