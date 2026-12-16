// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The games on the console, told to the profile: their names, covers and earlier play time.
// Portable, for the library's worker.
#include "jadyx/achievements/play_recorder.h"
#include <set>
namespace Jadyx::AchievementView {
struct LibraryGame {
    arara::achievements::Game game;
    EarlierPlay earlier;
    /// False while the library has not read what identifies it (a title id, a disc serial).
    bool identified=true;
    std::function<std::optional<arara::achievements::Image>()> cover; ///< Called only when none is kept.
};
// One game that cannot be registered never keeps the others out.
inline void SyncPlayedLibrary(arara::achievements::Store& store,const std::vector<LibraryGame>& games){
    const auto profile=store.active_profile();
    if(!profile)return;
    std::map<std::string,arara::achievements::GameProgress> known;
    for(auto& row:store.games(*profile)){auto id=row.game_id;known.emplace(std::move(id),std::move(row));}
    std::set<std::string> present,uncertain;
    for(const auto& entry:games){
        // Absence proves nothing while some file of the platform is still unread.
        if(!entry.identified){uncertain.insert(entry.game.platform);continue;}
        present.insert(entry.game.id);
        try{
            RegisterPlayedGame(store,entry.game,entry.earlier);
            const auto row=known.find(entry.game.id);
            if(row==known.end()||!row->second.installed)store.set_installed(entry.game.id,true);
            if(entry.cover&&(row==known.end()||row->second.artwork.empty()))
                if(const auto image=entry.cover())store.set_game_artwork(entry.game.id,store.put_image(*image));
        }catch(const std::exception&){}
    }
    for(const auto& [id,row]:known)
        if(row.installed&&!present.contains(id)&&!uncertain.contains(row.platform))
            try{store.set_installed(id,false);}catch(const std::exception&){}
}
}
