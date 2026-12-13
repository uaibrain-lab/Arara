// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_view.h"
#include "arara/achievements/presentation.hpp"
namespace Jadyx::AchievementView {
struct ToastLabels {std::wstring_view unlocked,platinum,additional;};
inline constexpr ToastLabels ToastPt{L"Conquista desbloqueada",L"Troféu de platina",L"Outras conquistas desbloqueadas"};
inline constexpr ToastLabels ToastEn{L"Achievement unlocked",L"Platinum trophy",L"More achievements unlocked"};
inline constexpr ToastLabels ToastEs{L"Logro desbloqueado",L"Trofeo de platino",L"Otros logros desbloqueados"};
// Call on existing overlay surface. No input target, no extra swapchain,
// no DB lookup. Audio cue is returned by the presenter, not replayed here.
inline void DrawToast(UiPainter& p,const Ach::ToastFrame& f,const ToastLabels& l,const PaintAsset& asset={}){
    if(f.opacity<=0||(!f.award&&!f.additional))return;
    constexpr float x=782,w=434,h=100;
    float y=42-f.offset;
    bool platinum=f.award&&f.award->achievement.tier=="platinum";
    const unsigned accent=f.award?TierColor(f.award->achievement.tier):Palette::Accent;
    p.Round(x,y,w,h,16,Palette::Surface,.96f*f.opacity);
    p.Outline(x,y,w,h,16,accent,(platinum?.9f:.20f)*f.opacity,platinum?2:1);
    if(f.award){
        const auto& a=f.award->achievement;
        // Only draw the preloaded icon when fully visible; painter's asset
        // callback has no alpha argument. Fallback silhouette is animated.
        if(f.opacity>=.999f&&(!asset||a.icon.empty()||!asset(a.icon,x+14,y+18,64,64)))
            Placeholder(p,x+14,y+18,64,accent);
        p.Type(platinum?l.platinum:l.unlocked,TypeRole::LabelLarge,x+94,y+14,w-110,accent,f.opacity);
        p.Type(Utf8ToUtf16(a.title),TypeRole::HeadlineSmall,x+94,y+38,w-110,Palette::Text,f.opacity,TextAlign::Leading,2);
    }else{
        p.Type(l.additional,TypeRole::LabelLarge,x+20,y+16,w-40,Palette::TextHint,f.opacity);
        p.Type(L"+"+std::to_wstring(f.additional),TypeRole::HeadlineLarge,x+20,y+39,w-40,Palette::Text,f.opacity);
    }
}
}
