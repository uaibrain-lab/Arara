// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The "TV lines (CRT)" picture: the dark band a CRT television showed between the lines the console
// drew. Kept apart from the presenter so the PC tests can check it.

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

} // namespace Jadyx::Classic
