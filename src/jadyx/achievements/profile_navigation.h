// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_runtime.h"
#include "jadyx/achievements/recap_view.h"
#include "jadyx/achievements/profile_view.h"
#include <future>
namespace Jadyx::AchievementView {
enum class ProfileRoute { closed,menu,achievements,statistics,recap,profiles };
struct ProfileNavigation {
    ProfileRoute route=ProfileRoute::closed;
    Ach::ProfileInfo active;
    Ach::HubPage hub;
    Ach::RecapPage recap;
    ProfilePage profiles;
    std::size_t menu_focus=0;
    bool header_focus=false,loading=false,failed=false;
    std::wstring notice;
};
struct NavigationData {
    std::string profile;
    Ach::HubSnapshot hub;
    Ach::Recap recap;
    std::vector<Ach::AchievementRow> rows;
    std::vector<Ach::ProfileInfo> profiles;
    std::string game;
};
inline const Labels& NavLabels(std::wstring_view lang){return lang.starts_with(L"pt")?Portuguese:lang.starts_with(L"es")?Spanish:English;}
inline const RecapLabels& NavRecapLabels(std::wstring_view lang){return lang.starts_with(L"pt")?RecapPt:lang.starts_with(L"es")?RecapEs:RecapEn;}
inline const ProfileLabels& NavProfileLabels(std::wstring_view lang){return lang.starts_with(L"pt")?ProfilesPt:lang.starts_with(L"es")?ProfilesEs:ProfilesEn;}
inline std::array<std::wstring_view,4> MenuLabels(std::wstring_view lang){
    if(lang.starts_with(L"pt"))return {L"Conquistas",L"Estatísticas",L"Retrospectiva",L"Trocar perfil"};
    if(lang.starts_with(L"es"))return {L"Logros",L"Estadísticas",L"Retrospectiva",L"Cambiar perfil"};
    return {L"Achievements",L"Statistics",L"Your recap",L"Switch profile"};
}
inline void DrawProfileRoute(UiPainter& p,const ProfileNavigation& n,std::wstring_view lang){
    auto menu=MenuLabels(lang);
    const auto& labels=NavLabels(lang);
    const auto& r=NavRecapLabels(lang);
    if(n.loading||n.failed){
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(n.failed?(lang.starts_with(L"pt")?L"Não foi possível carregar":lang.starts_with(L"es")?L"No se pudo cargar":L"Unable to load"):
            (lang.starts_with(L"pt")?L"Carregando…":lang.starts_with(L"es")?L"Cargando…":L"Loading…"),
            TypeRole::HeadlineMedium,64,320,1152,Palette::Text,1,TextAlign::Center);
        p.Prompt(L"B",ButtonColor::B,labels.back,64,674);return;
    }
    if(n.route==ProfileRoute::achievements){Draw(p,n.hub,labels);return;}
    if(n.route==ProfileRoute::recap){DrawRecap(p,n.recap,r);return;}
    if(n.route==ProfileRoute::profiles){
        // This route is selection only; editing/creation remains a separate
        // central route. Never advertise actions without their implementation.
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(menu[3],TypeRole::HeadlineLarge,64,36,1152,Palette::Text);
        const auto& rows=n.profiles.Profiles();
        for(auto i=n.profiles.First();i<std::min(rows.size(),n.profiles.First()+ProfilePage::Visible);++i){
            const float y=116+88.f*float(i-n.profiles.First());
            p.SelectionCard(64,y,1152,78,i==n.profiles.Focus(),12);
            p.Type(Utf8ToUtf16(rows[i].name),TypeRole::HeadlineSmall,84,y+24,850,Palette::Text);
            if(rows[i].id==n.active.id)p.Type(NavProfileLabels(lang).active,TypeRole::LabelLarge,940,y+27,250,Palette::TextHint,1,TextAlign::Trailing);
        }
        p.ScrollIndicator(1226,116,430,n.profiles.First(),ProfilePage::Visible,rows.size());
        p.Prompt(L"A",ButtonColor::A,NavProfileLabels(lang).choose,64,674);
        p.Prompt(L"B",ButtonColor::B,labels.back,1040,674);return;
    }
    if(n.route==ProfileRoute::statistics){
        const auto& data=n.recap.data();
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(menu[1],TypeRole::HeadlineLarge,64,36,1152,Palette::Text);
        const std::wstring values[]{Time(data.seconds),Number(data.games_played),Number(data.sessions),Number(data.earned),Number(data.gamerscore),Number(data.platinum)};
        const std::wstring_view names[]{r.total,r.games,r.sessions,r.achievements,labels.gamerscore,r.platinum};
        for(unsigned i=0;i<6;++i){
            const float x=64+(i%3)*390.f,y=126+(i/3)*190.f;
            p.Card(x,y,372,172,18);p.Type(names[i],TypeRole::BodyLarge,x+24,y+24,324,Palette::TextHint);
            p.Type(values[i],TypeRole::HeadlineLarge,x+24,y+76,324,Palette::Text);
        }
        p.Prompt(L"B",ButtonColor::B,labels.back,1040,674);
    }
}
// The real header uses this anchored menu and the library's existing painter.
inline void DrawProfilePopover(UiPainter& p,const ProfileNavigation& n,std::wstring_view lang){
    p.Round(0,0,1280,720,0,Palette::Canvas,.68f);
    p.Card(64,82,370,296,18);
    const auto labels=MenuLabels(lang);
    for(unsigned i=0;i<labels.size();++i){
        const float y=100+65.f*i;
        p.SelectionCard(80,y,338,54,n.menu_focus==i,10);
        p.Type(labels[i],TypeRole::BodyLarge,98,y+15,302,Palette::Text);
    }
}
}
