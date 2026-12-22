// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Play time of every engine into the one profile history. The boot loops only publish how many
// seconds were played; a worker owns the database, so a slow disk never holds up a frame.
// Portable: no WinRT, no Eden. The host adapter is achievement_runtime.h.
#include "arara/achievements/session.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>
namespace Jadyx::AchievementView {
enum class PlayPlatform { Switch, Ps2, Xbox360, Gow3, Classic };
// The identity of a game outlives its file: renaming, moving or removing it keeps the history.
// Only a file that names no title id nor serial falls back to its own name.
inline arara::achievements::Game PlayedGame(PlayPlatform platform,std::uint64_t program_id,
    std::string_view serial,std::string_view file_stem,std::string_view title){
    arara::achievements::Game game;
    std::string key;
    switch(platform){
    case PlayPlatform::Switch:
        game.platform="switch";
        if(program_id){
            char id[17];
            std::snprintf(id,sizeof id,"%016llx",static_cast<unsigned long long>(program_id&~std::uint64_t{0x1FFF}));
            key=id;
        }
        break;
    case PlayPlatform::Ps2: game.platform="ps2";key=serial;break;
    case PlayPlatform::Xbox360: game.platform="xbox360";key=serial;break;
    case PlayPlatform::Gow3: game.platform="ps4";key="gow3";break;
    // The console's id (classic_systems.h) in place of a serial: a cartridge has none to read.
    case PlayPlatform::Classic: game.platform=serial.empty()?std::string{"classic"}:std::string{serial};break;
    }
    if(key.empty()){
        // 512 bytes is the store's limit for an identifier; cut on a character boundary.
        auto stem=file_stem.substr(0,400);
        if(stem.size()<file_stem.size())
            while(!stem.empty()&&(static_cast<unsigned char>(file_stem[stem.size()])&0xC0)==0x80)stem.remove_suffix(1);
        key="file:"+std::string{stem};
    }
    game.id=game.platform+":"+key;
    // A classic game's id keeps its console (psx:file:...), and its platform is "classic", as the
    // library registers it (profile_library.cpp): a session under the console's id was refused as
    // another platform's game, and the classic consoles' play time never reached the profile.
    if(platform==PlayPlatform::Classic)game.platform="classic";
    game.title=title.empty()?std::string{file_stem.empty()?std::string_view{key}:file_stem}:std::string{title};
    return game;
}
// What was counted before this history existed. Taken over once, into the only profile there is:
// with several profiles nobody can say whose it was. Returns whether it was taken over now.
struct EarlierPlay { std::int64_t seconds=0,launches=0,last_played=0; };
inline bool RegisterPlayedGame(arara::achievements::Store& store,const arara::achievements::Game& game,
    const EarlierPlay& earlier={}){
    store.upsert_game(game);
    if(earlier.last_played<=0||earlier.seconds<0||earlier.launches<0)return false;
    const auto profiles=store.profiles();
    if(profiles.size()!=1)return false;
    // Anything already known about this game includes it, or was counted alongside it.
    for(const auto& row:store.hub(profiles.front().id).games)
        if(row.game.game_id==game.id&&row.last_activity>0)return false;
    store.import_legacy(profiles.front().id,
        {{"play-history:"+game.id,game.id,earlier.seconds,earlier.launches,earlier.last_played}});
    return true;
}
class PlayRecorder {
public:
    using Report=std::function<void(std::string)>;
    struct Launch {
        arara::achievements::Game game;
        EarlierPlay earlier;
        std::string session_id;
        std::int64_t started_at=0;
        std::string source; ///< The engine whose own achievements this session may earn; else empty.
    };
    // `prepare` runs on the worker and may touch the disk; nothing here throws to the game.
    PlayRecorder(arara::achievements::Store& store,arara::achievements::SessionService& sessions,
        std::function<Launch()> prepare,Report report={},
        std::chrono::milliseconds period=std::chrono::seconds{5})
        :store_(store),sessions_(sessions),prepare_(std::move(prepare)),report_(std::move(report)),period_(period),
         worker_([this]{Run();}){}
    ~PlayRecorder(){Finish();}
    PlayRecorder(const PlayRecorder&)=delete;
    PlayRecorder& operator=(const PlayRecorder&)=delete;
    /// Seconds played so far in this session; never goes back.
    void Played(std::uint64_t seconds){
        auto known=played_.load(std::memory_order_relaxed);
        while(seconds>known&&!played_.compare_exchange_weak(known,seconds)){}
    }
    // Called by the engine: only copies. False means it was not taken, so the game must not count
    // it as earned. `also` is the platinum that came with it, or -1.
    bool Earned(std::int32_t id,std::int32_t also,std::int64_t at){
        {
            std::lock_guard lock(mutex_);
            if(stopping_||refused_||pending_.size()+2>PendingLimit)return false;
            try{
                pending_.reserve(pending_.size()+2);
                pending_.push_back({id,at});
                if(also>=0)pending_.push_back({also,at});
            }catch(...){return false;}
        }
        wake_.notify_one();return true;
    }
    void Finish(){
        {std::lock_guard lock(mutex_);stopping_=true;}
        wake_.notify_one();
        if(worker_.joinable())worker_.join();
    }
private:
    struct Award { std::int32_t id; std::int64_t at; };
    static constexpr std::size_t PendingLimit=256;
    void Say(const char* what,const char* why)noexcept{
        try{if(report_)report_(std::string{what}+": "+why);}catch(...){}
    }
    void Run()noexcept{
        arara::achievements::SessionToken token=0;
        try{
            auto launch=prepare_();
            RegisterPlayedGame(store_,launch.game,launch.earlier);
            const auto profile=store_.active_profile();
            if(!profile)throw std::runtime_error("no active profile");
            const bool awards=!launch.source.empty();
            token=sessions_.start(std::move(launch.session_id),*profile,launch.game.id,std::move(launch.source),
                launch.started_at,std::nullopt,true);
            // A session that only counts time has no right to hand out anything.
            if(!awards){std::lock_guard lock(mutex_);refused_=true;pending_.clear();}
        }catch(const std::exception& e){Say("session not recorded",e.what());}
        catch(...){Say("session not recorded","unknown");}
        if(!token){std::lock_guard lock(mutex_);refused_=true;pending_.clear();return;}
        bool said=false;
        for(bool last=false;!last;){
            std::vector<Award> awards;
            {
                std::unique_lock lock(mutex_);
                wake_.wait_for(lock,period_,[&]{return stopping_||!pending_.empty();});
                last=stopping_;awards.swap(pending_);
            }
            const auto keep=[&](std::size_t from){
                std::lock_guard lock(mutex_);
                pending_.insert(pending_.begin(),awards.begin()+static_cast<std::ptrdiff_t>(from),awards.end());
            };
            std::size_t done=0;
            try{
                for(;done<awards.size();++done)
                    if(sessions_.unlock(token,std::to_string(awards[done].id),awards[done].at)==
                       arara::achievements::EventResult::unsupported)Say("achievement outside the set",std::to_string(awards[done].id).c_str());
                sessions_.observe_elapsed(token,std::chrono::seconds{played_.load()});
            }catch(const std::exception& e){
                keep(done);
                if(!said){Say("history write failed, will retry",e.what());said=true;}
                // Do not spin on a full or busy disk while awards are waiting.
                if(!last)std::this_thread::sleep_for(std::min<std::chrono::milliseconds>(period_,std::chrono::milliseconds{500}));
            }catch(...){keep(done);}
            if(last)for(unsigned attempt=0;attempt<5;++attempt){
                try{
                    std::vector<Award> rest;
                    {std::lock_guard lock(mutex_);rest=pending_;}
                    for(const auto& award:rest){
                        sessions_.unlock(token,std::to_string(award.id),award.at);
                        std::lock_guard lock(mutex_);pending_.erase(pending_.begin());
                    }
                    sessions_.observe_elapsed(token,std::chrono::seconds{played_.load()});
                    sessions_.finish(token);return;
                }catch(const std::exception& e){Say("history close failed",e.what());}
                catch(...){}
                std::this_thread::sleep_for(std::chrono::milliseconds{100});
            }
        }
    }
    arara::achievements::Store& store_;
    arara::achievements::SessionService& sessions_;
    std::function<Launch()> prepare_;
    Report report_;
    std::chrono::milliseconds period_;
    std::atomic<std::uint64_t> played_{0};
    std::mutex mutex_;
    std::condition_variable wake_;
    std::vector<Award> pending_;
    bool stopping_=false,refused_=false;
    std::thread worker_; // last: starts after everything it uses
};
}
