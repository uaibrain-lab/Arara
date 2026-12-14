// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace Jadyx {
// The universal service prepares this on its worker, using its existing Store,
// active local profile and trusted exact-revision rules. No database on the UI
// or emulation thread. The provider may return null for catalogue-only titles.
enum class Ps2AchievementPhase { running, paused, stopping, released, faulted };
struct Ps2AchievementLease {
    using Sink = void (*)(void*,std::uint64_t,const std::uint32_t*,std::uint32_t);
    std::string hash;
    std::uint32_t crc=0;
    std::vector<std::uint32_t> addresses,widths;
    Sink sink=nullptr;
    std::shared_ptr<void> context;
    // Post to the universal service's serial worker; must not block or reenter the core.
    std::function<void(Ps2AchievementPhase)> post;
    bool Valid() const {
        if(hash.size()!=32||!crc||addresses.empty()||addresses.size()>512||
           addresses.size()!=widths.size()||!sink||!context||!post)return false;
        for(char c:hash)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
        for(std::size_t i=0;i<addresses.size();++i)
            if((widths[i]!=1&&widths[i]!=2&&widths[i]!=4)||
               std::uint64_t(addresses[i])+widths[i]>32u*1024u*1024u)return false;
        return true;
    }
    void Post(Ps2AchievementPhase phase) const noexcept {
        try{if(post)post(phase);}catch(...){}
    }
};
using Ps2AchievementProvider=std::function<std::shared_ptr<Ps2AchievementLease>(std::string_view)>;
inline std::mutex ps2_achievement_provider_mutex;
inline Ps2AchievementProvider ps2_achievement_provider;
inline void RegisterPs2AchievementProvider(Ps2AchievementProvider provider){
    std::lock_guard lock(ps2_achievement_provider_mutex);
    ps2_achievement_provider=std::move(provider);
}
inline std::shared_ptr<Ps2AchievementLease> AcquirePs2AchievementLease(std::string_view logical_path){
    Ps2AchievementProvider provider;
    {std::lock_guard lock(ps2_achievement_provider_mutex);provider=ps2_achievement_provider;}
    return provider?provider(logical_path):nullptr;
}
// The engine may still own a raw callback pointer after a teardown failure.
// Retain the object for the life of the process; never free it and start another VM.
inline std::shared_ptr<Ps2AchievementLease> ps2_faulted_achievement_lease;
}
