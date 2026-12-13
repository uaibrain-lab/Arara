// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "video_core/performance_overlay.h"

namespace Jadyx {
struct Gow3HudPreference { bool shown{}; unsigned items{}; };
// Translate the host bits into the native SpartanPerfStats ABI.
// Unsupported diagnostics (Hitch, Network) do not create a blank overlay.
constexpr Gow3HudPreference Gow3HudDefaults(bool shown, std::uint32_t mask) noexcept {
    namespace Item = VideoCore::OverlayItem;
    const unsigned items = ((mask & Item::Fps) ? 1u : 0u) |
        ((mask & Item::FrameTime) ? 2u : 0u) |
        ((mask & Item::Gpu) ? 8u : 0u) |
        ((mask & Item::Cpu) ? 16u : 0u) |
        ((mask & Item::Memory) ? 32u : 0u);
    return {shown && items != 0, items};
}
} // namespace Jadyx
