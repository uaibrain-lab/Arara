// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/library_session.h"
namespace Jadyx {
using namespace AchievementView;
namespace {
// What stopped the player and what to do about it, instead of a page that failed to load.
void Refuse(ProfileNavigation& n,bool portal_open){
    const std::wstring_view lang=I18n::CurrentUiLanguage().tag;
    const bool pt=lang.starts_with(L"pt"),es=lang.starts_with(L"es");
    n.notice=portal_open?(pt?L"Feche o Portal Arara antes de mudar o perfil.":es?L"Cierra el Portal Arara antes de cambiar el perfil.":L"Close the Arara Portal before changing the profile."):
        (pt?L"Não foi possível abrir o Portal Arara. Confira a rede do console.":es?L"No se pudo abrir el Portal Arara. Revisa la red de la consola.":L"The Arara Portal could not be opened. Check the console's network.");
    n.failed=true;
}
}
bool LibrarySession::CanOpenProfile()const{return achievement_runtime&&HeaderAvailable();}
void LibrarySession::OpenProfileRoute(ProfileRoute route,std::string game){
    if(profile_work.valid()||!achievement_runtime)return;
    profile_navigation.route=route;profile_navigation.failed=false;profile_navigation.notice.clear();
    if(route==ProfileRoute::closed||route==ProfileRoute::menu||route==ProfileRoute::edit){dirty=true;return;}
    profile_navigation.loading=true;
    auto* runtime=achievement_runtime;
    try{
        profile_work=std::async(std::launch::async,[runtime,route,game=std::move(game)]{
            NavigationData result;
            auto& store=runtime->store;
            result.route=route;
            const auto active=store.active_identity();
            if(active){result.profile=active->profile.id;result.revision=active->revision;}
            if(route==ProfileRoute::profiles){result.profiles=store.profiles();result.pictures=ReadPagePictures(store,result);return result;}
            if(!active)throw std::runtime_error("no active profile");
            if(route==ProfileRoute::achievements){
                if(game.empty())result.hub=store.hub(result.profile);
                else{result.game=game;result.rows=store.achievement_rows(result.profile,game);}
            }else result.recap=store.recap(result.profile);
            result.pictures=ReadPagePictures(store,result);
            return result;
        });
    }catch(...){profile_navigation.loading=false;profile_navigation.failed=true;}
    dirty=true;
}
bool LibrarySession::HandleProfileNavigation(){
    auto& n=profile_navigation;
    if(!achievement_runtime)return false;
    if(profile_portal_return||n.refresh_identity){
        if(configuration.network_screen||configuration.confirm_import||achievement_review_work.valid())return false;
        if(!profile_edit_work.valid()&&!profile_switch_work.valid()&&!profile_work.valid()){
            if(profile_portal_return)n.route=ProfileRoute::edit;
            profile_portal_return=false;n.refresh_identity=false;
            auto* runtime=achievement_runtime;n.loading=true;
            try{profile_edit_work=std::async(std::launch::async,[runtime]{return ReadProfile(*runtime);});}
            catch(...){n.loading=false;n.failed=true;}
            dirty=true;
        }
    }
    if(profile_edit_work.valid()){
        actions=0;pressed_tab.reset();
        if(profile_edit_work.wait_for(std::chrono::seconds{0})!=std::future_status::ready)return true;
        try{ApplyProfile(n,profile_edit_work.get());}
        catch(...){n.failed=true;}
        n.loading=false;dirty=true;return true;
    }
    if((n.route==ProfileRoute::edit||n.creating)&&system_page.name_editor){
        actions=0;pressed_tab.reset();
        if(!finish_name_editor)return true;
        const bool accept=*finish_name_editor;finish_name_editor.reset();
        const bool creating=n.creating;n.creating=false;
        auto reviewed_id=std::move(n.editor_profile);
        const auto reviewed_revision=n.editor_revision;n.editor_revision=0;
        auto name=system_page.name_editor->Value();system_page.name_editor.reset();
        while(!name.empty()&&name.back()==L' ')name.pop_back();
        while(!name.empty()&&name.front()==L' ')name.erase(name.begin());
        if(accept&&!name.empty()){
            if(creating){
                auto* runtime=achievement_runtime;n.loading=true;
                try{profile_switch_work=std::async(std::launch::async,[runtime,name=Utf16ToUtf8(name)]{
                    auto id=NewProfileId();runtime->store.create_and_select_profile(id,name);
                    return ReadProfile(*runtime,id);
                });}catch(...){n.loading=false;n.failed=true;}
                dirty=true;return true;
            }
            auto* runtime=achievement_runtime;
            n.loading=true;
            try{profile_edit_work=std::async(std::launch::async,[runtime,id=std::move(reviewed_id),reviewed_revision,name=Utf16ToUtf8(name)]{
                runtime->store.rename_profile(id,name,reviewed_revision);return ReadProfile(*runtime,id);
            });}catch(...){n.loading=false;n.failed=true;}
        }
        dirty=true;return true;
    }
    if(profile_work.valid()&&profile_work.wait_for(std::chrono::seconds{0})==std::future_status::ready){
        try{
            auto result=profile_work.get();
            const auto current=achievement_runtime->store.active_identity();
            if(!CanApplyProfileRoute(result.route,n.route,result.profile,result.revision,
                   current?std::string_view{current->profile.id}:std::string_view{},current?current->revision:0,
                   n.active.id,n.identity_revision)){
                // The player left the page, or the profile changed under it: show neither as the other's.
                if(n.route==result.route)n.route=ProfileRoute::menu;
                n.hub={};n.recap={};n.pictures.clear();n.refresh_identity=true;
                n.loading=false;dirty=true;actions=0;pressed_tab.reset();return true;
            }
            // Covers of the list stay while one game's trophies are open over it.
            if(result.game.empty())n.pictures=std::move(result.pictures);
            else n.pictures.merge(result.pictures);
            if(n.route==ProfileRoute::achievements){
                if(result.game.empty())n.hub.replace(std::move(result.hub));
                else n.hub.show_game(std::move(result.game),std::move(result.rows));
            }else if(n.route==ProfileRoute::profiles){n.profiles.Replace(std::move(result.profiles),result.profile);n.create_focus=n.profiles.Profiles().empty();}
            else n.recap.replace(std::move(result.recap));
        }catch(...){n.failed=true;}
        n.loading=false;dirty=true;
    }
    if(profile_switch_work.valid()){
        actions=0;pressed_tab.reset();
        if(profile_switch_work.wait_for(std::chrono::seconds{0})!=std::future_status::ready)return true;
        try{ApplyProfile(n,profile_switch_work.get());n.route=ProfileRoute::menu;}
        catch(...){n.failed=true;}
        n.loading=false;dirty=true;return true;
    }
    if(n.route==ProfileRoute::closed)return false; // central header owns focus
    if(n.loading){actions=0;pressed_tab.reset();return true;}
    const auto keys=actions;actions=0;pressed_tab.reset();
    if(n.failed){if(keys&Quit){n.failed=false;n.notice.clear();n.route=ProfileRoute::menu;dirty=true;}return true;}
    if(n.route==ProfileRoute::menu){
        if(keys&Quit){n.route=ProfileRoute::closed;n.pictures.clear();header_focus=0;}
        else if(keys&Up)n.menu_focus=(n.menu_focus+n.MenuCount()-1)%n.MenuCount();
        else if(keys&Down)n.menu_focus=(n.menu_focus+1)%n.MenuCount();
        else if(keys&Play){
            constexpr ProfileRoute routes[]{ProfileRoute::edit,ProfileRoute::achievements,ProfileRoute::statistics,ProfileRoute::recap,ProfileRoute::profiles};
            OpenProfileRoute(routes[n.menu_focus]);
        }
    }else if(n.route==ProfileRoute::edit){
        if(keys&Quit)n.route=ProfileRoute::menu;
        else if(keys&Up)n.edit_focus=(n.edit_focus+3)%4;
        else if(keys&Down)n.edit_focus=(n.edit_focus+1)%4;
        else if(keys&Play&&!n.active.id.empty()){
            if(n.edit_focus<2&&network_portal.Status().running){Refuse(n,true);dirty=true;return true;}
            if(n.edit_focus==0){
                n.editor_profile=n.active.id;n.editor_revision=n.identity_revision;
                system_page.name_editor.emplace(Utf8ToUtf16(n.active.name),32);
                system_page.editor_purpose=EditorPurpose::UserName;
                system_page.editor_notice.clear();finish_name_editor.reset();
            }else if(n.edit_focus==1){
                // Avatar picker is scoped to the stable active ID, not a
                // selection left over from the switch-profile page.
                n.profiles=ProfilePage{};n.profiles.Replace({n.active},n.active.id);
                if(n.profiles.OpenAvatar()){n.avatar_revision=n.identity_revision;n.route=ProfileRoute::avatar;}
            }else{
                if(network_portal.Status().running||StartPortal()){
                    profile_portal_return=true;n.route=ProfileRoute::closed;header_focus.reset();
                    SwitchTab(LibraryTab::Home);
                    configuration.network_screen=true;configuration.network_update=false;configuration.network_action=1;
                    configuration.network=network_portal.Status();
                }else Refuse(n,false);
            }
        }
    }else if(n.route==ProfileRoute::avatar){
        if(keys&Quit){n.profiles.CloseAvatar();n.route=ProfileRoute::edit;}
        else if(keys&Up)n.profiles.MoveAvatar(0,-1);
        else if(keys&Down)n.profiles.MoveAvatar(0,1);
        else if(keys&Left)n.profiles.MoveAvatar(-1,0);
        else if(keys&Right)n.profiles.MoveAvatar(1,0);
        else if(keys&Play){
            auto choice=n.profiles.ConfirmAvatar();
            if(choice.action==AvatarAction::portal){
                if(network_portal.Status().running||StartPortal()){
                    n.profiles.CloseAvatar();profile_portal_return=true;n.route=ProfileRoute::closed;header_focus.reset();
                    SwitchTab(LibraryTab::Home);
                    configuration.network_screen=true;configuration.network_update=false;configuration.network_action=1;
                    configuration.network=network_portal.Status();
                }else Refuse(n,false);
            }else if(choice.action==AvatarAction::preset){
                auto* runtime=achievement_runtime;n.loading=true;n.route=ProfileRoute::edit;n.profiles.CloseAvatar();
                const auto revision=n.avatar_revision;
                try{profile_edit_work=std::async(std::launch::async,[runtime,choice,revision]{
                    runtime->store.set_reviewed_avatar(choice.profile,revision,MakePresetAvatar(choice.preset));
                    return ReadProfile(*runtime,choice.profile);
                });}catch(...){n.failed=true;n.loading=false;}
            }
        }
    }else if(n.route==ProfileRoute::achievements){
        std::optional<Ach::HubInput> input;
        if(keys&Quit)input=Ach::HubInput::back;else if(keys&Play)input=Ach::HubInput::confirm;
        else if(keys&Up)input=Ach::HubInput::up;else if(keys&Down)input=Ach::HubInput::down;
        else if(keys&Left)input=Ach::HubInput::left;else if(keys&Right)input=Ach::HubInput::right;
        else if(keys&PreviousTab)input=Ach::HubInput::previous_filter;else if(keys&NextTab)input=Ach::HubInput::next_filter;
        if(input){
            auto effect=n.hub.input(*input);
            if(effect==Ach::HubEffect::open_game)OpenProfileRoute(ProfileRoute::achievements,n.hub.selected_game());
            else if(effect==Ach::HubEffect::close_hub)n.route=ProfileRoute::menu;
        }
    }else if(n.route==ProfileRoute::recap){
        if(keys&Quit)n.route=ProfileRoute::menu;
        else if(keys&(Play|Right|NextTab))n.recap.next();
        else if(keys&(Left|PreviousTab))n.recap.previous();
    }else if(n.route==ProfileRoute::statistics){
        if(keys&Quit)n.route=ProfileRoute::menu;
    }else if(n.route==ProfileRoute::profiles){
        if(keys&Quit)n.route=ProfileRoute::menu;
        else if(keys&Up){
            if(n.create_focus&&!n.profiles.Profiles().empty())n.create_focus=false;
            else n.profiles.Move(-1);
        }else if(keys&Down){
            if(n.profiles.Profiles().empty())n.create_focus=true;
            else if(n.profiles.Focus()+1<n.profiles.Profiles().size())n.profiles.Move(1);
        }else if(keys&Play){
            if(n.create_focus){
                // End paired work before changing the active identity.
                if(network_portal.Status().running){Refuse(n,true);dirty=true;return true;}
                n.creating=true;system_page.name_editor.emplace(L"",32);
                system_page.editor_purpose=EditorPurpose::UserName;
                system_page.editor_notice.clear();finish_name_editor.reset();
                dirty=true;return true;
            }
            const auto id=n.profiles.Selected();
            // Switching while paired could redirect an in-flight export or
            // avatar operation. Require closing the existing portal first.
            if(!id.empty()&&id!=n.active.id&&!network_portal.Status().running){
                auto* runtime=achievement_runtime;n.loading=true;
                try{profile_switch_work=std::async(std::launch::async,[runtime,id]{
                    auto rows=runtime->store.profiles();
                    auto it=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return r.id==id;});
                    if(it==rows.end())throw std::invalid_argument("missing profile");
                    runtime->store.select_profile(id);return ReadProfile(*runtime,id);
                });}catch(...){n.failed=true;n.loading=false;}
            }else if(id==n.active.id)n.route=ProfileRoute::menu;
            else Refuse(n,true);
        }
    }
    dirty|=keys!=0;return true;
}
}
