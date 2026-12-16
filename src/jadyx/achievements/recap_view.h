// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_view.h"
#include "arara/achievements/presentation.hpp"
namespace Jadyx::AchievementView {
struct RecapLabels {
    std::wstring_view title,total,favorite,ranking,platforms,milestones,games,sessions,longest,first,last,empty,next,back,achievements,platinum,first_session,average,nonstop;
};
inline constexpr RecapLabels RecapPt{L"Retrospectiva",L"Seu tempo de jogo",L"Seu jogo favorito",L"Os mais jogados",L"Suas plataformas",L"Seus marcos",L"Jogos",L"Sessões",L"Maior sessão",L"Primeira conquista",L"Última conquista",L"Seu histórico começa quando você joga.",L"Próximo",L"Voltar",L"Conquistas",L"Platinas",L"Primeiro registro",L"Média por sessão",L"dias seguidos de jogo"};
inline constexpr RecapLabels RecapEn{L"Your recap",L"Your play time",L"Your favorite game",L"Most played",L"Your platforms",L"Your milestones",L"Games",L"Sessions",L"Longest session",L"First achievement",L"Latest achievement",L"Your history begins when you play.",L"Next",L"Back",L"Achievements",L"Platinums",L"First recorded",L"Average session",L"days of play, back to back"};
inline constexpr RecapLabels RecapEs{L"Retrospectiva",L"Tu tiempo de juego",L"Tu juego favorito",L"Más jugados",L"Tus plataformas",L"Tus hitos",L"Juegos",L"Sesiones",L"Sesión más larga",L"Primer logro",L"Último logro",L"Tu historial comienza cuando juegas.",L"Siguiente",L"Volver",L"Logros",L"Platinos",L"Primer registro",L"Promedio por sesión",L"días seguidos de juego"};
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
        p.Text(Time(r.seconds),108,206,76,Palette::Text,600,108,true);
        if(r.seconds>=2*86400)p.Type(Number(r.seconds/86400)+L" "+std::wstring(l.nonstop),TypeRole::BodyLarge,108,318,600,Palette::TextHint);
        // The games behind the number, the most played in front.
        float cover=1172-142;
        for(std::size_t i=0;i<r.top_games.size()&&i<3;++i,cover-=158)RecapArtwork(p,asset,r.top_games[std::min<std::size_t>(r.top_games.size(),3)-1-i].artwork,cover,154,142,190);
        const std::wstring values[]{Number(r.games_played),Number(r.sessions),Number(r.earned),Number(r.platinum)};
        const std::wstring_view names[]{l.games,l.sessions,l.achievements,l.platinum};
        for(int i=0;i<4;++i){
            float x=108+float(i)*273;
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
            p.Type(Time(g.seconds),TypeRole::BodyLarge,931,y+2,225,Palette::Text,1,TextAlign::Trailing);
            p.Round(246,y+38,910,6,3,Palette::Track);
            p.Round(246,y+38,910*Ratio(g.seconds,max),6,3,Palette::Accent);
        }
        break;}
    case Ach::RecapSlide::platforms:{
        p.Type(l.platforms,TypeRole::HeadlineMedium,108,141,1064,Palette::Text);
        const auto count=std::min<std::size_t>(r.platforms.size(),5);
        const float step=count>3?77.f:126.f,top=count>3?205.f:214.f;
        for(std::size_t i=0;i<count;++i){
            const auto& g=r.platforms[i];const float y=top+step*float(i),share=Ratio(g.seconds,r.seconds);
            p.Type(Platform(g.platform),count>3?TypeRole::HeadlineSmall:TypeRole::HeadlineMedium,108,y,680,Palette::Text);
            p.Type(Time(g.seconds)+L"  ·  "+Number(static_cast<int>(share*100+.5f))+L"%",TypeRole::BodyLarge,750,y+(count>3?2.f:8.f),415,Palette::Text,1,TextAlign::Trailing);
            const float bar=y+(count>3?35.f:50.f),height=count>3?9.f:14.f;
            p.Round(108,bar,1057,height,height/2,Palette::Track);
            p.Round(108,bar,std::max(height,1057*share),height,height/2,Palette::Accent);
        }
        break;}
    case Ach::RecapSlide::milestones:{
        p.Type(l.milestones,TypeRole::HeadlineMedium,108,141,1064,Palette::Text);
        const std::wstring_view names[]{l.longest,l.average,l.first_session};
        const std::wstring values[]{r.longest_session>0?Time(r.longest_session):L"—",
            r.sessions>0&&r.seconds>0?Time(r.seconds/r.sessions):L"—",r.first_played>0?Day(r.first_played):L"—"};
        for(int i=0;i<3;++i){
            const float x=108+355.f*float(i);
            p.Type(names[i],TypeRole::BodyLarge,x,200,340,Palette::TextHint);
            p.Type(values[i],TypeRole::HeadlineLarge,x,232,340,Palette::Text);
        }
        auto draw=[&](const std::optional<Ach::Unlock>& u,std::wstring_view name,float x){
            if(!u)return;
            p.Round(x,338,505,212,16,Palette::Graphite);
            p.Type(name,TypeRole::BodyLarge,x+24,360,457,Palette::TextHint);
            RecapArtwork(p,asset,u->icon,x+24,408,112,112);
            p.Type(Utf8ToUtf16(u->title),TypeRole::HeadlineSmall,x+158,412,325,Palette::Text,1,TextAlign::Leading,3);
            p.Type(Day(u->unlocked_at),TypeRole::BodyLarge,x+158,494,325,Palette::TextHint);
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
