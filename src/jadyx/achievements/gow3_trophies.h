// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// God of War III's own trophies, from the player's own game files into the profile. Nothing here
// talks to a network or ships a name, a picture or a key.
#include <array>
#include <cstdint>
#include <filesystem>
namespace Jadyx::AchievementView {
struct Gow3TrophySet {
    std::array<std::uint32_t,4> valid{},earned{},required{};
    int platinum=-1;
    bool ready=false;
};
// On the boot preparation worker (MTA), before the engine runs. Without a readable package the
// game still plays and its time still counts; it only earns nothing here.
Gow3TrophySet PrepareGow3Trophies(const std::filesystem::path& dump);
}
