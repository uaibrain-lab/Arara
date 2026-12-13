// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/ps2_graphics_settings.h"
#include "video_core/performance_overlay.h"

namespace Jadyx {
// Inherit global HUD choices only where neither PS2 profile has an explicit value.
// Never persist these effective values back to a user's profile.
inline void ApplyPs2PerformanceDefaults(Ps2GraphicsSettings& settings, bool shown,
                                        std::uint32_t mask) {
    namespace Item = VideoCore::OverlayItem;
    for (std::size_t i = 0; i < Ps2Rows.size(); ++i) {
        const auto& row = Ps2Rows[i];
        if (std::string_view(row.section) != "Graphics" || settings.values[i] != -1)
            continue;
        const std::string_view key = row.key;
        if (key == "ShowFPS") settings.values[i] = shown && (mask & Item::Fps);
        else if (key == "ShowCPU") settings.values[i] = shown && (mask & Item::Cpu);
        else if (key == "ShowGPU") settings.values[i] = shown && (mask & Item::Gpu);
        else if (key == "ShowSpeed" || key == "ShowVPS" || key == "ShowResolution")
            settings.values[i] = 0;
    }
}
} // namespace Jadyx
