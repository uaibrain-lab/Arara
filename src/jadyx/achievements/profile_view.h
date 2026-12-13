// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_view.h"
#include <utility>
namespace Jadyx::AchievementView {
enum class ProfileAction { none,select,create,rename,avatar,backup,restore,back };
struct ProfileLabels {
    std::wstring_view title,active,create,rename,avatar,backup,restore,back,choose;
};
inline constexpr ProfileLabels ProfilesPt{L"Perfis",L"Em uso",L"Novo perfil",L"Renomear",L"Avatar",L"Exportar perfil",L"Importar perfil",L"Voltar",L"Selecionar"};
inline constexpr ProfileLabels ProfilesEn{L"Profiles",L"Active",L"New profile",L"Rename",L"Avatar",L"Export profile",L"Import profile",L"Back",L"Select"};
inline constexpr ProfileLabels ProfilesEs{L"Perfiles",L"Activo",L"Nuevo perfil",L"Renombrar",L"Avatar",L"Exportar perfil",L"Importar perfil",L"Volver",L"Seleccionar"};
// Controller-first state. Effects are handled by the actual host worker;
// profile changes must be rejected during an active game/session.
class ProfilePage {
public:
    static constexpr std::size_t Visible=5;
    void Replace(std::vector<Ach::ProfileInfo> profiles,std::string current){
        auto keep=Selected();
        profiles_=std::move(profiles);current_=std::move(current);focus_=0;
        if(!keep.empty())for(std::size_t i=0;i<profiles_.size();++i)
            if(profiles_[i].id==keep){focus_=i;break;}
        if(keep.empty())for(std::size_t i=0;i<profiles_.size();++i)
            if(profiles_[i].id==current_){focus_=i;break;}
        first_=focus_>=Visible?focus_-Visible+1:0;
        if(profiles_.empty())action_=0;
    }
    void Move(int direction){
        if(direction<0&&focus_)--focus_;
        if(direction>0&&focus_+1<profiles_.size())++focus_;
        if(focus_<first_)first_=focus_;
        if(focus_>=first_+Visible)first_=focus_-Visible+1;
    }
    void MoveAction(int direction){
        const auto n=profiles_.empty()?2u:5u;
        action_=(action_+n+(direction<0?n-1:1))%n;
    }
    ProfileAction Confirm()const{
        if(actions_)return Action();
        return profiles_.empty()?ProfileAction::create:ProfileAction::select;
    }
    void FocusActions(bool yes){actions_=yes;}
    ProfileAction Action()const{
        if(profiles_.empty())return action_==0?ProfileAction::create:ProfileAction::restore;
        constexpr ProfileAction all[]{ProfileAction::create,ProfileAction::rename,ProfileAction::avatar,ProfileAction::backup,ProfileAction::restore};
        return all[action_];
    }
    std::string Selected()const{return focus_<profiles_.size()?profiles_[focus_].id:std::string{};}
    const auto& Profiles()const{return profiles_;}
    const auto& Current()const{return current_;}
    std::size_t Focus()const{return focus_;}
    std::size_t First()const{return first_;}
    unsigned ActionFocus()const{return action_;}
    bool Actions()const{return actions_;}
private:
    std::vector<Ach::ProfileInfo> profiles_;
    std::string current_;
    std::size_t focus_=0,first_=0;
    unsigned action_=0;
    bool actions_=false;
};
inline void DrawProfiles(UiPainter& p,const ProfilePage& page,const ProfileLabels& l,
                         const PaintAsset& asset={}){
    p.Round(0,0,1280,720,0,Palette::Canvas);
    p.Type(l.title,TypeRole::HeadlineLarge,64,36,1152,Palette::Text);
    const auto& rows=page.Profiles();
    for(auto i=page.First();i<std::min(rows.size(),page.First()+ProfilePage::Visible);++i){
        const auto& r=rows[i];float y=116+88.f*float(i-page.First());
        bool focus=!page.Actions()&&i==page.Focus();
        p.SelectionCard(64,y,740,78,focus,12);
        if(focus)p.FocusGlow(64,y,740,78,12,1);
        if(!asset||r.avatar.empty()||!asset(r.avatar,78,y+12,54,54)){
            p.Round(78,y+12,54,54,27,Palette::Graphite);
            auto name=Utf8ToUtf16(r.name);
            p.Type(name.empty()?L"?":name.substr(0,1),TypeRole::HeadlineMedium,78,y+24,54,Palette::Text,1,TextAlign::Center);
        }
        p.Type(Utf8ToUtf16(r.name),TypeRole::HeadlineSmall,150,y+22,470,Palette::Text);
        if(r.id==page.Current())p.Type(l.active,TypeRole::LabelLarge,620,y+29,166,Palette::TextHint,1,TextAlign::Trailing);
    }
    p.ScrollIndicator(812,116,430,page.First(),ProfilePage::Visible,rows.size());
    const std::wstring_view labels[]{l.create,l.rename,l.avatar,l.backup,l.restore};
    unsigned n=rows.empty()?2:5;
    for(unsigned i=0;i<n;++i){
        auto label=rows.empty()&&i==1?l.restore:labels[i];
        float y=116+75.f*i;bool focus=page.Actions()&&page.ActionFocus()==i;
        p.SelectionCard(850,y,366,64,focus,12);
        if(focus)p.FocusGlow(850,y,366,64,12,1);
        p.Type(label,TypeRole::BodyLarge,874,y+20,316,Palette::Text);
    }
    p.Prompt(L"A",ButtonColor::A,l.choose,64,670);
    p.Prompt(L"B",ButtonColor::B,l.back,1040,670);
}
}
