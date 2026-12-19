// SPDX-License-Identifier: GPL-3.0-or-later
// What the library and the profile tell each other: the games on the console with their covers,
// and the achievements earned in the game the player just left.
#include "jadyx/achievements/picture_decode.h"
#include "jadyx/achievements/recap_share.h"
#include "jadyx/library/library_session.h"
namespace Jadyx {
using namespace AchievementView;
namespace {
std::string_view PlatformKey(GamePlatform platform){
    switch(platform){
    case GamePlatform::PS2:return "ps2";
    case GamePlatform::Xbox360:return "xbox360";
    case GamePlatform::NativePort:return "ps4";
    case GamePlatform::Classic:return "classic";
    default:return "switch";
    }
}
std::shared_ptr<const Ach::Image> ReadPicture(const Ach::Store& store,const std::string& key){
    if(key.empty())return {};
    auto image=store.image(key);
    return image?std::make_shared<const Ach::Image>(std::move(*image)):nullptr;
}
}
Pictures AchievementView::ReadPagePictures(const Ach::Store& store,const NavigationData& page){
    constexpr std::size_t limit=160; // A full page of covers and trophies; the rest keep their symbol.
    Pictures out;
    const auto add=[&](const std::string& key){
        if(key.empty()||out.size()>=limit||out.contains(key))return;
        try{if(auto image=ReadPicture(store,key))out.emplace(key,std::move(image));}catch(const std::exception&){}
    };
    for(const auto& profile:page.profiles)add(profile.avatar);
    for(const auto& game:page.hub.games)add(game.game.artwork);
    for(const auto& row:page.rows)add(row.icon);
    for(const auto& game:page.recap.top_games)add(game.artwork);
    if(page.recap.first_unlock)add(page.recap.first_unlock->icon);
    if(page.recap.last_unlock)add(page.recap.last_unlock->icon);
    return out;
}
std::string AchievementView::RenderRecapImage(Runtime& runtime){
    const auto profile=runtime.store.active_profile();
    if(!profile)return {};
    const auto recap=runtime.store.recap(*profile);
    if(recap.seconds<=0&&recap.earned<=0)return {};
    // On a portal thread, which has no COM of its own.
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    struct Apartment{~Apartment(){winrt::uninit_apartment();}} apartment;
    return EncodeRecapPng(recap,NavRecapLabels(I18n::CurrentUiLanguage().tag)).value_or(std::string{});
}
// Everything the worker needs is copied: the shelf keeps changing while it runs.
std::vector<LibraryGame> LibrarySession::GamesForProfile(){
    const auto history=LoadPlayHistory();
    std::vector<LibraryGame> out;
    out.reserve(scan.entries.size());
    for(const auto& entry:scan.entries){
        LibraryGame game;
        const bool switch_game=entry.platform==GamePlatform::Switch;
        game.identified=entry.platform==GamePlatform::NativePort||entry.platform==GamePlatform::Classic||
            (switch_game?entry.title_loaded:!entry.disc_serial.empty());
        if(entry.platform==GamePlatform::PS2||entry.platform==GamePlatform::Xbox360)
            game.game=PlayedGameFor(entry.launch_path,0,{},entry.disc_serial);
        else game.game=PlayedGameFor(entry.launch_path,entry.program_id,Utf16ToUtf8(entry.name));
        game.game.platform=PlatformKey(entry.platform);
        if(const auto it=history.find(entry.launch_path);it!=history.end())
            game.earlier={static_cast<std::int64_t>(it->second.seconds),it->second.sessions,it->second.last_played};
        if(!entry.icon.empty())game.cover=[bytes=entry.icon]{
            return DecodePicture(PictureFactory().Get(),{reinterpret_cast<const char*>(bytes.data()),bytes.size()},384);
        };
        out.push_back(std::move(game));
    }
    return out;
}
void LibrarySession::PollProfileLibrary(TimePoint now){
    if(!achievement_runtime)return;
    auto& n=profile_navigation;
    if(!toasts_collected&&!n.active.id.empty()){
        // Once per visit: the session that earned these ended before the library came back.
        toasts_collected=true;
        auto earned=achievement_runtime->sessions.take_notifications(n.active.id);
        for(const auto& award:earned.entries)if(n.toast_pictures.size()<16)
            try{if(auto image=ReadPicture(achievement_runtime->store,award.achievement.icon))
                n.toast_pictures.emplace(award.achievement.icon,std::move(image));}catch(const std::exception&){}
        n.toasts.select_profile(n.active.id);
        n.toasts.append(std::move(earned));
        toasts_from=now+std::chrono::milliseconds{900}; // After the library has faded in.
    }
    if(now>=toasts_from){
        const bool showed=n.toast.award||n.toast.additional;
        n.toast=n.toasts.frame(now);
        if(n.toast.cue!=Ach::ToastCue::none)achievement_audio.Play(n.toast.cue);
        if(showed||n.toast.award||n.toast.additional)dirty=true;
    }
    if(profile_sync_work.valid()){
        if(profile_sync_work.wait_for(std::chrono::seconds{0})!=std::future_status::ready)return;
        try{profile_sync_work.get();}
        catch(const std::exception& e){LOG_WARNING(Frontend,"Profile: the library was not registered: {}",e.what());}
    }
    // Titles and covers arrive in batches: wait for a quiet moment rather than follow each one.
    if(!profile_sync_at||now<*profile_sync_at||loading||configuration.busy||ProfileLocalBusy()||AchievementTransferBusy())return;
    profile_sync_at.reset();
    try{
        profile_sync_work=std::async(std::launch::async,[runtime=achievement_runtime,games=GamesForProfile()]{
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Apartment{~Apartment(){winrt::uninit_apartment();}} apartment;
            SyncPlayedLibrary(runtime->store,games);
        });
    }catch(const std::exception& e){LOG_WARNING(Frontend,"Profile: sync not started: {}",e.what());}
}
}
