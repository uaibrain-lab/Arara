// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <chrono>

namespace Jadyx {
/// How long Menu + View is held to open Arara's menu over a game, whatever the engine: long enough
/// for a game that uses both buttons, and what the first-game hint tells the player.
inline constexpr std::chrono::milliseconds MenuShortcutHold{1000};
} // namespace Jadyx
