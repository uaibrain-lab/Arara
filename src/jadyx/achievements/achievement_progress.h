// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <map>
#include <string>
#include <string_view>
namespace Jadyx {
struct AchievementProgress {
    int earned=0, eligible=0, catalog_only=0;
    // Worker resolves exact title identity and supplies localized label.
    std::wstring label;
    bool Visible()const{return eligible>0&&earned>=0&&earned<=eligible&&!label.empty();}
    float Fraction()const{return Visible()?std::clamp(float(earned)/float(eligible),0.f,1.f):0.f;}
    std::wstring Count()const{return std::to_wstring(earned)+L"/"+std::to_wstring(eligible);}
};
// UI-only immutable snapshot; no database or engine calls on render thread.
// Host must clear on profile change and replace only for the correct profile.
using LibraryAchievementProgress=std::map<std::string,AchievementProgress,std::less<>>;
}
