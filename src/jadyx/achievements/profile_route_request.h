// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string_view>

namespace Jadyx::AchievementView {
enum class ProfileRoute { closed,menu,edit,avatar,achievements,statistics,recap,profiles };

constexpr bool CanApplyProfileRoute(ProfileRoute requested, ProfileRoute current,
    std::string_view profile, std::int64_t revision,
    std::string_view stored_profile, std::int64_t stored_revision,
    std::string_view displayed_profile, std::int64_t displayed_revision) {
    return requested==current && profile==stored_profile && revision==stored_revision &&
        profile==displayed_profile && revision==displayed_revision;
}
}
