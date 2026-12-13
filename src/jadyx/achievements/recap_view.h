// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_view.h"
#include "arara/achievements/presentation.hpp"
namespace Jadyx::AchievementView {
struct RecapLabels {
    std::wstring_view title,total,favorite,ranking,platforms,milestones,games,sessions,longest,first,last,empty,next,back,achievements,platinum;
};
inline constexpr RecapLabels RecapPt{L"Retrospectiva",L"Seu tempo de jogo",L"Seu jogo favorito",L"Os mais jogados",L"Suas plataformas",L"Seus marcos",L"Jogos",L"Sessões",L"Maior sessão",L"Primeira conquista",L"Última conquista",L"Seu histórico começa quando você joga.",L"Próximo",L"Voltar",L"Conquistas",L"Platinas"};
inline constexpr RecapLabels RecapEn{L"Your recap",L"Your play time",L"Your favorite game",L"Most played",L"Your platforms",L"Your milestones",L"Games",L"Sessions",L"Longest session",L"First achievement",L"Latest achievement",L"Your history begins when you play.",L"Next",L"Back",L"Achievements",L"Platinums"};
inline constexpr RecapLabels RecapEs{L"Retrospectiva",L"Tu tiempo de juego",L"Tu juego favorito",L"Más jugados",L"Tus plataformas",L"Tus hitos",L"Juegos",L"Sesiones",L"Sesión más larga",L"Primer logro",L"Último logro",L"Tu historial comienza cuando juegas.",L"Siguiente",L"Volver",L"Logros",L"Platinos"};
inline float Ratio(std::int64_t n,std::int64_t total){return total>0?float(std::clamp(double(n)/double(total),0.,1.)):0.f;}
inline void RecapArtwork(UiPainter& p,const PaintAsset& asset,std::string_view key,float x,float y,float w,float h){
    p.Card(x,y,w,h,16);
    if(!asset||key.empty()||!asset(key,x,y,w,h))Placeholder(p,x+(w-72)/2,y+(h-72)/2,72,Palette::TextHint);
}
inline void DrawRecap(UiPainter& p,const Ach::RecapPage& page,const RecapLabels& l,const PaintAsset& asset={}){
    const auto& r=page.data();
    p.Round(0,0,1280,720,0,Palette::Canvas);
    p.Type(l.title,TypeRole::HeadlineLarge,64,32,900,Palette::Text);
    p.Type(Utf8ToUtf16(r.profile.name),TypeRole::BodyLarge,900,48,316,Palette::TextHint,1,TextAlign::Trailing);
    // Use the existing monochrome design and let the player's art supply color.
    p.Card(64,110,1152,524,24);
    switch(page.slide()){
    case Ach::RecapSlide::overview:{
        p.Type(l.total,TypeRole::HeadlineMedium,108,150,1064,Palette::TextHint);
        p.Text(Time(r.seconds),108,216,76,Palette::Text,1064,108,true);
        const std::wstring values[]{Number(r.games_played),Number(r.sessions),Number(r.earned),Number(r.platinum)};
        const std::wstring_view names[]{l.games,l.sessions,l.achievements,l.platinum};
        for(int i=0;i<4;++i){
            float x=108+float(i)*267;
            p.Round(x,391,245,116,14,Palette::Graphite);
            p.Type(names[i],TypeRole::BodyLarge,x+18,406,209,Palette::TextHint);
            p.Type(values[i],TypeRole::HeadlineLarge,x+18,444,209,Palette::Text);
        }
        if(!r.seconds&&!r.earned)p.Type(l.empty,TypeRole::BodyLarge,108,552,1064,Palette::TextHint);
        break;}
    case Ach::RecapSlide::favorite:{
        if(r.top_games.empty())break;
        const auto& g=r.top_games.front();
        RecapArtwork(p,asset,g.artwork,104,150,375,444);
        p.Type(l.favorite,TypeRole::HeadlineMedium,528,180,632,Palette::TextHint);
        p.Type(Utf8ToUtf16(g.title),TypeRole::Hero,528,240,632,Palette::Text,1,TextAlign::Leading,2);
        p.Type(Platform(g.platform),TypeRole::BodyLarge,528,384,632,Palette::TextHint);
        p.Type(Time(g.seconds),TypeRole::HeadlineLarge,528,435,632,Palette::Text);
        p.Round(528,503,600,10,5,Palette::Track);
        p.Round(528,503,600*Ratio(g.seconds,r.seconds),10,5,Palette::Accent);
        p.Type(Number(static_cast<int>(100*Ratio(g.seconds,r.seconds)))+L"%",TypeRole::BodyLarge,528,531,600,Palette::TextHint);
        break;}
    case Ach::RecapSlide::ranking:{
        p.Type(l.ranking,TypeRole::HeadlineMedium,108,141,1064,Palette::Text);
        const auto max=r.top_games.empty()?0:r.top_games.front().seconds;
        for(std::size_t i=0;i<r.top_games.size()&&i<5;++i){
            auto& g=r.top_games[i];float y=200+78*float(i);
            p.Type(Number(i+1),TypeRole::HeadlineMedium,108,y+12,45,Palette::TextHint);
            RecapArtwork(p,asset,g.artwork,160,y,62,62);
            p.Type(Utf8ToUtf16(g.title),TypeRole::BodyLarge,246,y+2,710,Palette::Text);
            p.Type(Time(g.seconds),TypeRole::BodyLarge,940,y+2,225,Palette::Text,1,TextAlign::Trailing);
            p.Round(246,y+38,910,6,3,Palette::Track);
            p.Round(246,y+38,910*Ratio(g.seconds,max),6,3,Palette::Accent);
        }
        break;}
    case Ach::RecapSlide::platforms:{
        p.Type(l.platforms,TypeRole::HeadlineMedium,108,141,1064,Palette::Text);
        for(std::size_t i=0;i<r.platforms.size()&&i<5;++i){
            const auto& g=r.platforms[i];float y=205+77*float(i);
            p.Type(Platform(g.platform),TypeRole::HeadlineSmall,108,y,680,Palette::Text);
            p.Type(Time(g.seconds),TypeRole::BodyLarge,850,y+2,315,Palette::Text,1,TextAlign::Trailing);
            p.Round(108,y+35,1057,9,4,Palette::Track);
            p.Round(108,y+35,1057*Ratio(g.seconds,r.seconds),9,4,Palette::Accent);
        }
        break;}
    case Ach::RecapSlide::milestones:{
        p.Type(l.milestones,TypeRole::HeadlineMedium,108,141,1064,Palette::Text);
        p.Type(l.longest,TypeRole::BodyLarge,108,200,1064,Palette::TextHint);
        p.Type(r.longest_session>0?Time(r.longest_session):L"—",TypeRole::HeadlineLarge,108,232,1064,Palette::Text);
        auto draw=[&](const std::optional<Ach::Unlock>& u,std::wstring_view name,float x){
            if(!u)return;
            p.Round(x,327,510,220,16,Palette::Graphite);
            p.Type(name,TypeRole::BodyLarge,x+22,350,466,Palette::TextHint);
            RecapArtwork(p,asset,u->icon,x+22,398,70,70);
            p.Type(Utf8ToUtf16(u->title),TypeRole::HeadlineSmall,x+108,403,375,Palette::Text,1,TextAlign::Leading,3);
        };
        draw(r.first_unlock,l.first,108);draw(r.last_unlock,l.last,660);
        break;}
    }
    const float width=page.count()*18.f-6.f;
    for(std::size_t i=0;i<page.count();++i)p.Round(640-width/2+18*float(i),673,12,5,2,i==page.index()?Palette::Accent:Palette::Graphite);
    p.Prompt(L"B",ButtonColor::B,l.back,64,669);
    if(page.index()+1<page.count())p.Prompt(L"A",ButtonColor::A,l.next,1035,669);
}
}
