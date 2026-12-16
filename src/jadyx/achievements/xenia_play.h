// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// One Xbox 360 game in the active profile: its play time, and the achievements the game itself
// declares and gives. The engine only calls Receive, which copies; a worker owns the database.
#include "arara/achievements/xenia.hpp"
#include "jadyx/achievements/achievement_runtime.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
namespace Jadyx::AchievementView {
struct XeniaAward {
    std::string title;
    std::uint32_t points=0;
    std::shared_ptr<const arara::achievements::Image> icon;
};
class XeniaPlay final : public PlayListener {
public:
    // Before the engine is created, on an MTA worker. Null without a profile or when the history
    // cannot take the session: the game still plays and its time is counted as any other's.
    static std::shared_ptr<XeniaPlay> Begin(std::uint32_t title,std::uint64_t player,const std::string& name);
    ~XeniaPlay()override;
    // The engine's achievement sink. `context` is the XeniaPlay.
    static int Receive(void* context,std::uint32_t kind,std::uint64_t xuid,std::uint32_t title,std::uint32_t id,
        std::uint32_t points,std::uint32_t secret,const char* game,const char* label,const char* description,
        const std::uint8_t* icon,std::uint32_t icon_size)noexcept;
    void Played(std::uint64_t seconds)override{played_=seconds;}
    bool Earned(std::int32_t,std::int32_t)override{return false;} // They come through Receive.
    // An achievement earned for the first time, to show over the game. Any thread.
    std::optional<XeniaAward> TakeAward();
    // Only after the engine was released.
    void Finish();
private:
    XeniaPlay(Runtime& runtime,const std::string& profile,std::uint32_t title,std::uint64_t player);
    void Run()noexcept;
    arara::achievements::XeniaAdapter adapter_;
    std::set<std::uint32_t> known_; // Earned before, or already shown.
    std::atomic<std::uint64_t> played_{0};
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<XeniaAward> awards_;
    bool stopping_=false;
    std::thread worker_;
};
}
