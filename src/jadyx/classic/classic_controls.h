// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Which button of the Xbox pad plays each button of a classic console, as the player sets it in the
// game's menu (classic_menu.h, Buttons page), one map a console in the app's classic folder
// ("controls/<console>.txt", one "button=xbox" line each). The D-pad and the sticks stay where they
// are, and Menu + View held still opens the menu whatever the map says.

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include "jadyx/classic/classic_core.h"
#include "jadyx/classic/classic_systems.h"

namespace Jadyx::Classic {

/// The pad's buttons a map can name; None leaves the console's button unpressed.
enum class XboxButton : std::uint8_t { None, A, B, X, Y, LB, RB, LT, RT, LS, RS, Menu, View, Count };

inline constexpr std::array<std::string_view, static_cast<std::size_t>(XboxButton::Count)> XboxKeys{
    "none", "a", "b", "x", "y", "lb", "rb", "lt", "rt", "ls", "rs", "menu", "view"};

/// As the pad's own labels say it.
inline std::wstring_view XboxName(XboxButton button) {
    constexpr std::array<std::wstring_view, static_cast<std::size_t>(XboxButton::Count)> names{
        L"—", L"A", L"B", L"X", L"Y", L"LB", L"RB", L"LT", L"RT", L"LS", L"RS", L"Menu", L"View"};
    const auto i = static_cast<std::size_t>(button);
    return i < names.size() ? names[i] : names[0];
}

/// The console's buttons the map covers, in the menu's order, by their RetroPad bit.
inline constexpr std::array<std::uint16_t, 12> MappedButtons{B, A, Y, X, L, R, L2, R2, L3, R3, Start, Select};
inline constexpr std::array<std::string_view, 12> MappedKeys{"b", "a", "y", "x", "l", "r", "l2", "r2", "l3", "r3", "start", "select"};

struct ButtonMap {
    std::array<XboxButton, MappedButtons.size()> xbox{};
    bool operator==(const ButtonMap&) const = default;
};

/// The map a console starts with: by place, as on the Super Nintendo (the pad's bottom button is the
/// console's B), or by letter (`by_name`: the Xbox A is the GameCube's A, as Dolphin sets it).
inline ButtonMap DefaultButtons(bool by_name = false) {
    using enum XboxButton;
    ButtonMap map;
    map.xbox = {by_name ? B : A, by_name ? A : B, by_name ? Y : X, by_name ? X : Y, LB, RB, LT, RT, LS, RS, Menu, View};
    return map;
}

/// The names the console itself gives its buttons, in MappedButtons' order, where its core says them
/// (SwanStation and PPSSPP; Dolphin for the GameCube); elsewhere the RetroPad's, as on the Super Nintendo.
inline std::array<std::wstring_view, MappedButtons.size()> ButtonNames(System system, bool wii = false) {
    if (system == System::PlayStation)
        return {L"Cross", L"Circle", L"Square", L"Triangle", L"L1", L"R1", L"L2", L"R2", L"L3", L"R3", L"Start", L"Select"};
    if (system == System::Psp)
        return {L"Cross", L"Circle", L"Square", L"Triangle", L"L", L"R", L"L2", L"R2", L"L3", L"R3", L"Start", L"Select"};
    if (system == System::GameCube && !wii)
        return {L"B", L"A", L"Y", L"X", L"L1", L"Z", L"L", L"R", L"L3", L"R3", L"Start", L"Select"};
    return {L"B", L"A", L"Y", L"X", L"L", L"R", L"L2", L"R2", L"L3", L"R3", L"Start", L"Select"};
}

/// The file's text: "b=a" lines. Lines it does not know are skipped; buttons it does not name keep `base`'s.
inline ButtonMap ParseButtons(std::string_view text, const ButtonMap& base) {
    ButtonMap map = base;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        auto line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        start = end + 1;
        const auto eq = line.find('=');
        if (eq == std::string_view::npos) continue;
        const auto key = line.substr(0, eq), value = line.substr(eq + 1);
        for (std::size_t i = 0; i < MappedKeys.size(); ++i) {
            if (MappedKeys[i] != key) continue;
            for (std::size_t x = 0; x < XboxKeys.size(); ++x)
                if (XboxKeys[x] == value) map.xbox[i] = static_cast<XboxButton>(x);
        }
    }
    return map;
}

inline std::string SerializeButtons(const ButtonMap& map) {
    std::string text;
    for (std::size_t i = 0; i < MappedKeys.size(); ++i) {
        text += MappedKeys[i];
        text += '=';
        text += XboxKeys[static_cast<std::size_t>(map.xbox[i])];
        text += '\n';
    }
    return text;
}

/// The next or previous pad button for one row (None between View and A).
inline XboxButton Cycle(XboxButton button, int delta) {
    const int count = static_cast<int>(XboxButton::Count);
    return static_cast<XboxButton>((static_cast<int>(button) + delta + count) % count);
}

/// What the pad has pressed, by XboxButton (bit n is button n), and how far the triggers are.
struct XboxPress {
    std::uint32_t buttons{};
    double left_trigger{}, right_trigger{};
    [[nodiscard]] bool Has(XboxButton button) const { return (buttons >> static_cast<unsigned>(button)) & 1u; }
};

/// The console's buttons the map presses, and the analog trigger values the cores read: L2 or R2 on a
/// trigger goes as far as that trigger does; on any other button, fully when it is pressed.
inline void ApplyButtons(const ButtonMap& map, const XboxPress& press, PadState& pad) {
    const auto trigger = [](double v) { return v < 0.04 ? std::int16_t{0} : static_cast<std::int16_t>(std::min(v, 1.0) * 32767.0); };
    pad.triggers = {};
    for (std::size_t i = 0; i < MappedButtons.size(); ++i) {
        const auto xbox = map.xbox[i];
        if (xbox == XboxButton::None || !press.Has(xbox)) continue;
        pad.buttons |= MappedButtons[i];
    }
    for (const unsigned side : {0u, 1u}) {
        const auto xbox = map.xbox[side == 0 ? 6 : 7];
        if (xbox == XboxButton::LT) pad.triggers[side] = trigger(press.left_trigger);
        else if (xbox == XboxButton::RT) pad.triggers[side] = trigger(press.right_trigger);
    }
}

} // namespace Jadyx::Classic
