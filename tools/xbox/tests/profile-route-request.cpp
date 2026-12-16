// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/achievements/profile_route_request.h"
using Jadyx::AchievementView::CanApplyProfileRoute;
using Jadyx::AchievementView::ProfileRoute;

constexpr auto Achievements=ProfileRoute::achievements;
constexpr auto Profiles=ProfileRoute::profiles;
static_assert(CanApplyProfileRoute(Achievements,Achievements,"a",4,"a",4,"a",4));
static_assert(!CanApplyProfileRoute(Achievements,Profiles,"a",4,"a",4,"a",4));
static_assert(!CanApplyProfileRoute(Achievements,Achievements,"a",4,"b",5,"a",4));
static_assert(!CanApplyProfileRoute(Achievements,Achievements,"a",4,"a",6,"a",4));
static_assert(!CanApplyProfileRoute(Achievements,Achievements,"a",4,"a",4,"a",2));
static_assert(!CanApplyProfileRoute(Achievements,Achievements,"a",4,"",0,"a",4));
static_assert(CanApplyProfileRoute(Profiles,Profiles,"",0,"",0,"",0));
int main(){}
