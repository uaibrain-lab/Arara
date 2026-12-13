// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/ps2_performance_defaults.h"
#include <stdexcept>
using namespace Jadyx;
void Check(bool ok) { if (!ok) throw std::runtime_error("PS2 HUD preference"); }
int main() {
    auto find = [](std::string_view key) {
        for (std::size_t i = 0; i < Ps2Rows.size(); ++i)
            if (std::string_view(Ps2Rows[i].section) == "Graphics" &&
                std::string_view(Ps2Rows[i].key) == key) return i;
        throw std::runtime_error("missing row");
    };
    const auto fps = find("ShowFPS"), cpu = find("ShowCPU"), gpu = find("ShowGPU");
    const auto speed = find("ShowSpeed"), vps = find("ShowVPS");
    Ps2GraphicsSettings defaults;
    ApplyPs2PerformanceDefaults(defaults, false, VideoCore::OverlayItem::All);
    Check(defaults.values[fps] == 0 && defaults.values[cpu] == 0 && defaults.values[gpu] == 0);
    Check(defaults.values[speed] == 0 && defaults.values[vps] == 0);
    Ps2GraphicsSettings global, game;
    global.values[cpu] = 1; game.values[fps] = 0;
    auto effective = MergePs2Settings(global, game);
    ApplyPs2PerformanceDefaults(effective, true, VideoCore::OverlayItem::Fps | VideoCore::OverlayItem::Gpu);
    Check(effective.values[fps] == 0 && effective.values[cpu] == 1 && effective.values[gpu] == 1);
    Check(global.values[gpu] == -1 && game.values[gpu] == -1);
}
