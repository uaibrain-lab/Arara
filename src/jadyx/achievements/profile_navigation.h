// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_runtime.h"
#include "jadyx/achievements/recap_view.h"
#include "jadyx/achievements/profile_view.h"
#include "jadyx/achievements/profile_route_request.h"
#include <future>
#include "jadyx/ui/text_entry_panel.h"
namespace Jadyx::AchievementView {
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
    std::shared_ptr<const Ach::Image> avatar_image;
    std::shared_ptr<const Ach::Image> review_image;
    bool header_focus=false,loading=false,failed=false;
    bool create_focus=false,creating=false;
    std::string editor_profile;
    std::int64_t editor_revision{},avatar_revision{};
    std::wstring notice;
    bool xenia_review_open=false,xenia_confirm=false;
    std::optional<XeniaIdentityReview> xenia_review;
};
struct NavigationData {
    ProfileRoute route=ProfileRoute::closed;
    std::string profile;
    std::int64_t revision{};
    Ach::HubSnapshot hub;
    Ach::Recap recap;
    std::vector<Ach::AchievementRow> rows;
    std::vector<Ach::ProfileInfo> profiles;
    std::string game;
};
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
};
inline ProfileMutation ReadProfile(Runtime& runtime,const std::string& id={}){
    auto snapshot=runtime.store.active_identity();
    if(!snapshot){if(id.empty())return {};throw std::invalid_argument("missing active profile");}
    if(!id.empty()&&snapshot->profile.id!=id)throw std::logic_error("active profile changed");
    ProfileMutation result{std::move(snapshot->profile),{},snapshot->revision,std::move(snapshot->native)};
    if(snapshot->avatar_pixels)result.image=std::make_shared<const Ach::Image>(std::move(*snapshot->avatar_pixels));
    return result;
}
inline void ApplyProfile(ProfileNavigation& nav,ProfileMutation data){
    const bool changed=nav.active.id!=data.profile.id||nav.identity_revision!=data.revision;
    nav.active=std::move(data.profile);nav.identity_revision=data.revision;
    nav.native_identities=std::move(data.native);
    if(changed){nav.avatar_image=std::move(data.image);nav.hub={};nav.recap={};}
}
inline void DrawProfileRoute(UiPainter& p,const ProfileNavigation& n,std::wstring_view lang,const PaintAsset& asset={}){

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
        const bool pt=lang.starts_with(L"pt"),es=lang.starts_with(L"es");
        const std::wstring_view entries[]{pl.rename,pl.avatar,pl.backup,pl.restore,
            pt?L"Conta Xbox 360":es?L"Cuenta Xbox 360":L"Xbox 360 account"};
        for(unsigned i=0;i<5;++i){
            const float y=122+i*90.f;
            p.SelectionCard(448,y,768,78,n.edit_focus==i,14);
            p.Type(entries[i],TypeRole::HeadlineSmall,472,y+22,700,Palette::Text);
        }
        if(n.xenia_review_open){
            p.Round(0,0,1280,720,0,Palette::Canvas,.88f);
            p.Card(208,126,864,454,20);
            const bool detach=n.xenia_review&&n.xenia_review->detach;
            p.Type(detach?(pt?L"Desvincular conta":es?L"Desvincular cuenta":L"Detach account"):
                (pt?L"Vincular conta Xbox 360":es?L"Vincular cuenta Xbox 360":L"Link Xbox 360 account"),
                TypeRole::HeadlineMedium,244,162,792,Palette::Text);
            if(n.xenia_review){
                p.Type(Utf8ToUtf16(n.active.name)+L"  ·  XUID "+Utf8ToUtf16(n.xenia_review->account),
                    TypeRole::BodyLarge,244,236,792,Palette::Text);
                p.Type(detach?(pt?L"Seus saves e troféus permanecem. A conta continua reservada a este perfil.":
                    es?L"Tus partidas y trofeos se conservan. La cuenta sigue reservada a este perfil.":
                    L"Saves and trophies remain. The account stays reserved to this profile."):
                    (pt?L"Confirme somente se esta conta é sua. Nenhum save será movido.":
                     es?L"Confirma solo si esta cuenta es tuya. No se moverán partidas.":
                     L"Confirm only if this account is yours. No saves will be moved."),
                    TypeRole::BodyLarge,244,294,792,Palette::TextHint,3);
            }else{
                p.Type(pt?L"Abra e encerre um jogo do Xbox 360 com uma única conta ativa para identificar seu XUID.":
                    es?L"Abre y cierra un juego de Xbox 360 con una sola cuenta activa para identificar su XUID.":
                    L"Open and exit an Xbox 360 game with one signed-in account to identify its XUID.",
                    TypeRole::BodyLarge,244,236,792,Palette::TextHint,4);
            }
            p.SelectionCard(244,462,376,72,!n.xenia_confirm,12);
            p.Type(pt?L"Cancelar":es?L"Cancelar":L"Cancel",TypeRole::HeadlineSmall,268,482,328,Palette::Text);
            if(n.xenia_review){
                p.SelectionCard(644,462,392,72,n.xenia_confirm,12);
                p.Type(pt?L"Confirmar":es?L"Confirmar":L"Confirm",TypeRole::HeadlineSmall,668,482,344,Palette::Text);
            }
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
            p.Type(Utf8ToUtf16(rows[i].name),TypeRole::HeadlineSmall,84,y+24,850,Palette::Text);
            if(rows[i].id==n.active.id)p.Type(NavProfileLabels(lang).active,TypeRole::LabelLarge,940,y+27,250,Palette::TextHint,1,TextAlign::Trailing);
        }
        p.ScrollIndicator(1226,116,430,n.profiles.First(),ProfilePage::Visible,rows.size());
        p.SelectionCard(64,574,1152,64,n.create_focus,12);
        p.Type(L"+",TypeRole::HeadlineMedium,84,588,42,Palette::Text);
        p.Type(NavProfileLabels(lang).create,TypeRole::HeadlineSmall,136,592,1050,Palette::Text);
        p.Prompt(L"A",ButtonColor::A,NavProfileLabels(lang).choose,64,674);
        p.Prompt(L"B",ButtonColor::B,labels.back,1040,674);return;
    }
    if(n.route==ProfileRoute::statistics){
        const auto& data=n.recap.data();
        p.Round(0,0,1280,720,0,Palette::Canvas);
        p.Type(menu[2],TypeRole::HeadlineLarge,64,36,1152,Palette::Text);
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
    p.Card(64,82,370,361,18);
    const auto labels=MenuLabels(lang);
    for(unsigned i=0;i<labels.size();++i){
        const float y=100+65.f*i;
        p.SelectionCard(80,y,338,54,n.menu_focus==i,10);
        p.Type(labels[i],TypeRole::BodyLarge,98,y+15,302,Palette::Text);
    }
}
}
