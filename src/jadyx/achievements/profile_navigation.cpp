// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/library_session.h"
namespace Jadyx {
using namespace AchievementView;
bool LibrarySession::CanOpenProfile()const{
    return achievement_runtime&&!app_mode&&!loading&&!configuration.busy&&!configuration.open&&
        !configuration.network_screen&&!configuration.confirm_import&&!settings&&!game_options.open&&
        !content_session&&!picker&&!validation.valid()&&!setup_future.valid()&&!missing_content&&
        !system_page.open&&!graphics_page.open&&!panel.BindingEditorOpen()&&!panel.expanded&&
        updater.CurrentPhase()!=Updates::Phase::Preparing&&updater.CurrentPhase()!=Updates::Phase::Requested&&
        (tab==LibraryTab::Home||tab==LibraryTab::Library);
}
void LibrarySession::OpenProfileRoute(ProfileRoute route,std::string game){
    if(profile_work.valid()||!achievement_runtime)return;
    profile_navigation.route=route;profile_navigation.failed=false;
    if(route==ProfileRoute::closed||route==ProfileRoute::menu||route==ProfileRoute::edit){dirty=true;return;}
    profile_navigation.loading=true;
    auto* runtime=achievement_runtime;
    try{
        profile_work=std::async(std::launch::async,[runtime,route,game=std::move(game)]{
            NavigationData result;
            auto& store=runtime->store;
            result.route=route;
            auto active=store.active_identity();
            if(active){result.profile=std::move(active->profile.id);result.revision=active->revision;}
            if(route==ProfileRoute::profiles){result.profiles=store.profiles();return result;}
            if(!active)throw std::runtime_error("no active profile");
            if(route==ProfileRoute::achievements){
                if(game.empty())result.hub=store.hub(result.profile);
                else{result.game=game;result.rows=store.achievement_rows(result.profile,game);}
            }else result.recap=store.recap(result.profile);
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
            const std::string_view current_id=current?std::string_view(current->profile.id):std::string_view{};
            const auto current_revision=current?current->revision:0;
            if(!CanApplyProfileRoute(result.route,n.route,result.profile,result.revision,
                                     current_id,current_revision,n.active.id,n.identity_revision)){
                if(n.route==result.route)n.route=ProfileRoute::menu;
                n.hub={};n.recap={};n.refresh_identity=true;
                n.loading=false;dirty=true;
                actions=0;pressed_tab.reset();return true;
            }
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
    if(n.route==ProfileRoute::closed){
        if(!CanOpenProfile()){n.header_focus=false;return false;}
        // Above the first library row/filter or the Home rail: enter the
        // header instead of stealing an existing shortcut.
        const bool at_top=tab==LibraryTab::Home?
            (rail||(selected<LibraryLayout::Columns&&!LibraryLayout::RailCount(scan.entries))):filter_focus;
        if(!n.header_focus&&(actions&Up)&&at_top){n.header_focus=true;actions=0;dirty=true;return true;}
        if(!n.header_focus)return false;
        if(actions&(Down|Quit|PreviousTab|NextTab)){n.header_focus=false;actions=0;pressed_tab.reset();dirty=true;return true;}
        if(actions&Play){n.route=ProfileRoute::menu;n.menu_focus=0;n.refresh_identity=true;}
        dirty|=actions!=0;actions=0;pressed_tab.reset();return true;
    }
    if(n.loading){actions=0;pressed_tab.reset();return true;}
    const auto keys=actions;actions=0;pressed_tab.reset();
    if(n.failed){if(keys&Quit){n.failed=false;n.route=ProfileRoute::menu;dirty=true;}return true;}
    if(n.route==ProfileRoute::menu){
        if(keys&Quit){n.route=ProfileRoute::closed;n.header_focus=true;}
        else if(keys&Up)n.menu_focus=(n.menu_focus+4)%5;
        else if(keys&Down)n.menu_focus=(n.menu_focus+1)%5;
        else if(keys&Play){
            constexpr ProfileRoute routes[]{ProfileRoute::edit,ProfileRoute::achievements,ProfileRoute::statistics,ProfileRoute::recap,ProfileRoute::profiles};
            OpenProfileRoute(routes[n.menu_focus]);
        }
    }else if(n.route==ProfileRoute::edit){
        if(n.xenia_review_open){
            if(keys&Quit){n.xenia_review_open=false;n.xenia_review.reset();}
            else if(keys&Left)n.xenia_confirm=false;
            else if((keys&Right)&&n.xenia_review)n.xenia_confirm=true;
            else if(keys&Play){
                auto review=std::move(n.xenia_review);n.xenia_review.reset();n.xenia_review_open=false;
                if(n.xenia_confirm&&review&&!network_portal.Status().running){
                    auto* runtime=achievement_runtime;n.loading=true;
                    try{profile_edit_work=std::async(std::launch::async,[runtime,review=*review]{
                        runtime->ApplyXeniaIdentity(review);return ReadProfile(*runtime,review.profile);
                    });}catch(...){n.loading=false;n.failed=true;}
                }
            }
            dirty|=keys!=0;return true;
        }
        if(keys&Quit)n.route=ProfileRoute::menu;
        else if(keys&Up)n.edit_focus=(n.edit_focus+4)%5;
        else if(keys&Down)n.edit_focus=(n.edit_focus+1)%5;
        else if(keys&Play&&!n.active.id.empty()){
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
            }else if(n.edit_focus==4){
                if(network_portal.Status().running){n.failed=true;dirty=true;return true;}
                n.xenia_review.reset();n.xenia_confirm=false;n.xenia_review_open=true;
                for(const auto& identity:n.native_identities)if(identity.platform=="xbox360"){
                    n.xenia_review=XeniaIdentityReview{n.active.id,identity.account,n.identity_revision,0,true};break;
                }
                if(!n.xenia_review)n.xenia_review=achievement_runtime->ReviewXeniaIdentity(n.active.id,n.identity_revision);
            }else{
                if(network_portal.Status().running||StartPortal()){
                    profile_portal_return=true;n.route=ProfileRoute::closed;n.header_focus=false;
                    configuration.network_screen=true;configuration.network_update=false;configuration.network_action=1;
                    configuration.network=network_portal.Status();
                }else n.failed=true;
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
                    n.profiles.CloseAvatar();profile_portal_return=true;n.route=ProfileRoute::closed;n.header_focus=false;
                    configuration.network_screen=true;configuration.network_update=false;configuration.network_action=1;
                    configuration.network=network_portal.Status();
                }else n.failed=true;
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
            if(n.profiles.Profiles().empty()||n.profiles.Focus()+1>=n.profiles.Profiles().size())n.create_focus=true;
            else n.profiles.Move(1);
        }else if(keys&Play){
            if(n.create_focus){
                // End paired work before changing the active identity.
                if(network_portal.Status().running){n.failed=true;dirty=true;return true;}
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
            else n.failed=true;
        }
    }
    dirty|=keys!=0;return true;
}
}
