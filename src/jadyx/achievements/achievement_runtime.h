// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/profile_portal.h"
#include "arara/achievements/session.hpp"
#include "arara/achievements/ps2_worker.hpp"
#include "arara/achievements/xenia.hpp"
#include "jadyx/app/xenia_achievement_runtime.h"
#include "jadyx/achievements/xenia_identity_review.h"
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
    std::mutex xenia_mutex;
    std::shared_ptr<Jadyx::XeniaAchievementWorker> xenia_worker;
    std::mutex xenia_offer_mutex;
    XeniaIdentityOffers xenia_offers;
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
    std::optional<XeniaIdentityReview> ReviewXeniaIdentity(const std::string& profile,std::int64_t revision){
        std::lock_guard lock(xenia_offer_mutex);
        return xenia_offers.Review(profile,revision);
    }
    void ApplyXeniaIdentity(const XeniaIdentityReview& review){
        // Serialize against new engine leases. Store rechecks idle state,
        // identity revision and permanent account ownership transactionally.
        std::lock_guard lock(xenia_mutex);
        if(xenia_worker&&!xenia_worker->Finished())
            throw std::logic_error("Xenia session not released");
        std::lock_guard offer_lock(xenia_offer_mutex);
        if(review.detach){
            if(!store.unbind_native_identity(review.profile,{"xbox360",review.account},review.revision))
                throw std::logic_error("Xenia binding changed");
        }else{
            if(!xenia_offers.Matches(review))throw std::logic_error("Xenia review expired");
            store.bind_native_identity(review.profile,{"xbox360",review.account},review.revision);
        }
        xenia_offers.Reset();
    }
    std::shared_ptr<Jadyx::XeniaAchievementWorker> PrepareXenia(){
        using namespace arara::achievements;
        std::lock_guard lock(xenia_mutex);
        if(xenia_worker&&!xenia_worker->Finished())return {};
        if(xenia_worker)xenia_worker->Join();
        std::uint64_t generation;
        {std::lock_guard offer_lock(xenia_offer_mutex);generation=xenia_offers.Reset();}
        struct State {
            std::unique_ptr<XeniaAdapter> adapter;
            SessionToken time_token=0;
            std::string profile,game,label;
            std::optional<XeniaIdentityReview> offer;
            std::int64_t revision=0;
            bool allow_time=false;
        };
        auto state=std::make_shared<State>();
        Jadyx::XeniaAchievementWorker::Operations ops;
        ops.context=state;
        ops.begin=[this,state,generation](std::uint64_t xuid,std::uint32_t title){
            const auto identity=store.active_identity();
            if(!identity)return false;
            // Reject unknown accounts before any catalogue writes. The core
            // repeats ownership/active-profile validation in its transaction.
            std::string account(16,'0');
            const char* digits="0123456789abcdef";
            auto value=xuid;
            for(int i=15;i>=0;--i){account[i]=digits[value&15];value>>=4;}
            bool bound=false;
            for(const auto& n:identity->native)
                if(n.platform=="xbox360"&&n.account==account){bound=true;break;}
            const auto game=XeniaAdapter::game_id(title);
            auto label=game;
            for(const auto& known:store.games(identity->profile.id))
                if(known.game_id==game){label=known.title;break;}
            if(!xuid||!bound){
                // This records the selected LOCAL user's launcher activity,
                // never foreign native awards, native saves or account history.
                state->profile=identity->profile.id;
                state->revision=identity->revision;
                state->game=game;
                state->label=label;
                state->allow_time=true;
                if(xuid)state->offer=XeniaIdentityReview{state->profile,account,state->revision,generation,false};
                return false;
            }
            auto adapter=std::make_unique<XeniaAdapter>(store,sessions,identity->profile.id,title,xuid);
            const auto now=std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            adapter->begin(NewProfileId(),label,now,true);
            state->adapter=std::move(adapter);
            return true;
        };
        ops.sink=[](void* ctx,std::uint32_t kind,std::uint64_t xuid,std::uint32_t title,
            std::uint32_t id,std::uint32_t points,std::uint32_t secret,
            const char* game,const char* label,const char* description,const std::uint8_t* icon,
            std::uint32_t size){
            auto& s=*static_cast<State*>(ctx);
            return XeniaAdapter::receive(s.adapter.get(),kind,xuid,title,id,points,secret,
                                         game,label,description,icon,size);
        };
        ops.begin_time=[this,state]{
            if(!state->allow_time)return false;
            const auto identity=store.active_identity();
            if(!identity||identity->profile.id!=state->profile||
               identity->revision!=state->revision)return false;
            store.upsert_game({state->game,"xbox360",state->label,""});
            const auto now=std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            state->time_token=sessions.start(NewProfileId(),state->profile,state->game,"",now,std::nullopt,true);
            return true;
        };
        ops.observe=[this,state](std::chrono::milliseconds elapsed){
            if(state->adapter)state->adapter->observe_elapsed(elapsed);
            else if(state->time_token&&!sessions.observe_elapsed(state->time_token,elapsed))
                throw std::runtime_error("Xenia observed time rejected");
        };
        ops.checkpoint=[this,state]{
            if(state->adapter)state->adapter->checkpoint();
            else if(state->time_token&&!sessions.checkpoint(state->time_token))
                throw std::runtime_error("Xenia time-only checkpoint rejected");
        };
        ops.finish=[this,state]{
            if(state->adapter)state->adapter->finish();
            else if(state->time_token){
                if(!sessions.finish(state->time_token))
                    throw std::runtime_error("Xenia time-only finish rejected");
                state->time_token=0;
                // Finish runs only after a running guest and proven release.
                if(state->offer){std::lock_guard lock(xenia_offer_mutex);xenia_offers.Publish(*state->offer);}
            }
        };
        xenia_worker=std::make_shared<Jadyx::XeniaAchievementWorker>(std::move(ops));
        return xenia_worker;
    }
    ~Runtime(){
        if(xenia_worker){xenia_worker->Fault();xenia_worker->Join();}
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
    static std::once_flag register_xenia;
    std::call_once(register_xenia,[]{Jadyx::RegisterXeniaAchievementProvider(
        []{return runtime.PrepareXenia();});});
    return runtime;
}
}
