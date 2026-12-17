// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_runtime.h"
#include "jadyx/achievements/recap_view.h"
#include "jadyx/achievements/profile_view.h"
#include "jadyx/achievements/profile_route_request.h"
#include "jadyx/achievements/achievement_toast.h"
#include "jadyx/achievements/play_library.h"
#include <future>
#include "jadyx/ui/text_entry_panel.h"
namespace Jadyx::AchievementView {
// Pictures of the open page by store key, read by the worker. The renderer never opens the store.
using Pictures=std::map<std::string,std::shared_ptr<const Ach::Image>,std::less<>>;
struct ProfileNavigation {
    ProfileRoute route=ProfileRoute::closed;
    Ach::ProfileInfo active;
    std::int64_t identity_revision{};
    std::vector<Ach::NativeIdentity> native_identities;
    bool refresh_identity=false;
    Ach::HubPage hub;
    Ach::RecapPage recap;
    ProfilePage profiles;
    std::size_t menu_focus=0,edit_focus=0;
    /// One profile per console for now: choosing another only shows where there already are more (kept
    /// from an earlier version or restored from a backup), and a new one only where there is none.
    std::size_t profile_count=1;
    std::size_t MenuCount()const{return profile_count==1?4:5;}
    std::shared_ptr<const Ach::Image> avatar_image;
    std::shared_ptr<const Ach::Image> review_image;
    bool header_focus=false,loading=false,failed=false;
    bool create_focus=false,creating=false;
    std::string editor_profile;
    std::int64_t editor_revision{},avatar_revision{};
    std::wstring notice;
    Pictures pictures;
    Pictures toast_pictures;
    Ach::ToastPresenter toasts;
    Ach::ToastFrame toast;
};
struct NavigationData {
    ProfileRoute route=ProfileRoute::closed;
    std::string profile;
    std::int64_t revision{};
    Pictures pictures;
    Ach::HubSnapshot hub;
    Ach::Recap recap;
    std::vector<Ach::AchievementRow> rows;
    std::vector<Ach::ProfileInfo> profiles;
    std::string game;
};
Pictures ReadPagePictures(const Ach::Store& store,const NavigationData& page);
/// The active profile's recap as a PNG to share; empty when nothing was played yet.
std::string RenderRecapImage(Runtime& runtime);
inline const ToastLabels& NavToastLabels(std::wstring_view lang){return lang.starts_with(L"pt")?ToastPt:lang.starts_with(L"es")?ToastEs:ToastEn;}
inline const Labels& NavLabels(std::wstring_view lang){return lang.starts_with(L"pt")?Portuguese:lang.starts_with(L"es")?Spanish:English;}
inline const RecapLabels& NavRecapLabels(std::wstring_view lang){return lang.starts_with(L"pt")?RecapPt:lang.starts_with(L"es")?RecapEs:RecapEn;}
inline const ProfileLabels& NavProfileLabels(std::wstring_view lang){return lang.starts_with(L"pt")?ProfilesPt:lang.starts_with(L"es")?ProfilesEs:ProfilesEn;}
inline std::array<std::wstring_view,5> MenuLabels(std::wstring_view lang){
    if(lang.starts_with(L"pt"))return {L"Editar perfil",L"Conquistas",L"Estatísticas",L"Retrospectiva total",L"Trocar perfil"};
    if(lang.starts_with(L"es"))return {L"Editar perfil",L"Logros",L"Estadísticas",L"Retrospectiva total",L"Cambiar perfil"};
    return {L"Edit profile",L"Achievements",L"Statistics",L"Lifetime recap",L"Switch profile"};
}
struct ProfileMutation {
    Ach::ProfileInfo profile;
    std::shared_ptr<const Ach::Image> image;
    std::int64_t revision{};
    std::vector<Ach::NativeIdentity> native;
    std::size_t count=0;
};
inline ProfileMutation ReadProfile(Runtime& runtime,const std::string& id={}){
    auto snapshot=runtime.store.active_identity();
    const auto count=runtime.store.profiles().size();
    if(!snapshot){if(id.empty()){ProfileMutation none;none.count=count;return none;}throw std::invalid_argument("missing active profile");}
    if(!id.empty()&&snapshot->profile.id!=id)throw std::logic_error("active profile changed");
    ProfileMutation result{std::move(snapshot->profile),{},snapshot->revision,std::move(snapshot->native)};
    if(snapshot->avatar_pixels)result.image=std::make_shared<const Ach::Image>(std::move(*snapshot->avatar_pixels));
    result.count=count;
    return result;
}
inline void ApplyProfile(ProfileNavigation& nav,ProfileMutation data){
    const bool changed=nav.active.id!=data.profile.id||nav.identity_revision!=data.revision;
    nav.active=std::move(data.profile);nav.identity_revision=data.revision;
    nav.native_identities=std::move(data.native);
    nav.profile_count=data.count;
    nav.menu_focus=std::min(nav.menu_focus,nav.MenuCount()-1);
    if(changed){nav.avatar_image=std::move(data.image);nav.hub={};nav.recap={};nav.pictures.clear();}
    nav.toasts.select_profile(nav.active.id);
}
inline void DrawProfileRoute(UiPainter& p,const ProfileNavigation& n,std::wstring_view lang,const PaintAsset& asset={}){

    auto menu=MenuLabels(lang);
    const auto& labels=NavLabels(lang);
    const auto& r=NavRecapLabels(lang);
    if(n.loading||n.failed){
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(n.failed&&!n.notice.empty()?std::wstring_view{n.notice}:n.failed?(lang.starts_with(L"pt")?L"Não foi possível carregar":lang.starts_with(L"es")?L"No se pudo cargar":L"Unable to load"):
            (lang.starts_with(L"pt")?L"Carregando…":lang.starts_with(L"es")?L"Cargando…":L"Loading…"),
            TypeRole::HeadlineMedium,64,320,1152,Palette::Text,1,TextAlign::Center,2);
        p.Prompt(L"B",ButtonColor::B,labels.back,64,674);return;
    }
    if(n.route==ProfileRoute::achievements){Draw(p,n.hub,labels,asset);return;}
    if(n.route==ProfileRoute::recap){DrawRecap(p,n.recap,r,asset);return;}
    if(n.route==ProfileRoute::avatar){DrawAvatarPicker(p,n.profiles,NavProfileLabels(lang));return;}
    if(n.route==ProfileRoute::edit){
        const auto& pl=NavProfileLabels(lang);
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(menu[0],TypeRole::HeadlineLarge,64,36,1152,Palette::Text);
        p.Card(64,122,350,408,20);
        if(!asset||n.active.avatar.empty()||!asset(n.active.avatar,143,160,192,192)){
            p.Round(143,160,192,192,96,Palette::Graphite);
            auto name=Utf8ToUtf16(n.active.name);
            p.Type(name.empty()?L"?":name.substr(0,1),TypeRole::Hero,143,225,192,Palette::Text,1,TextAlign::Center);
        }
        p.Type(Utf8ToUtf16(n.active.name),TypeRole::HeadlineMedium,84,386,310,Palette::Text,1,TextAlign::Center);
        const std::wstring_view entries[]{pl.rename,pl.avatar,pl.backup,pl.restore};
        const bool pt=lang.starts_with(L"pt"),es=lang.starts_with(L"es");
        const std::wstring_view hints[]{
            pt?L"O nome que aparece no Arara e nos jogos de Switch":es?L"El nombre que aparece en Arara y en los juegos de Switch":L"The name shown in Arara and in Switch games",
            pt?L"Escolha um desenho ou envie uma foto":es?L"Elige un dibujo o envía una foto":L"Pick a drawing or send a photo",
            pt?L"Conquistas, imagens e histórico em um arquivo, pelo portal":es?L"Logros, imágenes e historial en un archivo, desde el portal":L"Achievements, images and history in one file, through the portal",
            pt?L"Recupera um arquivo exportado, sem apagar o que já existe":es?L"Recupera un archivo exportado sin borrar lo que ya existe":L"Restores an exported file and keeps what is already here"};
        for(unsigned i=0;i<4;++i){
            const float y=122+i*102.f;
            p.SelectionCard(448,y,768,88,n.edit_focus==i,14);
            p.Type(entries[i],TypeRole::HeadlineSmall,472,y+16,700,Palette::Text);
            p.Type(hints[i],TypeRole::Body,472,y+48,720,Palette::TextHint);
        }
        p.Prompt(L"A",ButtonColor::A,pl.choose,64,674);p.Prompt(L"B",ButtonColor::B,pl.back,1040,674);
        return;
    }
    if(n.route==ProfileRoute::profiles){
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(menu[4],TypeRole::HeadlineLarge,64,36,1152,Palette::Text);
        const auto& rows=n.profiles.Profiles();
        for(auto i=n.profiles.First();i<std::min(rows.size(),n.profiles.First()+ProfilePage::Visible);++i){
            const float y=116+88.f*float(i-n.profiles.First());
            p.SelectionCard(64,y,1152,78,!n.create_focus&&i==n.profiles.Focus(),12);
            const auto name=Utf8ToUtf16(rows[i].name);
            if(!asset||rows[i].avatar.empty()||!asset(rows[i].avatar,82,y+13,52,52)){
                p.Round(82,y+13,52,52,26,Palette::Graphite);
                p.Type(name.empty()?L"?":name.substr(0,1),TypeRole::HeadlineSmall,82,y+25,52,Palette::Text,1,TextAlign::Center);
            }
            p.Type(name,TypeRole::HeadlineSmall,154,y+25,780,Palette::Text);
            if(rows[i].id==n.active.id)p.Type(NavProfileLabels(lang).active,TypeRole::LabelLarge,940,y+27,250,Palette::TextHint,1,TextAlign::Trailing);
        }
        p.ScrollIndicator(1226,116,430,n.profiles.First(),ProfilePage::Visible,rows.size());
        // Said where the choice is made: another profile is another history, not another set of saves.
        if(rows.size()<ProfilePage::Visible)p.Type(lang.starts_with(L"pt")?L"Cada perfil tem seu histórico e suas conquistas. Os saves dos jogos são os mesmos para todos.":
            lang.starts_with(L"es")?L"Cada perfil tiene su historial y sus logros. Las partidas de los juegos son las mismas para todos.":
            L"Each profile has its own history and achievements. Game saves are the same for all of them.",TypeRole::BodyLarge,64,536,1152,Palette::TextHint);
        if(rows.empty()){
            p.SelectionCard(64,574,1152,64,n.create_focus,12);
            p.Type(L"+",TypeRole::HeadlineMedium,84,588,42,Palette::Text);
            p.Type(NavProfileLabels(lang).create,TypeRole::HeadlineSmall,136,592,1050,Palette::Text);
        }
        p.Prompt(L"A",ButtonColor::A,NavProfileLabels(lang).choose,64,674);
        p.Prompt(L"B",ButtonColor::B,labels.back,1040,674);return;
    }
    if(n.route==ProfileRoute::statistics){
        const auto& data=n.recap.data();
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(menu[2],TypeRole::HeadlineLarge,64,36,1152,Palette::Text);
        const std::wstring values[]{Time(data.seconds),Number(data.games_played),Number(data.sessions),Number(data.earned),data.gamerscore?Number(data.gamerscore):data.longest_session>0?Time(data.longest_session):L"—",Number(data.platinum)};
        const std::wstring_view names[]{r.total,r.games,r.sessions,r.achievements,data.gamerscore?labels.gamerscore:r.longest,r.platinum};
        for(unsigned i=0;i<6;++i){
            const float x=64+(i%3)*390.f,y=126+(i/3)*190.f;
            p.Card(x,y,372,172,18);p.Type(names[i],TypeRole::BodyLarge,x+24,y+24,324,Palette::TextHint);
            p.Type(values[i],TypeRole::HeadlineLarge,x+24,y+76,324,Palette::Text);
        }
        for(std::size_t i=0;i<data.platforms.size()&&i<3;++i){
            const auto& row=data.platforms[i];const float x=64+float(i)*390.f;
            p.Type(Platform(row.platform),TypeRole::BodyLarge,x,526,200,Palette::Text);
            p.Type(Time(row.seconds),TypeRole::BodyLarge,x+172,526,200,Palette::TextHint,1,TextAlign::Trailing);
            p.Round(x,564,372,10,5,Palette::Track);
            p.Round(x,564,std::max(10.f,372*Ratio(row.seconds,data.seconds)),10,5,Palette::Accent);
        }
        p.Prompt(L"B",ButtonColor::B,labels.back,1040,674);
    }
}
// The real header uses this anchored menu and the library's existing painter.
inline void DrawProfilePopover(UiPainter& p,const ProfileNavigation& n,std::wstring_view lang){
    p.Round(0,0,1280,720,0,Palette::Canvas,.68f);
    p.Card(64,82,370,36+65.f*float(n.MenuCount()),18);
    const auto labels=MenuLabels(lang);
    for(unsigned i=0;i<n.MenuCount();++i){
        const float y=100+65.f*i;
        p.SelectionCard(80,y,338,54,n.menu_focus==i,10);
        p.Type(labels[i],TypeRole::BodyLarge,98,y+15,302,Palette::Text);
    }
}
}
