// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_progress.h"
#include "arara/achievements/store.hpp"
#include <functional>
#include <optional>
#include <vector>
namespace Jadyx::AchievementView {
using ResolveGame=std::function<std::optional<std::string>(std::string_view)>;
inline LibraryAchievementProgress LibraryProgress(
    const arara::achievements::HubSnapshot& snapshot,
    const std::vector<std::string>& paths,const ResolveGame& resolve,
    std::wstring_view label){
    LibraryAchievementProgress out;
    if(!resolve||label.empty()||snapshot.profile.id.empty())return out;
    std::map<std::string,const arara::achievements::GameSummary*,std::less<>> indexed;
    for(const auto& g:snapshot.games)indexed.emplace(g.game.game_id,&g);
    for(const auto& path:paths){
        auto id=resolve(path);
        if(!id)continue;
        auto it=indexed.find(*id);
        if(it==indexed.end())continue;
        const auto& g=*it->second;
        AchievementProgress p{g.eligible_earned,g.eligible,g.metadata_only,std::wstring(label)};
        if(p.Visible())out.emplace(path,std::move(p));
    }
    return out;
}
}
