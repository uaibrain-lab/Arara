// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/library_session.h"
#include "jadyx/storage/utf8.h"
namespace Jadyx {
using I18n::Tr;
bool LibrarySession::HandleAchievementTransfer(){
    using arara::achievements::TransferPhase;
    if(!achievement_portal)return false;
    // Complete or reject on a worker; keep the main loop alive while applying.
    if(achievement_review_work.valid()){
        actions=0;pressed_tab.reset();
        if(achievement_review_work.wait_for(std::chrono::seconds{0})!=std::future_status::ready)return true;
        bool ok=false;try{ok=achievement_review_work.get();}catch(...){}
        achievement_review_serial=0;configuration.confirm_import=false;
        if(ok&&!achievement_review_approved)configuration.notice.clear();
        else configuration.notice=Tr(ok?T::ImportDone:T::ImportFailedKept);
        dirty=true;return true;
    }
    auto snapshot=achievement_portal->TryReview();
    if(achievement_review_serial){
        if(!snapshot)return true;
        if(snapshot->phase!=TransferPhase::review||snapshot->serial!=achievement_review_serial){
            achievement_review_serial=0;configuration.confirm_import=false;actions=0;dirty=true;return true;
        }
        if(actions&(Left|Right|Up|Down))configuration.network_action^=1;
        if(actions&(Quit|Play)){
            const auto serial=achievement_review_serial;
            const bool approve=!(actions&Quit)&&(actions&Play)&&configuration.network_action==1;
            // Keep this modal until the worker returns; no game launch or
            // second operation can occur while it owns the restore.
            achievement_review_approved=approve;
            auto* portal=achievement_portal.get();
            try{
                achievement_review_work=std::async(std::launch::async,[portal,serial,approve]{
                    return approve?portal->Approve(serial).has_value():portal->Reject(serial);
                });
            }catch(...){
                achievement_review_serial=0;configuration.confirm_import=false;
                configuration.notice=Tr(T::ImportFailedKept);
            }
            dirty=true;
        }
        dirty|=actions!=0;actions=0;pressed_tab.reset();return true;
    }
    if(!snapshot||snapshot->phase!=TransferPhase::review||
       !configuration.network_screen||configuration.network_update||
       configuration.confirm_import||configuration.busy||import_progress.confirmation.load()||
       picker||validation.valid()||loading||setup_future.valid()||content_session||
       game_options.open||system_page.name_editor||panel.BindingEditorOpen()||
       updater.CurrentPhase()==Updates::Phase::Preparing||updater.CurrentPhase()==Updates::Phase::Requested)return false;
    // Do not treat a previously pressed A as confirmation of a new upload.
    auto name=Utf8ToUtf16(snapshot->name);
    for(auto& ch:name)if(ch<32||ch==127)ch=L' ';
    if(name.size()>64)name.resize(64);
    const auto language=I18n::CurrentUiLanguage().tag;
    const bool pt=language.starts_with(L"pt"),es=language.starts_with(L"es");
    const auto title=pt?L"Restaurar perfil":es?L"Restaurar perfil":L"Restore profile";
    const auto awards=pt?L"Conquistas":es?L"Logros":L"Achievements";
    const auto games=pt?L"Jogos":es?L"Juegos":L"Games";
    const auto sessions=pt?L"Sessões":es?L"Sesiones":L"Sessions";
    const auto note=pt?L"Os dados existentes serão preservados.":es?L"Se conservarán los datos existentes.":L"Existing data will be preserved.";
    configuration.review_text=std::wstring(title)+L": "+name+L"\n\n"+
        awards+std::wstring(L": ")+std::to_wstring(snapshot->awards)+L"\n"+
        games+std::wstring(L": ")+std::to_wstring(snapshot->games)+L"\n"+
        sessions+std::wstring(L": ")+std::to_wstring(snapshot->sessions)+L"\n\n"+note;
    achievement_review_serial=snapshot->serial;
    configuration.confirm_import=true;configuration.network_action=0;
    actions=0;pressed_tab.reset();dirty=true;return true;
}
}
