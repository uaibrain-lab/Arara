// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Optional view for the separate arara_achievements core. The launcher owns
// the active profile, worker, navigation routing and renderer asset cache.
#include "arara/achievements/hub.hpp"
#include "jadyx/library/play_history.h"
#include "jadyx/ui/ui_painter.h"
#include "jadyx/storage/utf8.h"
#include <algorithm>
#include <cwchar>
#include <functional>
#include <string>
#include <string_view>
namespace Jadyx::AchievementView {
namespace Ach=arara::achievements;
struct Labels {
    std::wstring_view hub, games, trophies, gamerscore, time, platinum, hidden, unavailable,
        earned, locked, no_games, no_trophies, uninstalled, catalog_only, no_coverage,
        filter, open, back;
    std::wstring_view game_filters[4], trophy_filters[4];
};
inline constexpr Labels Portuguese{
    L"Conquistas",L"Jogos",L"Conquistas",L"Gamerscore",L"Tempo de jogo",L"Platinas",
    L"Conquista secreta",L"Indisponível",L"Desbloqueada",L"Bloqueada",
    L"Nenhum jogo neste filtro",L"Nenhuma conquista neste filtro",L"Não instalado",
    L"Somente catálogo",L"Sem conquistas disponíveis",L"Filtrar",L"Abrir",L"Voltar",
    {L"Todos",L"Instalados",L"Histórico",L"Completos"},
    {L"Todas",L"Desbloqueadas",L"Bloqueadas",L"Somente catálogo"}
};
inline constexpr Labels English{
    L"Achievements",L"Games",L"Achievements",L"Gamerscore",L"Play time",L"Platinums",
    L"Secret achievement",L"Unavailable",L"Unlocked",L"Locked",
    L"No games in this filter",L"No achievements in this filter",L"Not installed",
    L"Catalog only",L"No achievements available",L"Filter",L"Open",L"Back",
    {L"All",L"Installed",L"History",L"Completed"},
    {L"All",L"Unlocked",L"Locked",L"Catalog only"}
};
inline constexpr Labels Spanish{
    L"Logros",L"Juegos",L"Logros",L"Gamerscore",L"Tiempo de juego",L"Platinos",
    L"Logro secreto",L"No disponible",L"Desbloqueado",L"Bloqueado",
    L"No hay juegos en este filtro",L"No hay logros en este filtro",L"No instalado",
    L"Solo catálogo",L"No hay logros disponibles",L"Filtrar",L"Abrir",L"Volver",
    {L"Todos",L"Instalados",L"Historial",L"Completos"},
    {L"Todos",L"Desbloqueados",L"Bloqueados",L"Solo catálogo"}
};
// Resolve preloaded image pixels on the renderer thread; never read DB or
// dereference an asset key as a filesystem path here.
using PaintAsset=std::function<bool(std::string_view,float,float,float,float)>;
inline std::wstring Number(std::int64_t n){return std::to_wstring(n);}
// As the library writes it, so a game shows one figure everywhere.
inline std::wstring Time(std::int64_t seconds){return FormatPlayTime(static_cast<std::uint64_t>(std::max<std::int64_t>(0,seconds)));}
inline std::wstring Day(std::int64_t unix_seconds){
    const auto date=PlayHistoryDetail::CivilFromDays(PlayHistoryDetail::LocalDay(unix_seconds,LocalUtcOffset()));
    wchar_t text[32];
    std::swprintf(text,32,L"%02u/%02u/%04lld",date.day,date.month,static_cast<long long>(date.year));
    return text;
}
inline std::wstring Platform(std::string_view id){
    if(id=="xbox360")return L"Xbox 360";
    if(id=="ps2")return L"PS2";
    if(id=="ps3")return L"PS3";
    if(id=="ps4")return L"PS4";
    if(id=="switch")return L"Nintendo Switch";
    return L"";
}
inline unsigned TierColor(std::string_view tier){
    if(tier=="bronze")return 0xc38b60;
    if(tier=="silver")return 0xb9c4cf;
    if(tier=="gold")return 0xe1ba62;
    if(tier=="platinum")return 0xa4d6f4;
    return Palette::TextHint;
}
inline void Progress(UiPainter& p,float x,float y,float w,int earned,int total){
    p.Round(x,y,w,6,3,Palette::Track);
    if(total>0&&earned>0)p.Round(x,y,w*std::clamp(float(earned)/float(total),0.f,1.f),6,3,Palette::Accent);
}
inline void Placeholder(UiPainter& p,float x,float y,float size,unsigned color){
    p.Round(x,y,size,size,9,Palette::Graphite);
    // Minimal original trophy silhouette, drawn without a font or new texture.
    const float cx=x+size*.5f,top=y+size*.24f;
    p.Outline(cx-size*.22f,top+size*.05f,size*.44f,size*.22f,5,color,.8f,1.5f);
    p.Round(cx-size*.13f,top,size*.26f,size*.3f,4,color);
    p.Round(cx-size*.035f,top+size*.29f,size*.07f,size*.15f,2,color);
    p.Round(cx-size*.14f,top+size*.43f,size*.28f,size*.06f,2,color);
}
inline void Draw(UiPainter& p,const Ach::HubPage& page,const Labels& l,
                 const PaintAsset& asset={}){
    constexpr float margin=64, row_top=224, stride=82;
    const auto& h=page.snapshot();
    p.Round(0,0,1280,720,0,Palette::Canvas);
    p.Type(l.hub,TypeRole::HeadlineLarge,margin,35,780,Palette::Text);
    p.Type(Utf8ToUtf16(h.profile.name),TypeRole::BodyLarge,830,49,322,Palette::TextHint,1,TextAlign::Trailing);
    if(!asset||h.profile.avatar.empty()||!asset(h.profile.avatar,1164,34,52,52))
        Placeholder(p,1164,34,52,Palette::TextHint);
    if(!page.detail()){
        // Gamerscore only means something once an Xbox 360 game has given some.
        const auto played=std::count_if(h.games.begin(),h.games.end(),[](const auto& g){return g.game.played_seconds>0;});
        const std::wstring values[]{Number(h.earned),h.gamerscore?Number(h.gamerscore):Number(played),Time(h.played_seconds),Number(h.platinum)};
        const std::wstring_view names[]{l.trophies,h.gamerscore?l.gamerscore:l.games,l.time,l.platinum};
        for(int i=0;i<4;++i){
            float x=margin+float(i)*292;
            p.Card(x,105,276,85,14);
            p.Type(names[i],TypeRole::LabelLarge,x+18,118,240,Palette::TextHint);
            p.Type(values[i],TypeRole::HeadlineMedium,x+18,141,240,Palette::Text);
        }
    }else{
        auto it=std::find_if(h.games.begin(),h.games.end(),[&](const auto& g){return g.game.game_id==page.selected_game();});
        if(it!=h.games.end()){
            p.Type(Utf8ToUtf16(it->game.title),TypeRole::HeadlineMedium,margin,108,850,Palette::Text);
            std::wstring text=Platform(it->game.platform)+L"  ·  "+Number(it->eligible_earned)+L"/"+Number(it->eligible);
            if(it->metadata_only)text+=L"  ·  "+Number(it->metadata_only)+L" "+std::wstring(l.catalog_only);
            p.Type(text,TypeRole::BodyLarge,margin,154,1152,Palette::TextHint);
        }
    }
    auto filter=page.detail()?l.trophy_filters[static_cast<unsigned>(page.trophy_filter())]:l.game_filters[static_cast<unsigned>(page.game_filter())];
    p.Type(filter,TypeRole::LabelLarge,margin,199,1152,Palette::TextHint);
    const auto& visible=page.visible();
    if(visible.empty())p.Type(page.detail()?l.no_trophies:l.no_games,TypeRole::HeadlineSmall,margin,330,1152,Palette::TextHint,1,TextAlign::Center);
    auto end=std::min(visible.size(),page.first()+Ach::HubPage::visible_rows);
    for(auto i=page.first();i<end;++i){
        float y=row_top+float(i-page.first())*stride;
        bool focus=i==page.focus();auto index=visible[i];
        p.SelectionCard(margin,y,1152,74,focus,12);
        if(focus)p.FocusGlow(margin,y,1152,74,12,1);
        if(page.detail()){
            const auto& r=page.rows()[index];
            const bool hidden=r.hidden&&!r.earned&&r.title.empty();
            auto title=hidden?std::wstring(l.hidden):Utf8ToUtf16(r.title);
            auto color=hidden?Palette::TextHint:TierColor(r.tier);
            if(hidden||!asset||r.icon.empty()||!asset(r.icon,76,y+10,54,54))Placeholder(p,76,y+10,54,color);
            // What is still to earn recedes: its picture dims and its title turns grey.
            if(!r.earned)p.Round(76,y+10,54,54,9,focus?Palette::RowActive:Palette::Surface,.72f);
            std::wstring desc=hidden?L"":Utf8ToUtf16(r.description);
            p.Type(title,TypeRole::BodyLarge,146,desc.empty()?y+24:y+9,730,r.earned?Palette::Text:Palette::TextSecondary);
            p.Type(desc,TypeRole::Body,146,y+38,730,Palette::TextHint);
            std::wstring state=r.earned?std::wstring(l.earned):r.enabled?std::wstring(l.locked):std::wstring(l.catalog_only);
            const bool dated=r.earned&&r.unlocked_at>0&&r.target<=0&&r.source!="xenia";
            p.Type(state,TypeRole::LabelLarge,895,dated?y+16:r.target>0||r.source=="xenia"?y+10:y+27,300,r.earned?color:Palette::TextSecondary,1,TextAlign::Trailing);
            if(dated)p.Type(Day(r.unlocked_at),TypeRole::Label,895,y+40,300,Palette::TextHint,1,TextAlign::Trailing);
            if(!hidden&&r.target>0){
                const double ratio=std::clamp(double(r.current)/double(r.target),0.,1.);
                p.Round(940,y+50,255,6,3,Palette::Track);
                if(ratio>0)p.Round(940,y+50,float(255*ratio),6,3,color);
                p.Type(Number(r.current)+L"/"+Number(r.target),TypeRole::Label,895,y+31,300,Palette::TextHint,1,TextAlign::Trailing);
            }else if(!hidden&&r.source=="xenia"){
                p.Type(Number(r.points)+L"G",TypeRole::LabelLarge,895,y+38,300,Palette::TextHint,1,TextAlign::Trailing);
            }
        }else{
            const auto& g=h.games[index];const auto& game=g.game;
            if(!asset||game.artwork.empty()||!asset(game.artwork,76,y+10,54,54))Placeholder(p,76,y+10,54,Palette::TextHint);
            p.Type(Utf8ToUtf16(game.title),TypeRole::BodyLarge,146,y+9,745,Palette::Text);
            std::wstring meta=Platform(game.platform);
            if(!game.installed)meta+=L"  ·  "+std::wstring(l.uninstalled);
            if(g.metadata_only)meta+=L"  ·  "+Number(g.metadata_only)+L" "+std::wstring(l.catalog_only);
            p.Type(meta,TypeRole::Body,146,y+38,745,Palette::TextHint);
            // A game without achievements still has a history: no empty bar in its place.
            const std::wstring time=game.played_seconds>0?Time(game.played_seconds):std::wstring{};
            if(g.eligible){
                p.Type(time,TypeRole::LabelLarge,955,y+15,150,Palette::TextHint);
                p.Type(Number(g.eligible_earned)+L"/"+Number(g.eligible),TypeRole::LabelLarge,1045,y+15,150,Palette::Text,1,TextAlign::Trailing);
                Progress(p,955,y+46,240,g.eligible_earned,g.eligible);
            }else p.Type(time,TypeRole::LabelLarge,890,y+27,305,Palette::TextHint,1,TextAlign::Trailing);
        }
    }
    p.ScrollIndicator(1226,row_top,400,page.first(),Ach::HubPage::visible_rows,visible.size());
    if(!page.detail())p.Prompt(L"A",ButtonColor::A,l.open,margin,674);
    p.Prompt(L"LB / RB",Palette::TextHint,l.filter,margin+225,674);
    p.Prompt(L"B",ButtonColor::B,l.back,1040,674);
}
}
