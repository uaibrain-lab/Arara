// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A page of another engine's pause menu, in the same screen and with the same rows as game_menu.h.
// The engine only shows the picture GameMenuSurface makes of it.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "jadyx/game/game_menu.h"

namespace Jadyx {

/// RGBA, top row first. Empty: no picture.
struct MenuPicture {
    std::uint32_t width{}, height{};
    std::vector<std::uint8_t> rgba;
    [[nodiscard]] bool Valid() const {
        return width && height && rgba.size() >= std::size_t{width} * height * 4;
    }
};

struct EngineMenuPage {
    UiIcon icon{UiIcon::Game};
    std::wstring title;
    std::wstring back; ///< Where B goes; empty on the first page.
    std::vector<GameMenuRow> rows;
    /// One per row, or none at all: what the row shows at its left. Null draws an empty frame.
    std::vector<const MenuPicture*> pictures;
    std::size_t selected{};
    bool plain{}; ///< Only told, nothing to choose: no row is focused.
    bool keep_note_room{}; ///< The note comes and goes: the list does not move for it.
    std::wstring note; ///< Under the rows: what just happened or what A asks for.
    bool warning{};
    /// Large, under the game's name: the chosen row's picture.
    bool preview{};
    std::wstring preview_title, preview_detail;
    bool sharp{}; ///< The game behind as it is, to judge an image setting.
    std::vector<std::pair<std::wstring, std::wstring>> prompts; ///< Button and what it does.
};

/// The controller assistant over the paused game.
struct EngineMappingPage {
    std::wstring title, progress; ///< "Map controller 2", "3 / 24".
    float done{};                 ///< 0 to 1.
    std::wstring caption, button, instruction, recorded, hint;
    std::vector<std::pair<std::wstring, std::wstring>> bindings; ///< Guest button, what was pressed.
    std::size_t current{};
    std::string pad_key; ///< The part lit on the drawing (UiPainter::Ps2Pad).
    bool review{};       ///< All recorded: the list takes the drawing's place.
    std::vector<std::pair<std::wstring, std::wstring>> prompts;
};

} // namespace Jadyx
