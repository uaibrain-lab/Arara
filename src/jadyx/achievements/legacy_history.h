// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arara/achievements/store.hpp"
#include "jadyx/library/play_history.h"
#include <functional>
#include <limits>
#include <optional>
#include <map>
namespace Jadyx::AchievementView {
struct LegacyPreview {
    std::vector<arara::achievements::LegacyPlay> rows;
    std::vector<std::string> unresolved_paths;
    std::uint64_t seconds=0,launches=0;
};
// Only accept IDs verified by the caller using native metadata or an exact
// catalog alias. A filename or extension is not enough. No raw path enters DB.
using ResolveLegacy=std::function<std::optional<std::string>(std::string_view,const PlayRecord&)>;
inline LegacyPreview PreviewLegacy(const PlayHistory& frozen,std::string_view origin,const ResolveLegacy& resolve){
    if(origin.empty()||!resolve)throw std::invalid_argument("missing frozen migration identity");
    LegacyPreview out;
    std::map<std::string,arara::achievements::LegacyPlay> grouped;
    for(const auto& [path,r]:frozen){
        if(r.last_played<=0)continue;
        auto game=resolve(path,r);
        if(!game||game->empty()){out.unresolved_paths.push_back(path);continue;}
        if(r.seconds>3153600000ULL||r.sessions>10000000)throw std::invalid_argument("legacy history exceeds limits");
        auto& row=grouped[*game];row.origin=origin;row.game_id=*game;
        if(r.seconds>static_cast<std::uint64_t>(3153600000LL-row.seconds)||
           r.sessions>static_cast<std::uint64_t>(10000000-row.launches))throw std::invalid_argument("legacy aggregate exceeds limits");
        row.seconds+=static_cast<std::int64_t>(r.seconds);row.launches+=r.sessions;
        row.last_played=std::max(row.last_played,r.last_played);
    }
    for(auto& [id,row]:grouped){out.seconds+=row.seconds;out.launches+=row.launches;out.rows.push_back(std::move(row));}
    return out;
}
// Caller must freeze source before new tracking, show preview, obtain user
// confirmation, register verified games, and persist the same origin on retry.
// Refuse a partial migration to avoid permanently losing unresolved history.
inline void ApplyLegacy(arara::achievements::Store& store,const std::string& profile,const LegacyPreview& preview){
    if(!preview.unresolved_paths.empty())throw std::invalid_argument("unresolved legacy games");
    store.import_legacy(profile,preview.rows);
}
}
