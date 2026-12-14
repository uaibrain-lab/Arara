// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/profile_portal.h"
#include "arara/achievements/session.hpp"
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
struct Runtime {
    arara::achievements::Store store;
    arara::achievements::SessionService sessions;
    Runtime():store(DatabasePath()),sessions(store){
        // Do not generate a replacement identity on each library visit.
        // Only bootstrap an empty database from the existing local name.
        if(store.active_profile())return;
        const auto profiles=store.profiles();
        if(profiles.size()==1){store.select_profile(profiles.front().id);return;}
        if(!profiles.empty())return; // multiple profiles require explicit selection
        const auto settings=LoadSystemSettings();
        const auto id=NewProfileId();
        store.create_profile(id,Utf16ToUtf8(settings.user_name.empty()?std::wstring(DefaultUserName):settings.user_name));
        store.select_profile(id);
    }
};
// Sole process-wide service: repeated library construction does not recover
// a live guest session or duplicate a profile. The shared host must reuse it.
inline Runtime& GetRuntime(){static Runtime runtime;return runtime;}
}
