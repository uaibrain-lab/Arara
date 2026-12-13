// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/achievements/achievement_view.h"
#include "jadyx/achievements/profile_avatars.h"
#include <utility>
namespace Jadyx::AchievementView {
enum class ProfileAction { none,select,create,rename,avatar,backup,restore,back };
enum class AvatarAction { preset,portal,back };
struct AvatarChoice { AvatarAction action; std::string profile; std::size_t preset{}; };
struct ProfileLabels {
    std::wstring_view title,active,create,rename,avatar,backup,restore,back,choose;
    std::wstring_view avatar_title,avatar_hint,portal,portal_hint;
};
inline constexpr ProfileLabels ProfilesPt{L"Perfis",L"Em uso",L"Novo perfil",L"Renomear",L"Avatar",L"Exportar perfil",L"Importar perfil",L"Voltar",L"Selecionar",L"Escolha seu avatar",L"Uma imagem para todo o Arara.",L"Importar foto",L"Envie uma imagem pelo portal no celular ou PC."};
inline constexpr ProfileLabels ProfilesEn{L"Profiles",L"Active",L"New profile",L"Rename",L"Avatar",L"Export profile",L"Import profile",L"Back",L"Select",L"Choose your avatar",L"One image across Arara.",L"Import photo",L"Send an image through the portal on your phone or PC."};
inline constexpr ProfileLabels ProfilesEs{L"Perfiles",L"Activo",L"Nuevo perfil",L"Renombrar",L"Avatar",L"Exportar perfil",L"Importar perfil",L"Volver",L"Seleccionar",L"Elige tu avatar",L"Una imagen para todo Arara.",L"Importar foto",L"Envía una imagen desde el portal en tu móvil o PC."};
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
        if(!avatar_profile_.empty()&&std::none_of(profiles_.begin(),profiles_.end(),[&](const auto& p){return p.id==avatar_profile_;}))CloseAvatar();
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
    bool OpenAvatar(){
        avatar_profile_=Selected();avatar_focus_=0;return !avatar_profile_.empty();
    }
    void CloseAvatar(){avatar_profile_.clear();avatar_focus_=0;}
    bool AvatarOpen()const{return !avatar_profile_.empty();}
    std::size_t AvatarFocus()const{return avatar_focus_;}
    const std::string& AvatarProfile()const{return avatar_profile_;}
    void MoveAvatar(int dx,int dy){
        if(!AvatarOpen())return;
        constexpr std::size_t cols=4,portal=AvatarPresets.size();
        if(avatar_focus_==portal){if(dy<0)avatar_focus_=last_avatar_;return;}
        auto row=avatar_focus_/cols,col=avatar_focus_%cols;
        if(dx<0&&col) --col;
        if(dx>0&&col+1<cols)++col;
        if(dy>0&&row==1){last_avatar_=row*cols+col;avatar_focus_=portal;return;}
        if(dy<0&&row) --row;
        if(dy>0&&row==0)++row;
        avatar_focus_=row*cols+col;
    }
    AvatarChoice ConfirmAvatar()const{
        if(!AvatarOpen())return {AvatarAction::back,{}};
        return {avatar_focus_==AvatarPresets.size()?AvatarAction::portal:AvatarAction::preset,
                avatar_profile_,avatar_focus_};
    }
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
    std::string avatar_profile_;
    std::size_t avatar_focus_=0,last_avatar_=4;
};
inline void DrawPresetAvatar(UiPainter& p,const AvatarPreset& avatar,float x,float y,float size){
    p.Round(x,y,size,size,10,avatar.background);
    p.PushClip(x,y,size,size);
    const float k=size/100.f;
    for(const auto& s:avatar.shapes)if(s.w>0&&s.h>0)
        p.Round(x+s.x*k,y+s.y*k,s.w*k,s.h*k,s.r*k,s.rgb);
    p.PopClip();
}
inline void DrawAvatarPicker(UiPainter& p,const ProfilePage& page,const ProfileLabels& l){
    p.Round(0,0,1280,720,0,Palette::Canvas);
    p.Type(l.avatar_title,TypeRole::HeadlineLarge,64,32,1152,Palette::Text);
    p.Type(l.avatar_hint,TypeRole::BodyLarge,64,86,1152,Palette::TextHint);
    for(std::size_t i=0;i<AvatarPresets.size();++i){
        const float x=64+float(i%4)*290,y=142+float(i/4)*184;
        const bool focus=page.AvatarFocus()==i;
        p.SelectionCard(x,y,266,166,focus,14);
        if(focus)p.FocusGlow(x,y,266,166,14,1);
        DrawPresetAvatar(p,AvatarPresets[i],x+77,y+12,112);
        const auto& a=AvatarPresets[i];
        const auto name=&l==&ProfilesPt?a.pt:(&l==&ProfilesEs?a.es:a.en);
        p.Type(name,TypeRole::BodyLarge,x+8,y+132,250,Palette::Text,1,TextAlign::Center);
    }
    const bool portal=page.AvatarFocus()==AvatarPresets.size();
    p.SelectionCard(64,520,1136,100,portal,14);
    if(portal)p.FocusGlow(64,520,1136,100,14,1);
    p.Type(l.portal,TypeRole::HeadlineSmall,92,535,1032,Palette::Text);
    p.Type(l.portal_hint,TypeRole::BodyLarge,92,572,1032,Palette::TextHint);
    p.Prompt(L"A",ButtonColor::A,l.choose,64,670);
    p.Prompt(L"B",ButtonColor::B,l.back,1040,670);
}
inline void DrawProfiles(UiPainter& p,const ProfilePage& page,const ProfileLabels& l,
                         const PaintAsset& asset={}){
    if(page.AvatarOpen()){DrawAvatarPicker(p,page,l);return;}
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
