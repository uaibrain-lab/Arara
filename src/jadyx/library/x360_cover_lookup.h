// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Where the box art and the name of an Xbox 360 title are looked up, by its id: the open x360db archive
// (github.com/xenia-manager/x360db). A disc image or a .xex says nothing but that id.

#include <algorithm>
#include <string>
#include <string_view>

namespace Jadyx::X360Cover {

inline bool IsTitle(std::string_view hex) {
    return hex.size() == 8 && hex != "00000000" && std::all_of(hex.begin(), hex.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
    });
}
/// Empty when `hex` is not a title id as TitleHex writes it.
inline std::string BoxArtUrl(std::string_view hex) {
    return IsTitle(hex) ? "https://raw.githubusercontent.com/xenia-manager/x360db/main/titles/" + std::string{hex} + "/artwork/boxart.jpg" : std::string{};
}
inline std::string InfoUrl(std::string_view hex) {
    return IsTitle(hex) ? "https://raw.githubusercontent.com/xenia-manager/x360db/main/titles/" + std::string{hex} + "/info.json" : std::string{};
}
/// A name fit to show, from the archive's text: one line, no spaces around it, not endless.
inline std::string CleanName(std::string_view name) {
    std::string out;
    for (const char c : name) out += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
    const auto first = out.find_first_not_of(' ');
    if (first == std::string::npos) return {};
    out = out.substr(first, out.find_last_not_of(' ') - first + 1);
    return out.size() <= 160 ? out : std::string{};
}

} // namespace Jadyx::X360Cover
