// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The pictures that imitate a screen: "TV lines (CRT)", the dark band a CRT television showed between
// the lines the console drew; "Old TV", the same with the darker edges of a curved tube; "Handheld
// screen (LCD)", the grid between the pixels of a Game Boy's or a DS's screen. Kept apart from the
// presenter so the PC tests can check them.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Jadyx::Classic {

/// The lines the console drew, from the picture's height. A core that draws on the GPU at a higher
/// resolution (PlayStation at 4x, PSP at 3x) hands a taller picture; the bands follow the console's
/// own lines, about 240 of them, not the upscaled ones. Interlaced pictures (480 lines) also get 240.
inline std::uint32_t TvLineCount(std::uint32_t height) {
    if (height <= 300) return height;
    const auto scale = std::max<std::uint32_t>(1, static_cast<std::uint32_t>(std::lround(height / 240.0)));
    return std::max<std::uint32_t>(1, height / scale);
}

/// The darkness of the rows of one line, top to bottom, out of 255: the line itself, then its band.
/// Stretched with linear filtering over the picture, each line fades into the band after it.
inline constexpr std::array<std::uint8_t, 4> TvLinePattern{0, 10, 100, 45};

/// The console's own pixels across and down, from the picture's size: like the TV lines, a picture the
/// GPU drew larger (PSP at 3x) keeps the grid of the console's pixels, not of the upscaled ones.
struct PixelGrid {
    std::uint32_t columns{}, rows{};
};
/// The scale is the smaller of the two the sides suggest, so the Nintendo DS's two screens one above the
/// other (256x384) stay 256x384 rather than reading as one screen drawn twice as large.
inline PixelGrid ConsolePixels(std::uint32_t width, std::uint32_t height) {
    if (!width || !height) return {};
    std::uint32_t scale = 1;
    if (height > 300) {
        const auto by_height = std::lround(height / 240.0), by_width = std::lround(width / 256.0);
        scale = static_cast<std::uint32_t>(std::max<long>(1, std::min(by_height, by_width)));
    }
    return {std::max<std::uint32_t>(1, width / scale), std::max<std::uint32_t>(1, height / scale)};
}

/// One pixel of a handheld's LCD, 4x4, as darkness out of 255: the pixel, then the thin gap to its
/// right and below it, darker where the two gaps meet. Tiled once over each of the console's pixels.
inline constexpr std::size_t LcdCell = 4;
inline constexpr std::array<std::uint8_t, LcdCell * LcdCell> LcdGridPattern{
    0,  0,  0,  70,
    0,  0,  0,  70,
    0,  0,  0,  70,
    70, 70, 70, 110};

/// The curved tube's edges: from the centre out, clear up to `clear` of the way to a corner, then
/// darker up to `edge` (out of 1) at the corner itself.
struct Vignette {
    float clear{0.62f};
    float edge{0.55f};
};
inline constexpr Vignette OldTvVignette{};

} // namespace Jadyx::Classic
