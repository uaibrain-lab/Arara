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
#include <utility>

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

/// Arara's own actions, after the console's buttons: each press of `faster` runs the game faster,
/// and back to normal after the fastest; `rewind` held goes back in time (RewindSupported).
struct ButtonMap {
    std::array<XboxButton, MappedButtons.size()> xbox{};
    XboxButton faster{XboxButton::None}, rewind{XboxButton::None};
    bool operator==(const ButtonMap&) const = default;
};
/// The rows of the Buttons pages: the console's buttons, then faster and rewind.
inline constexpr std::size_t ButtonRowCount = MappedButtons.size() + 2;
inline constexpr std::size_t FasterRow = MappedButtons.size(), RewindRow = MappedButtons.size() + 1;
inline XboxButton& Bound(ButtonMap& map, std::size_t row) {
    return row == FasterRow ? map.faster : row == RewindRow ? map.rewind : map.xbox[std::min(row, MappedButtons.size() - 1)];
}
inline XboxButton Bound(const ButtonMap& map, std::size_t row) { return Bound(const_cast<ButtonMap&>(map), row); }

/// Consoles that play with the triggers (L2/R2, or the GameCube's and Dreamcast's analog L and R).
inline bool UsesTriggers(System system) {
    return system == System::PlayStation || system == System::GameCube || system == System::Dreamcast || system == System::Saturn ||
           system == System::Nintendo64;
}
/// Going back in time keeps a few seconds of the game in memory: consoles whose moment is small, and the
/// Nintendo DS, whose 6.5 MB moments are kept as what changed between them (classic_rewind.h).
inline bool RewindSupported(System system) {
    switch (system) {
    case System::Nes: case System::Snes: case System::MegaDrive: case System::MasterSystem: case System::GameGear:
    case System::GameBoy: case System::GameBoyColor: case System::GameBoyAdvance: case System::PcEngine:
    case System::NintendoDs: return true;
    default: return false;
    }
}

/// The map a console starts with: by place, as on the Super Nintendo (the pad's bottom button is the
/// console's B), or by letter (`by_name`: the Xbox A is the GameCube's A, as Dolphin sets it). Faster
/// is on RT, rewind on LT, where the console leaves the triggers free; else faster on the right stick.
inline ButtonMap DefaultButtons(bool by_name = false, System system = System::Snes) {
    using enum XboxButton;
    ButtonMap map;
    map.xbox = {by_name ? B : A, by_name ? A : B, by_name ? Y : X, by_name ? X : Y, LB, RB, LT, RT, LS, RS, Menu, View};
    map.faster = UsesTriggers(system) ? RS : RT;
    map.rewind = RewindSupported(system) ? LT : None;
    return map;
}

/// The speeds `faster` goes through: each press the next, then back to 1x.
inline constexpr std::array<unsigned, 4> Speeds{1, 2, 3, 4};
inline unsigned NextSpeed(unsigned speed) {
    for (std::size_t i = 0; i + 1 < Speeds.size(); ++i) if (Speeds[i] == speed) return Speeds[i + 1];
    return Speeds[0];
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
    // Beetle's RetroPad: the Saturn pad's A B C below, X Y Z above, L and R on the triggers.
    if (system == System::Saturn)
        return {L"A", L"B", L"X", L"Y", L"Z", L"C", L"L", L"R", L"L3", L"R3", L"Start", L"Mode"};
    if (system == System::PcEngine || system == System::PcEngineCd)
        return {L"II", L"I", L"III", L"IV", L"V", L"VI", L"Mode", L"R2", L"L3", L"R3", L"Run", L"Select"};
    // melonDS: the right stick moves the stylus and R3 touches; L3 closes the lid.
    if (system == System::NintendoDs)
        return {L"B", L"A", L"Y", L"X", L"L", L"R", L"L2", L"R2", L"Lid", L"Touch", L"Start", L"Select"};
    // ParaLLEl-N64's RetroPad: A and B on the face, the C buttons on the rest of it and on the right
    // stick, Z and R on the triggers, L on Select.
    if (system == System::Nintendo64)
        return {L"A", L"C-Down", L"B", L"C-Up", L"C-Left", L"C-Right", L"Z", L"R", L"L3", L"R3", L"Start", L"L"};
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
        for (auto [name, slot] : {std::pair{std::string_view{"faster"}, &map.faster}, std::pair{std::string_view{"rewind"}, &map.rewind}})
            if (name == key)
                for (std::size_t x = 0; x < XboxKeys.size(); ++x)
                    if (XboxKeys[x] == value) *slot = static_cast<XboxButton>(x);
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
    text += "faster=" + std::string{XboxKeys[static_cast<std::size_t>(map.faster)]} + "\n";
    text += "rewind=" + std::string{XboxKeys[static_cast<std::size_t>(map.rewind)]} + "\n";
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
    // A pad button that runs faster or rewinds is Arara's: the game does not get it too.
    const auto arara = [&](XboxButton b) { return b != XboxButton::None && (b == map.faster || b == map.rewind); };
    for (std::size_t i = 0; i < MappedButtons.size(); ++i) {
        const auto xbox = map.xbox[i];
        if (xbox == XboxButton::None || !press.Has(xbox) || arara(xbox)) continue;
        pad.buttons |= MappedButtons[i];
    }
    for (const unsigned side : {0u, 1u}) {
        const auto xbox = map.xbox[side == 0 ? 6 : 7];
        if (arara(xbox)) continue;
        if (xbox == XboxButton::LT) pad.triggers[side] = trigger(press.left_trigger);
        else if (xbox == XboxButton::RT) pad.triggers[side] = trigger(press.right_trigger);
    }
}

} // namespace Jadyx::Classic
