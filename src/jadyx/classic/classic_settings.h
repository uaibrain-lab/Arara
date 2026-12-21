// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A classic console's settings as files, for the game's menu (native_classic.cpp) and for Settings >
// Emulators in the library, which never loads a core. Both live in the app's classic folder:
//   consoles/<console>.txt      the player's choices: "core.<key>=<value>" lines (and the game's
//                               own "picture=" line, which this file keeps as it is);
//   consoles/<console>.options  the core's settings as the game's menu last showed them: what each
//                               is called, its values and its default, so the library can list them.
// No text here is ever run or shown as anything but a label.

#include <algorithm>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Jadyx::Classic {

/// One of the core's settings, as its menu shows it (labels in UTF-8).
struct OptionInfo {
    std::string key, label, info, default_value;
    std::vector<std::pair<std::string, std::string>> values; ///< Value and its label.
    bool operator==(const OptionInfo&) const = default;
};

namespace SettingsDetail {
/// One line of the file: no line break, no tab (the value separator), nothing unprintable.
inline std::string Clean(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char c : text) out += (c == '\n' || c == '\r' || c == '\t' || (static_cast<unsigned char>(c) < 0x20)) ? ' ' : c;
    return out;
}
inline bool SafeKey(std::string_view key) {
    return !key.empty() && key.size() <= 128 &&
           std::all_of(key.begin(), key.end(), [](char c) { return c > ' ' && c != '=' && static_cast<unsigned char>(c) < 0x7f; });
}
template <class Fn> inline void Lines(std::string_view text, Fn&& each) {
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        auto line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        each(line);
        start = end + 1;
    }
}
} // namespace SettingsDetail

/// The `.options` file: an "option=<key>" line opens each setting, then its label, info, default and
/// one "value=<value>\t<label>" line a value.
inline std::string SerializeOptionInfo(const std::vector<OptionInfo>& options) {
    using SettingsDetail::Clean;
    std::string text;
    for (const auto& option : options) {
        if (!SettingsDetail::SafeKey(option.key) || option.values.size() < 2) continue;
        text += "option=" + option.key + "\n";
        text += "label=" + Clean(option.label) + "\n";
        if (!option.info.empty()) text += "info=" + Clean(option.info) + "\n";
        text += "default=" + Clean(option.default_value) + "\n";
        for (const auto& [value, label] : option.values) text += "value=" + Clean(value) + "\t" + Clean(label) + "\n";
    }
    return text;
}

/// The file read back; a setting with fewer than two values, or whose default is none of them, is left out.
inline std::vector<OptionInfo> ParseOptionInfo(std::string_view text) {
    std::vector<OptionInfo> out;
    const auto finish = [&] {
        if (out.empty()) return;
        auto& last = out.back();
        const bool known = std::any_of(last.values.begin(), last.values.end(), [&](const auto& v) { return v.first == last.default_value; });
        if (last.values.size() < 2 || !known) out.pop_back();
    };
    SettingsDetail::Lines(text, [&](std::string_view line) {
        const auto eq = line.find('=');
        if (eq == std::string_view::npos) return;
        const auto key = line.substr(0, eq), value = line.substr(eq + 1);
        if (key == "option") {
            finish();
            if (SettingsDetail::SafeKey(value)) out.push_back({std::string{value}});
            else out.push_back({}); // Its lines are read and the whole setting dropped by finish().
            return;
        }
        if (out.empty()) return;
        auto& option = out.back();
        if (key == "label") option.label = value;
        else if (key == "info") option.info = value;
        else if (key == "default") option.default_value = value;
        else if (key == "value" && out.back().values.size() < 256) {
            const auto tab = value.find('\t');
            option.values.emplace_back(std::string{value.substr(0, tab)},
                                       std::string{tab == std::string_view::npos ? value : value.substr(tab + 1)});
        }
    });
    finish();
    out.erase(std::remove_if(out.begin(), out.end(), [](const OptionInfo& o) { return o.key.empty(); }), out.end());
    return out;
}

/// The player's choices in `consoles/<console>.txt`.
inline std::map<std::string, std::string> ParseConsoleOptions(std::string_view text) {
    std::map<std::string, std::string> out;
    SettingsDetail::Lines(text, [&](std::string_view line) {
        if (!line.starts_with("core.")) return;
        const auto eq = line.find('=');
        if (eq == std::string_view::npos || eq <= 5) return;
        out[std::string{line.substr(5, eq - 5)}] = std::string{line.substr(eq + 1)};
    });
    return out;
}

/// The file with one setting changed: its line goes away when the value is the core's default (as the
/// game's menu writes it), every other line stays as it was.
inline std::string SetConsoleOption(std::string_view text, std::string_view key, std::string_view value,
                                    std::string_view default_value) {
    std::string out;
    const std::string prefix = "core." + std::string{key} + "=";
    SettingsDetail::Lines(text, [&](std::string_view line) {
        if (line.starts_with(prefix) || line.empty()) return;
        out.append(line);
        out += '\n';
    });
    if (SettingsDetail::SafeKey(key) && value != default_value) out += prefix + SettingsDetail::Clean(value) + "\n";
    return out;
}

/// The file with every core setting gone (back to the core's defaults); other lines stay.
inline std::string ClearConsoleOptions(std::string_view text) {
    std::string out;
    SettingsDetail::Lines(text, [&](std::string_view line) {
        if (line.starts_with("core.") || line.empty()) return;
        out.append(line);
        out += '\n';
    });
    return out;
}

/// The value a setting has: the player's, or the default when the player's is none of its values.
inline const std::string& CurrentValue(const OptionInfo& option, const std::map<std::string, std::string>& chosen) {
    if (const auto found = chosen.find(option.key); found != chosen.end())
        for (const auto& value : option.values)
            if (value.first == found->second) return value.first;
    return option.default_value;
}

/// The next or previous value of a setting, from `current`.
inline std::string NextValue(const OptionInfo& option, std::string_view current, bool previous) {
    if (option.values.empty()) return std::string{current};
    const auto count = option.values.size();
    std::size_t at = 0;
    for (std::size_t i = 0; i < count; ++i)
        if (option.values[i].first == current) at = i;
    return option.values[(at + (previous ? count - 1 : 1)) % count].first;
}

} // namespace Jadyx::Classic
