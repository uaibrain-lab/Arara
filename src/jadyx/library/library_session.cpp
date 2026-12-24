// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/library_session.h"
#include "jadyx/library/ps2_local_files.h"

#include <memory>

#include "jadyx/amiibo/amiibo_store.h"
#include "jadyx/network/nextendo/service.h"
#include "jadyx/network/retroachievements_http.h"
#include "jadyx/library/engine_settings_storage.h"

namespace Jadyx {
using namespace winrt::Windows::UI::Core;
namespace {
double ReadOversize(const CoreWindow& window, unsigned width) {
    const auto bounds = window.Bounds();
    const auto dpi = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
    const double window_width = bounds.Width * dpi;
    return window_width >= 1.0 ? std::max(1.0, width / window_width) : 1.0;
}

std::uint64_t ReadAppMemoryLimit() {
    std::uint64_t app_memory_limit{};
    try { app_memory_limit = winrt::Windows::System::MemoryManager::AppMemoryUsageLimit(); } catch (...) {}
    LOG_INFO(Frontend, "Library: app memory limit {} MiB ({} mode)", app_memory_limit >> 20,
             IsAppModeMemory(app_memory_limit) ? "App" : "Game");
    return app_memory_limit;
}

PortalAmiibo AmiiboForPortal() {
    const auto store = std::make_shared<AmiiboStore>();
    return {
        .list = [store] {
            std::vector<PortalAmiiboFile> files;
            for (const AmiiboFile& file : store->List()) files.push_back({file.name, file.bytes});
            return files;
        },
        .has_key = [store] { return store->HasKey(); },
        .add = [store](const std::string& name, const std::string& bytes, bool replace) {
            return store->Add(name, bytes, replace);
        },
        .remove = [store](const std::string& name) { return store->Remove(name); },
        .set_key = [store](const std::string& bytes) { return store->SetKey(bytes); },
        .remove_key = [store] { return store->RemoveKey(); },
    };
}
} // namespace

LibrarySession::LibrarySession(void* window_abi, unsigned swap_width, unsigned swap_height,
                               const std::filesystem::path& library_root, const std::function<void()>& seed_files,
                               std::string_view pick, std::string_view first_notice, std::uint64_t* program_id_out,
                               std::string_view focus_path)
    : core_window{window_abi}, width{swap_width}, height{swap_height}, root{library_root}, seed{seed_files},
      auto_pick{pick}, initial_notice{first_notice}, selected_program_id{program_id_out}, initial_focus{focus_path},
      window{CoreWindow::GetForCurrentThread()},
      canvas{std::make_unique<LibraryCanvas>(core_window, width, height)},
      oversize{ReadOversize(window, width)}, app_memory_limit{ReadAppMemoryLimit()},
      app_mode{IsAppModeMemory(app_memory_limit)} {
    network_portal.SetLogDirectory(Common::FS::GetEdenPath(Common::FS::EdenPath::LogDir));
    network_portal.SetLibrary(portal_library.View());
    network_portal.SetAmiibo(AmiiboForPortal());
#ifdef ARARA_ACHIEVEMENTS_ENABLED
    try {
        achievement_runtime=&AchievementView::GetRuntime();
        achievement_portal=std::make_unique<AchievementView::ProfilePortal>(achievement_runtime->store);
        AchievementView::ApplyProfile(profile_navigation,AchievementView::ReadProfile(*achievement_runtime));
        auto profile_view=achievement_portal->View();
        profile_view.recap_image=[runtime=achievement_runtime]{return AchievementView::RenderRecapImage(*runtime);};
        network_portal.SetProfiles(std::move(profile_view));
    }catch(...){achievement_portal.reset();achievement_runtime=nullptr;}
#endif
    network_portal.SetNextendo({.sign_in_url = [] { return Network::Nextendo::SignInUrl(); },
                                .finish = [](const std::string& pasted) {
                                    return Network::Nextendo::CompleteSignIn(pasted);
                                }});
    // RetroAchievements: the name and token kept with the classic consoles' files, never the password.
    network_portal.SetRetroAchievements({
        .user = [] { return Classic::ReadRaAccount(ClassicSettingsRoot()).user; },
        .sign_in = [](const std::string& user, const std::string& password) -> std::string {
            const auto signed_in = Classic::SignInToRetroAchievements(user, password, &Classic::SendToRetroAchievements);
            if (!signed_in.account.Valid()) return signed_in.error.empty() ? std::string{"refused"} : signed_in.error;
            const auto root = ClassicSettingsRoot();
            std::error_code ec;
            std::filesystem::create_directories(root, ec);
            return Classic::WriteRaAccount(root, signed_in.account) ? std::string{} : std::string{"disk"};
        },
        .sign_out = [] { return Classic::ForgetRaAccount(ClassicSettingsRoot()); },
        .hardcore = [] { return Classic::ReadRaAccount(ClassicSettingsRoot()).hardcore; },
        .set_hardcore = [](bool on) {
            const auto root = ClassicSettingsRoot();
            auto account = Classic::ReadRaAccount(root);
            if (!account.Valid()) return false;
            account.hardcore = on;
            return Classic::WriteRaAccount(root, account);
        }});
    network_portal.SetUpdatePackage([&] { return updater.PrepareAssistedDownload(); });
    network_suspending = winrt::Windows::ApplicationModel::Core::CoreApplication::Suspending(
        winrt::auto_revoke, [&](const auto&, const winrt::Windows::ApplicationModel::SuspendingEventArgs&) {
            updater.Pause();
            network_portal.Stop();
        });
    system_page.updated = updater.CurrentPhase() == Updates::Phase::Confirmed;
    system_page.scope=SystemScope::General;
    system_page.settings = LoadSystemSettings();
    graphics_page.settings = LoadGraphicsSettings();
    online_page.fields = Online::LoadSavedFields();
    system_page.locale = DetectSystemLocale();
    title_language = ApplySystemSettings().game_language;
    panel.xbox = winrt::Windows::System::Profile::AnalyticsInfo::VersionInfo().DeviceFamily() == L"Windows.Xbox";
    panel.keyboard.bindings = LoadKeyboardBindings();
    play_order = system_page.settings.track_play_time;
    size_changed = window.SizeChanged(winrt::auto_revoke, [&](auto&&, WindowSizeChangedEventArgs const& e) {
        const auto scale = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
        width = std::max(1U, static_cast<unsigned>(e.Size().Width * scale * oversize + 0.5));
        height = std::max(1U, static_cast<unsigned>(e.Size().Height * scale * oversize + 0.5));
        resize = true;
    });
    closed = window.Closed(winrt::auto_revoke, [&](auto&&, CoreWindowEventArgs const&) { window_closed = true; });
    visible = window.VisibilityChanged(winrt::auto_revoke, [&](auto&&, VisibilityChangedEventArgs const&) { dirty = true; });
    activation = window.Activated(winrt::auto_revoke, [&](auto&&, WindowActivatedEventArgs const& e) {
        if (e.WindowActivationState() == CoreWindowActivationState::Deactivated) {
            panel.keyboard.capturing=false;
            if(panel.pad_map.capturing)CancelPadCapture();
            game_options.ps2_wizard.Cancel();configuration.engines.ps2_wizard.Cancel();
            dirty=true;
        }
    });
    // Typing on a real keyboard while the name editor is open; KeyDown handles the rest.
    characters = window.CharacterReceived(winrt::auto_revoke, [&](auto&&, CharacterReceivedEventArgs const& e) {
        if (!system_page.name_editor) return;
        system_page.name_editor->Type(static_cast<wchar_t>(e.KeyCode()));
        system_page.editor_notice.clear();
        dirty = true;
        e.Handled(true);
    });
    keyboard = window.KeyDown(winrt::auto_revoke, [this](auto&&, KeyEventArgs const& e) { OnKeyDown(e); });
    pointer = window.PointerPressed(winrt::auto_revoke, [this](auto&&, PointerEventArgs const& e) { OnPointerPressed(e); });
    wheel = window.PointerWheelChanged(winrt::auto_revoke, [this](auto&&, PointerEventArgs const& e) { OnWheel(e); });
    StartScan();
    // The game that just closed, or one closed from the dashboard: its save goes to its drive.
    if (!app_mode && DriveSaves::AnythingOwed()) {
        std::packaged_task<DriveSaves::Report()> task{[] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
            return DriveSaves::CopyOwed();
        }};
        drive_copy = task.get_future();
        drive_worker = std::jthread(std::move(task));
    }
    // Do not interrupt a direct launch or an App-mode memory warning.
    std::error_code onboarding_error;
    const auto onboarding_marker=Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir)/L"arara-first-use-v1";
    if(!app_mode&&auto_pick.empty()&&!std::filesystem::exists(onboarding_marker,onboarding_error)&&!onboarding_error)
        OpenFirstUse();
}

std::optional<std::string> LibrarySession::Run() {
    while (true) {
        window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
        const auto now = std::chrono::steady_clock::now();
        network_portal.SetUploadsAvailable(!configuration.busy && !drive_copy.valid() && !drive_question->open && !global_ps2_card_task.valid() && !ps2_storage_task.valid() && !picker && !validation.valid() &&
            !game_options.open && !content_session && !settings && !system_page.open && !configuration.engines.ps2_wizard.Active() &&
#ifdef ARARA_ACHIEVEMENTS_ENABLED
            !AchievementTransferBusy() && !ProfileLocalBusy() &&
#endif
            updater.CurrentPhase() != Updates::Phase::Downloading && updater.CurrentPhase() != Updates::Phase::Verifying &&
            updater.CurrentPhase() != Updates::Phase::Preparing && updater.CurrentPhase() != Updates::Phase::Requested);
        PollNetwork(now);
        ExpireNotices(now);
        UpdateControllers(now);
        ReadPad(now);
        ReadBattery(now);
        if (window_closed || QuitRequested()) return std::nullopt;
        if (actions && canvas->DismissIntro()) { actions = 0; pressed_tab.reset(); }
        // Capture is modal: nothing from the header, library or portal can consume it.
        if(game_options.ps2_wizard.Active()||configuration.engines.ps2_wizard.Active()){
            actions=0;pressed_tab.reset();requested_game_option.reset();requested_manager_tab.reset();
            if(game_options.ps2_wizard.Active()){
                if(game_options.game<scan.entries.size())HandleGameOptions(now);
                else game_options={};
            }else HandleConfigurationPage();
            if(resize){canvas.reset();canvas=std::make_unique<LibraryCanvas>(core_window,width,height);resize=false;dirty=true;}
            if(dirty||canvas->Animating())Draw();
            else std::this_thread::sleep_for(std::chrono::milliseconds{8});
            continue;
        }
        if(global_ps2_card_task.valid()){
            actions=0;pressed_tab.reset();
            if(global_ps2_card_task.wait_for(std::chrono::milliseconds{0})==std::future_status::ready){
                bool ok=false;try{ok=global_ps2_card_task.get();}catch(...){}
                auto& e=configuration.engines;e.card_busy=false;
                if(global_ps2_save_result){
                    auto result=std::move(global_ps2_save_result);
                    const auto tag=I18n::CurrentUiLanguage().tag;
                    const bool pt=tag.starts_with(L"pt"),es=tag.starts_with(L"es");
                    if(result->copy_attempt){
                        if(ok&&result->copied){
                            const auto it=std::find_if(e.managed_saves.begin(),e.managed_saves.end(),[&](const auto& x){return x.id==e.confirm_save;});
                            e.row=it==e.managed_saves.end()?0:static_cast<std::size_t>(it-e.managed_saves.begin());
                            e.pane=EngineSettingsPane::Ps2ManageSaves;e.confirm_save.clear();e.copy_cards.clear();
                            configuration.notice=pt?L"Save copiado · backup criado":es?L"Partida copiada · copia creada":L"Save copied · backup created";
                        }else if(result->error=="ps2_save_exists")configuration.notice=pt?L"Este save já existe no destino.":es?L"La partida ya existe en destino.":L"Save already exists on destination.";
                        else if(result->error=="ps2_card_full")configuration.notice=pt?L"Memory card sem espaço.":es?L"Tarjeta sin espacio.":L"Memory card is full.";
                        else if(result->error=="ps2_card_changed"){
                            e.pane=EngineSettingsPane::Ps2ManageCards;e.row=0;e.confirm_save.clear();e.managed_saves.clear();e.card_revision.clear();
                            configuration.notice=pt?L"O cartão mudou. Abra novamente.":es?L"La tarjeta cambió. Vuelve a abrirla.":L"Card changed. Reopen it.";
                        }else configuration.notice=Tr(T::SystemSaveFailed);
                    }else if(ok){
                        e.managed_saves=std::move(result->saves);e.card_revision=std::move(result->revision);
                        e.pane=EngineSettingsPane::Ps2ManageSaves;e.row=0;e.confirm_save.clear();
                        configuration.notice=result->deleted?(pt?L"Save excluído · backup criado":es?L"Partida eliminada · copia creada":L"Save deleted · backup created"):L"";
                    }else{
                        e.managed_saves.clear();e.card_revision.clear();e.confirm_save.clear();
                        e.pane=EngineSettingsPane::Ps2ManageCards;e.row=0;
                        if(result->deleted)configuration.notice=pt?L"Save excluído. Reabra o cartão.":es?L"Partida eliminada. Abre la tarjeta.":L"Save deleted. Reopen the card.";
                        else if(result->error=="ps2_card_changed")configuration.notice=pt?L"O cartão mudou. Abra novamente.":es?L"La tarjeta cambió. Vuelve a abrirla.":L"Card changed. Reopen it.";
                        else configuration.notice=Tr(T::SystemSaveFailed);
                    }
                }else{
                    try{e.card_files=Ps2LocalFiles(false);e.backup_card=0;}catch(...){}
                    configuration.notice=Tr(ok?T::SettingsSaved:T::SystemSaveFailed);
                }
                dirty=true;
            }
            // Draw the busy state, but do not dispatch navigation, launch or file operations.
            if(dirty||canvas->Animating())Draw();
            else std::this_thread::sleep_for(std::chrono::milliseconds{8});
            continue;
        }
        if (app_mode) {
            if (actions & Quit) return std::nullopt;
            actions = 0;
        }
        if (actions && system_page.updated) { system_page.updated = false; dirty = true; }
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        PollProfileLibrary(now);
        if(HandleAchievementTransfer()||HandleProfileNavigation()){
            if(resize){canvas.reset();canvas=std::make_unique<LibraryCanvas>(core_window,width,height);resize=false;dirty=true;}
            if(dirty||canvas->Animating())Draw();
            else std::this_thread::sleep_for(std::chrono::milliseconds{8});
            continue;
        }
#endif
        HandleImportConfirm();
        HandleNetworkScreen();
        if (finish_name_editor) {
            if (system_page.editor_purpose == EditorPurpose::UserName)
                ApplySystemEffect(FinishNameEditor(system_page, *finish_name_editor), now);
            else if (system_page.editor_purpose == EditorPurpose::LibrarySearch)
                FinishLibrarySearch(*finish_name_editor);
            else if (system_page.editor_purpose == EditorPurpose::GameName)
                FinishGameName(*finish_name_editor);
            else if (system_page.editor_purpose == EditorPurpose::RaUser || system_page.editor_purpose == EditorPurpose::RaPassword)
                FinishRaEditor(*finish_name_editor, now);
            else
                FinishOnlineEditor(*finish_name_editor, now);
            finish_name_editor.reset();
            dirty = true;
        }
        HandlePicker();
        HandleDriveSaves(now);
        HandleDriveQuestion();
        HandleConsoleQuestion();
        PollCoverPicker(now);
        PollRetroAchievements(now);
        // A name or a cover changed in the Portal: the games read theirs again.
        if (const auto changes = Overrides::Changes.load(); changes != override_changes) {
            override_changes = changes;
            ReloadMetadata();
            if (canvas) canvas->InvalidateCovers();
        }
        HandleMenuHint();
        if (HandleQuitQuestion()) return launch;
        if (HandleMissingContent()) return launch;
        if (PollValidation()) return launch;
        PollSetup();
        PollImport();
        if(configuration.first_use.open){
            // Portal and its import confirmation remain usable during onboarding.
            if(!configuration.network_screen&&!configuration.confirm_import&&!configuration.busy)
                HandleFirstUse();
            else actions=0;
            pressed_tab.reset();requested_game_option.reset();requested_manager_tab.reset();
            FinishScan();
            if(resize){canvas.reset();canvas=std::make_unique<LibraryCanvas>(core_window,width,height);resize=false;dirty=true;}
            if(dirty||canvas->Animating())Draw();
            else std::this_thread::sleep_for(std::chrono::milliseconds{8});
            continue;
        }
        // Windows can replace us after accepting a deployment. Do not launch a game or
        // begin another storage operation while the old process is waiting to close.
        if (updater.CurrentPhase() == Updates::Phase::Preparing || updater.CurrentPhase() == Updates::Phase::Requested) {
            actions = 0;
            pressed_tab.reset();
        }
        HandleUpdatesPage();
        HandleUpdateNotice();
        // Leaving the update page to use another feature pauses network work before dispatching it.
        if (!system_page.updates_open && actions &&
            (updater.CurrentPhase() == Updates::Phase::Downloading || updater.CurrentPhase() == Updates::Phase::Verifying)) updater.Pause();
        PollOnline();
        PollDsu();
        const bool top_level = !settings && !system_page.open && !graphics_page.open && !configuration.files && !configuration.busy &&
                               !picker && !validation.valid() && !game_options.open && !missing_content && !drive_question->open && !console_question.open &&
                               !console_rename.valid() && !menu_hint;
        if(!HandleHeaderNavigation(now)){
        HandlePressedTab(top_level);
        HandleTabBumpers(top_level);
        if (HandleSystemPage(now)) return launch;
        HandleGraphicsPage(now);
        HandleOnlinePage(now);
        const bool on_game = tab == LibraryTab::Home ||
                             (tab == LibraryTab::Library && !filter_focus && shelf_focus < shelf.size());
        OpenGameOptions(on_game);
        if (game_options.open) {
            // A rescan may have replaced the list under the page.
            if (!content_session && game_options.game >= scan.entries.size()) {
                // Never draw an invalid game index while a storage task completes.
                if (ps2_storage_task.valid()) {
                    HandleGameOptions(now);
                    if (ps2_storage_task.valid()) {
                        std::this_thread::sleep_for(std::chrono::milliseconds{8});
                        continue;
                    }
                }
                game_options = {};
                x360_content.reset();
                cheat_session.reset();
                mod_session.reset();
                actions = 0; dirty = true;
                continue;
            }
            HandleGameOptions(now);
        }
        if (!game_options.open) x360_content.reset();
        if (!game_options.open && !content_session) {
            mod_session.reset(); cheat_session.reset(); requested_manager_tab.reset();
        }
        if (HandleQuit()) return launch;
        HandlePageShortcuts();
        HandleConfigurationPage();
        if (!settings) panel.notice.clear();
        if (!panel.keyboard.open) panel.keyboard.notice.clear();
        if (!panel.pad_map.open) panel.pad_map.notice.clear();
        // Keep the selected game stable during an asynchronous storage action.
        if (!ps2_storage_task.valid()) FinishScan();
        AutoPick();
        StartValidation(on_game || nextendo_launch);
        nextendo_launch = false;
        if (settings) HandleControllerPanel();
        else HandleNavigation();
        HandlePin(on_game);
        } else {FinishScan();}
        SaveControllerChoices(now);
        if (actions & Refresh && !loading && !picker && !validation.valid()) StartScan();
        MergeMetadata();
        ScheduleMetadata();
        actions = 0;
        if (resize) {
            canvas.reset();
            canvas = std::make_unique<LibraryCanvas>(core_window, width, height);
            resize = false;
            dirty = true;
        }
        const bool draw = dirty || canvas->Animating();
        if (draw) Draw();
        // A drawn frame already waited for the display in Present(1); sleeping after it too made
        // every press answer a frame late. Idle, poll the pad every half frame.
        if (!draw) std::this_thread::sleep_for(std::chrono::milliseconds{8});
    }
}

} // namespace Jadyx
