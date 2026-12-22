// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A classic game's cheat codes, as RetroArch keeps them in a .cht file: "cheats = N", then for each
// "cheatK_desc", "cheatK_code" and "cheatK_enable". Arara keeps one beside the game's states
// ("cheats.cht" in its folder); the Portal sends it, and the game's menu turns each code on or off.
// The core applies the codes it understands (retro_cheat_set); what each console's codes look like is
// its core's business.

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace Jadyx::Classic {

struct Cheat {
    std::string description, code;
    bool enabled{};
    bool operator==(const Cheat&) const = default;
};

inline constexpr std::size_t CheatLimit = 500;

namespace CheatText {
inline std::string_view Trim(std::string_view text) {
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) text.remove_prefix(1);
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r')) text.remove_suffix(1);
    return text;
}
inline std::string Unquote(std::string_view value) {
    value = Trim(value);
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') value = value.substr(1, value.size() - 2);
    return std::string{value};
}
} // namespace CheatText

/// The codes of a .cht file, in its order; a code with no text is left out.
inline std::vector<Cheat> ParseCheats(std::string_view text) {
    using namespace CheatText;
    std::vector<Cheat> cheats;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        const auto line = Trim(text.substr(start, end - start));
        start = end + 1;
        const auto eq = line.find('=');
        if (!line.starts_with("cheat") || eq == std::string_view::npos) continue;
        const auto key = Trim(line.substr(0, eq));
        const auto underscore = key.find('_');
        if (underscore == std::string_view::npos || underscore <= 5) continue;
        std::size_t index = 0;
        bool number = true;
        for (const char c : key.substr(5, underscore - 5)) {
            if (c < '0' || c > '9') { number = false; break; }
            index = index * 10 + static_cast<std::size_t>(c - '0');
            if (index >= CheatLimit) { number = false; break; }
        }
        if (!number) continue;
        if (cheats.size() <= index) cheats.resize(index + 1);
        const auto field = key.substr(underscore + 1);
        const auto value = Unquote(line.substr(eq + 1));
        if (field == "desc") cheats[index].description = value;
        else if (field == "code") cheats[index].code = value;
        else if (field == "enable") cheats[index].enabled = value == "true" || value == "1";
    }
    std::erase_if(cheats, [](const Cheat& cheat) { return cheat.code.empty(); });
    for (std::size_t i = 0; i < cheats.size(); ++i)
        if (cheats[i].description.empty()) cheats[i].description = "Cheat " + std::to_string(i + 1);
    return cheats;
}

inline std::string SerializeCheats(const std::vector<Cheat>& cheats) {
    std::string text = "cheats = " + std::to_string(cheats.size()) + "\n\n";
    for (std::size_t i = 0; i < cheats.size(); ++i) {
        const auto n = "cheat" + std::to_string(i);
        std::string description = cheats[i].description, code = cheats[i].code;
        std::erase(description, '"');
        std::erase(code, '"');
        text += n + "_desc = \"" + description + "\"\n";
        text += n + "_code = \"" + code + "\"\n";
        text += n + "_enable = " + (cheats[i].enabled ? "true" : "false") + "\n\n";
    }
    return text;
}

} // namespace Jadyx::Classic
