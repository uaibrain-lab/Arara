// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/profile_portal.h"
#include "jadyx/achievements/play_recorder.h"
#include "jadyx/app/boot_diag.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/play_history.h"
#include "jadyx/library/ps2_cover_lookup.h"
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
    std::mutex xenia_mutex;
    std::weak_ptr<PlayListener> xenia; ///< The Xbox 360 game being played (xenia_play.h).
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
// The identity of a library entry; `serial` is what the disc says, when somebody read it.
inline arara::achievements::Game PlayedGameFor(std::string_view launch_path,std::uint64_t program_id,
    std::string_view title,std::string serial={}){
    const auto media=ClassifyMediaPath(launch_path);
    auto name=launch_path.substr(launch_path.find_last_of("/\\")+1);
    if(media==MediaKind::NativePortExecutable)
        return PlayedGame(PlayPlatform::Gow3,0,{},name,title.empty()?std::string_view{"God of War III Remastered"}:title);
    if(media==MediaKind::ClassicRom){
        const auto* info=Classic::ForMediaPath(launch_path);
        LibraryEntry entry;
        entry.platform=GamePlatform::Classic;
        entry.name=Utf8ToUtf16(name.substr(0,name.find_last_of('.')));
        const auto shown=Utf16ToUtf8(LibraryDisplayTitle(entry));
        return PlayedGame(PlayPlatform::Classic,0,info?info->id:std::string_view{},shown,title);
    }
    const auto platform=media==MediaKind::PS2Disc?PlayPlatform::Ps2:
        IsXbox360Media(media)?PlayPlatform::Xbox360:PlayPlatform::Switch;
    if(platform==PlayPlatform::Ps2&&serial.empty())serial=Ps2Cover::SerialFromText(name);
    LibraryEntry entry;
    entry.platform=PlatformForMedia(media);
    entry.name=Utf8ToUtf16(name.substr(0,name.find_last_of('.')));
    const auto shown=Utf16ToUtf8(LibraryDisplayTitle(entry));
    return PlayedGame(platform,program_id,serial,shown,title);
}
class RecordedPlay final : public PlayListener {
public:
    RecordedPlay(Runtime& runtime,PlayLaunch launch)
        :recorder_(runtime.store,runtime.sessions,[launch=std::move(launch)]{
            PlayRecorder::Launch out;
            out.game=PlayedGameFor(launch.launch_path,launch.program_id,launch.title,launch.serial);
            out.earlier={static_cast<std::int64_t>(launch.before.seconds),launch.before.sessions,launch.before.last_played};
            out.session_id=NewProfileId();out.started_at=UnixNow();out.source=launch.awards;
            return out;
        },[](std::string text){WriteDiag("Profile: "+text);}){}
    void Played(std::uint64_t seconds)override{recorder_.Played(seconds);}
    bool Earned(std::int32_t id,std::int32_t platinum)override{return recorder_.Earned(id,platinum,UnixNow());}
private:
    PlayRecorder recorder_;
};
// A session somebody else keeps: the engine can still call it after the play clock is gone.
class SharedPlay final : public PlayListener {
public:
    explicit SharedPlay(std::shared_ptr<PlayListener> play):play_(std::move(play)){}
    void Played(std::uint64_t seconds)override{play_->Played(seconds);}
    bool Earned(std::int32_t id,std::int32_t platinum)override{return play_->Earned(id,platinum);}
private:
    std::shared_ptr<PlayListener> play_;
};
// Sole process-wide service: repeated library construction does not recover
// a live guest session or duplicate a profile. The shared host must reuse it.
inline Runtime& GetRuntime(){
    static Runtime runtime;
    static std::once_flag register_ps2;
    std::call_once(register_ps2,[]{Jadyx::RegisterPs2AchievementProvider(
        [](std::string_view logical_path){return runtime.PreparePs2(logical_path);});
        SetPlayListenerFactory([](PlayLaunch launch)->std::unique_ptr<PlayListener>{
            // With its own rules a PS2 game already has a session that counts its time.
            {std::lock_guard lock(runtime.ps2_mutex);if(runtime.ps2_worker&&!runtime.ps2_worker->finished())return {};}
            if(IsXbox360Media(ClassifyMediaPath(launch.launch_path))){
                std::lock_guard lock(runtime.xenia_mutex);
                if(auto play=runtime.xenia.lock())return std::make_unique<SharedPlay>(std::move(play));
            }
            return std::make_unique<RecordedPlay>(runtime,std::move(launch));
        });});
    return runtime;
}
}
