// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/profile_portal.h"
#include "arara/achievements/session.hpp"
#include "arara/achievements/ps2_worker.hpp"
#include "jadyx/app/ps2_achievement_runtime.h"
#include <chrono>
#include <map>
#include <mutex>
#include "jadyx/settings/uwp_system_settings.h"
#include "jadyx/storage/utf8.h"
#include <filesystem>
#include <stdexcept>
#include <objbase.h>
#include <winrt/Windows.Storage.h>
namespace Jadyx::AchievementView {
inline std::string DatabasePath(){
    const auto folder=std::filesystem::path(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str());
    return Utf16ToUtf8((folder/L"arara-achievements.sqlite3").wstring());
}
inline std::string NewProfileId(){
    GUID guid{};
    wchar_t value[39]{};
    if(FAILED(CoCreateGuid(&guid))||StringFromGUID2(guid,value,39)!=39)
        throw std::runtime_error("profile identity generation failed");
    return Utf16ToUtf8(value);
}
// Only verified, separately authorized executable rules belong here. The
// metadata-only catalogue/portal must not populate this map.
struct TrustedPs2Rules {
    std::string title,hash;
    std::uint32_t crc=0;
    std::vector<arara::achievements::LocalPs2Rule> rules;
};
struct Runtime {
    arara::achievements::Store store;
    arara::achievements::SessionService sessions;
    // Shared Store and SessionService remain the sole universal owners.
    std::mutex ps2_mutex;
    std::map<std::string,TrustedPs2Rules,std::less<>> ps2_rules;
    std::shared_ptr<arara::achievements::Ps2SessionWorker> ps2_worker;
    void SetTrustedPs2Rules(std::string logical_path,TrustedPs2Rules rules){
        if(logical_path.empty())throw std::invalid_argument("PS2 logical path is empty");
        std::lock_guard lock(ps2_mutex);
        ps2_rules.insert_or_assign(std::move(logical_path),std::move(rules));
    }
    // Invoked on the launch preparation worker; never on the guest/render thread.
    std::shared_ptr<Jadyx::Ps2AchievementLease> PreparePs2(std::string_view logical_path){
        using namespace arara::achievements;
        std::lock_guard lock(ps2_mutex);
        if(ps2_worker&&!ps2_worker->finished())return {};
        ps2_worker.reset();
        const auto rule=ps2_rules.find(logical_path);
        if(rule==ps2_rules.end()||rule->second.rules.empty())return {};
        const auto profile=store.active_profile();
        if(!profile)return {};
        const auto& r=rule->second;
        auto lease=std::make_shared<Jadyx::Ps2AchievementLease>();
        const auto at=std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        auto worker=std::make_shared<Ps2SessionWorker>(store,sessions,*profile,r.title,r.hash,r.crc,r.rules,NewProfileId(),at);
        const auto& binding=worker->binding();
        lease->hash=binding.hash;lease->crc=binding.crc;
        lease->addresses=binding.addresses;lease->widths=binding.widths;
        lease->sink=&Ps2SessionWorker::receive;lease->context=worker;
        lease->post=[worker](Jadyx::Ps2AchievementPhase phase){
            switch(phase){
            case Jadyx::Ps2AchievementPhase::running:worker->post(Ps2Phase::running);break;
            case Jadyx::Ps2AchievementPhase::paused:worker->post(Ps2Phase::paused);break;
            case Jadyx::Ps2AchievementPhase::stopping:worker->post(Ps2Phase::stopping);break;
            case Jadyx::Ps2AchievementPhase::released:worker->post(Ps2Phase::released);break;
            case Jadyx::Ps2AchievementPhase::faulted:worker->post(Ps2Phase::faulted);break;
            }
        };
        ps2_worker=std::move(worker);
        return lease;
    }
    ~Runtime(){
        // Even a faulted native lease can outlive the library. Join its I/O
        // worker before destroying the universal session service and Store.
        if(ps2_worker){ps2_worker->post(arara::achievements::Ps2Phase::released);ps2_worker->join();}
    }
    Runtime():store(DatabasePath()),sessions(store){
        // Do not generate a replacement identity on each library visit.
        // Only bootstrap an empty database from the existing local name.
        if(store.active_profile())return;
        const auto profiles=store.profiles();
        if(profiles.size()==1){store.select_profile(profiles.front().id);return;}
        if(!profiles.empty())return; // multiple profiles require explicit selection
        const auto settings=LoadSystemSettings();
        const auto id=NewProfileId();
        store.create_and_select_profile(id,Utf16ToUtf8(settings.user_name.empty()?std::wstring(DefaultUserName):settings.user_name));
    }
};
// Sole process-wide service: repeated library construction does not recover
// a live guest session or duplicate a profile. The shared host must reuse it.
inline Runtime& GetRuntime(){
    static Runtime runtime;
    static std::once_flag register_ps2;
    std::call_once(register_ps2,[]{Jadyx::RegisterPs2AchievementProvider(
        [](std::string_view logical_path){return runtime.PreparePs2(logical_path);});});
    return runtime;
}
}
