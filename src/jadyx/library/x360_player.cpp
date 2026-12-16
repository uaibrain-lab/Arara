// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/x360_player.h"
#include <winrt/Windows.Storage.h>
#include "jadyx/app/boot_diag.h"
#include "jadyx/i18n/localization.h"
#ifdef ARARA_ACHIEVEMENTS_ENABLED
#include "jadyx/achievements/achievement_runtime.h"
#endif

namespace Jadyx::X360 {

Player CurrentPlayer() {
    Player player{PlayerFor("arara"), "Arara"};
#ifdef ARARA_ACHIEVEMENTS_ENABLED
    try {
        auto& store = AchievementView::GetRuntime().store;
        const auto active = store.active_profile();
        if (!active) return player;
        player.id = PlayerFor(*active);
        std::string name;
        for (const auto& profile : store.profiles())
            if (profile.id == *active)
                for (const unsigned char c : profile.name)
                    if (name.size() < 15 && ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) name += static_cast<char>(c);
        if (!name.empty() && !(name[0] >= '0' && name[0] <= '9')) player.gamertag = name;
    } catch (const std::exception& e) {
        WriteDiag(std::string{"Xenia: profile unavailable: "} + e.what());
    }
#endif
    return player;
}

std::filesystem::path EngineFolder() {
    return std::filesystem::path{winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()} / L"xenia";
}
ContentStore Store() { return {EngineFolder() / L"content", EngineFolder() / L"staging"}; }

unsigned ContentLanguage() {
    const auto& tag = I18n::CurrentUiLanguage().tag;
    return tag.starts_with(L"pt") ? 9 : tag.starts_with(L"es") ? 5 : 1;
}

} // namespace Jadyx::X360
