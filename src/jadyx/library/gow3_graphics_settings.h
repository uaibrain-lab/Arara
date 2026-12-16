// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace Jadyx {
// Exact keys and values consumed by the original Xbox loader. Keep all other
// graphics.cfg entries intact, including those written by the engine menu.
inline constexpr std::array<std::string_view, 5> Gow3GraphicsKeys{
    "render_resolution", "async_shaders", "deferred_readback", "stale_readback", "preload_shaders"};
inline constexpr std::size_t Gow3PreloadRow = 4; ///< Arara's own: prepare and load shaders before the game.
inline constexpr std::array<std::string_view, 4> Gow3Resolutions{"720p", "900p", "native", "4K"};
inline constexpr std::array<std::wstring_view, 4> Gow3ResolutionLabels{L"720p", L"900p", L"1080p", L"4K"};
struct Gow3GraphicsSettings { std::array<std::size_t, Gow3GraphicsKeys.size()> choices{0, 1, 1, 1, 1}; };

inline Gow3GraphicsSettings ParseGow3Graphics(std::string_view text) {
    Gow3GraphicsSettings result;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end+1);
        if (line.ends_with('\r')) line.remove_suffix(1);
        const auto eq = line.find('=');
        if (eq == std::string_view::npos) continue;
        const auto key = line.substr(0, eq), value = line.substr(eq+1);
        for (std::size_t i = 0; i < Gow3GraphicsKeys.size(); ++i) {
            if (key != Gow3GraphicsKeys[i]) continue;
            if (i == 0) {
                for (std::size_t j = 0; j < Gow3Resolutions.size(); ++j)
                    if (value == Gow3Resolutions[j]) result.choices[i] = j;
            } else if (value == "0" || value == "1") result.choices[i] = value == "1";
        }
    }
    return result;
}
inline std::string UpdateGow3Graphics(std::string_view text, const Gow3GraphicsSettings& settings) {
    std::string result;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end+1);
        if (line.ends_with('\r')) line.remove_suffix(1);
        const auto eq = line.find('=');
        bool owned = false;
        if (eq != std::string_view::npos)
            for (auto key : Gow3GraphicsKeys) if (line.substr(0,eq) == key) owned = true;
        if (!owned) { result.append(line); result.push_back('\n'); }
    }
    for (std::size_t i = 0; i < Gow3GraphicsKeys.size(); ++i) {
        result.append(Gow3GraphicsKeys[i]); result.push_back('=');
        if (i == 0) result.append(Gow3Resolutions[settings.choices[i] % Gow3Resolutions.size()]);
        else result.push_back(settings.choices[i] ? '1' : '0');
        result.push_back('\n');
    }
    return result;
}

// Change only the selected setting. Preserve all other lines (including
// unrecognized values of known keys), comments and line endings verbatim.
inline std::string UpdateGow3GraphicsChoice(std::string_view text, std::size_t row,
                                            std::size_t choice) {
    if (row >= Gow3GraphicsKeys.size()) return std::string{text};
    const auto key = Gow3GraphicsKeys[row];
    std::string result;
    while (!text.empty()) {
        const auto end = text.find('\n');
        const auto line = text.substr(0, end);
        const auto eq = line.find('=');
        if (eq == std::string_view::npos || line.substr(0, eq) != key) {
            result.append(line);
            if (end != std::string_view::npos) result.push_back('\n');
        }
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
    }
    if (!result.empty() && result.back() != '\n') result.push_back('\n');
    result.append(key);
    result.push_back('=');
    if (row == 0) result.append(Gow3Resolutions[choice % Gow3Resolutions.size()]);
    else result.push_back(choice ? '1' : '0');
    result.push_back('\n');
    return result;
}
} // namespace Jadyx
