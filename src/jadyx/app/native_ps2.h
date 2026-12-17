// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/app/ps2_pause_menu.h"
#include "jadyx/app/ps2_pause_navigation.h"
#include "jadyx/game/game_menu_surface.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <future>
#include <optional>
#include <string>
#include <vector>
#include <windows.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Pickers.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.Gaming.Input.h>
#include "jadyx/app/boot_session.h"
#include "jadyx/app/menu_shortcut_hold.h"
#include "jadyx/app/boot_diag.h"
#include "jadyx/app/ps2_embedded_core_v2.h"
#include "jadyx/app/ps2_achievement_runtime.h"
#ifdef ARARA_ACHIEVEMENTS_ENABLED
#include "jadyx/achievements/achievement_runtime.h"
#endif
#include "jadyx/i18n/localization.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/ps2_profile_storage.h"
#include "jadyx/library/ps2_live_graphics.h"
#include "jadyx/library/ps2_pad_inputs.h"
#include "jadyx/library/play_history.h"
#include "jadyx/library/uwp_library_metadata.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/uwp_rom_storage.h"

namespace Jadyx {
inline constexpr int NativePs2Unavailable = 10001;
inline constexpr int NativePs2ReleaseFailed = 10003;

// Opt-in local package only. A marker is not a runtime proof: the actual ABI
// is checked on launch. Never load DLLs from user-writable game folders.
inline bool NativePs2Staged() {
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        return std::filesystem::is_regular_file(root / L"PS2-Native-Dependencies.json") &&
               std::filesystem::is_regular_file(root / L"uaibrain_ps2_embedded.dll");
    } catch (...) { return false; }
}

inline bool NativePs2Candidate(std::string_view path) {
    return ClassifyMediaPath(path) == MediaKind::PS2Disc;
}

// Runs on the owning CoreWindow UI thread. PCSX2 starts its own CPU thread;
// the Jadyx dispatcher remains responsive. No XAML app or second package.
inline int RunNativePs2(const winrt::Windows::UI::Core::CoreWindow& window,
                        const BootSurface& surface, const std::string& path) {
    if (!NativePs2Staged() || !NativePs2Candidate(path)) return NativePs2Unavailable;
    // Resolve only the existing authorized game-folder token, not arbitrary USB paths.
    // The physical path is transient; history and focus continue using the logical path.
    using namespace winrt::Windows::UI::Core;
    bool window_closed = false;
    bool focused = true;
    bool input_focus_lost = false;
    CoreWindow::Closed_revoker closed;
    CoreWindow::Activated_revoker activation;
    std::wstring native_game;
    try {
        closed = window.Closed(winrt::auto_revoke, [&](auto&&, auto&&) { window_closed = true; });
        activation = window.Activated(winrt::auto_revoke, [&](auto&&, const WindowActivatedEventArgs& args) {
            focused = args.WindowActivationState() != CoreWindowActivationState::Deactivated;
            if (!focused) input_focus_lost = true;
        });
        if (IsStoragePath(path)) {
            auto task = std::async(std::launch::async, [path] { return ResolveDirectExternalGame(path); });
            while (task.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
                window.Dispatcher().ProcessEvents(winrt::Windows::UI::Core::CoreProcessEventsOption::ProcessAllIfPresent);
                ::Sleep(16);
            }
            native_game = task.get();
            if (window_closed) return 0;
            if (native_game.empty()) { WriteDiag("PS2: authorized media has no direct FromApp access"); return 16; }
        } else {
            native_game = winrt::to_hstring(path).c_str();
        }
    } catch (...) { WriteDiag("PS2: media resolution failed"); return 16; }
    // Keep the module loaded for the process lifetime: WinRT callbacks may
    // still have code addresses in it even after the VM/CPU thread is joined.
    static HMODULE module = LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll", 0);
    if (!module) { WriteDiag("PS2: LoadPackagedLibrary failed"); return NativePs2Unavailable; }
    using GetApi = const UaiBrainPs2CoreApiV2* (*)();
    using Status = int (*)();
    const auto get_api = reinterpret_cast<GetApi>(GetProcAddress(module, "uaibrain_ps2_core_api_v2"));
    const auto state = reinterpret_cast<Status>(GetProcAddress(module, "uaibrain_ps2_core_session_state_v2"));
    const auto release = reinterpret_cast<Status>(GetProcAddress(module, "uaibrain_ps2_core_release_v2"));
    if (!get_api || !state || !release) { WriteDiag("PS2: ABI export missing"); return NativePs2Unavailable; }
    using MenuSubmit = int (*)(int, int);
    const auto menu_submit = reinterpret_cast<MenuSubmit>(GetProcAddress(module, "uaibrain_ps2_core_menu_submit_v2"));
    const auto menu_result = reinterpret_cast<Status>(GetProcAddress(module, "uaibrain_ps2_core_menu_result_v2"));
    const auto menu_adjusted_value = reinterpret_cast<Status>(GetProcAddress(module, "uaibrain_ps2_core_menu_adjusted_value_v2"));
    const auto menu_paused = reinterpret_cast<Status>(GetProcAddress(module, "uaibrain_ps2_core_menu_paused_v2"));
    using MenuDisc = int (*)(const wchar_t*);
    const auto menu_disc = reinterpret_cast<MenuDisc>(GetProcAddress(module, "uaibrain_ps2_core_menu_disc_v2"));
    using MenuExitSave = int (*)(int);
    const auto menu_exit_save = reinterpret_cast<MenuExitSave>(GetProcAddress(module, "uaibrain_ps2_core_menu_exit_save_v2"));
    const auto menu_image = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_image_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_image_v1"));
    const auto menu_present = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_present_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_present_v1"));
    const auto menu_values = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_values_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_values_v1"));
    const auto menu_details = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_details_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_details_v1"));
    const auto menu_frame = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_frame_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_frame_v1"));
    const auto menu_state = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_state_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_state_v1"));
    const auto menu_bind_pad = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_bind_pad_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_bind_pad_v1"));
    const auto menu_error = reinterpret_cast<decltype(&uaibrain_ps2_core_menu_error_v1)>(GetProcAddress(module, "uaibrain_ps2_core_menu_error_v1"));
    const bool menu_available = menu_image && menu_present && menu_values && menu_details && menu_frame && menu_state && menu_error && menu_bind_pad && menu_submit && menu_result && menu_adjusted_value && menu_paused && menu_disc && menu_exit_save;
    if (!menu_available) {
        WriteDiag("PS2: required native in-game menu exports missing");
        return NativePs2Unavailable;
    }
    constexpr const char* library_exports[]{
        "uaibrain_ps2_core_create_hdd_v2","uaibrain_ps2_core_create_card_v2",
        "uaibrain_ps2_core_backup_card_v2","uaibrain_ps2_core_audio_options_v2",
        "uaibrain_ps2_core_usb_subtypes_v2","uaibrain_ps2_core_usb_options_v2",
        "uaibrain_ps2_core_usb_binding_v2","uaibrain_ps2_core_bind_achievement_memory_v1"};
    for(const auto* symbol:library_exports) {
        if(!GetProcAddress(module,symbol)) {
            WriteDiag(std::string("PS2: required library export missing: ")+symbol);
            return NativePs2Unavailable;
        }
    }
    const auto api = get_api();
    if (!api || api->abi_version != UAIBRAIN_PS2_CORE_ABI_V2 ||
        api->struct_size < sizeof(UaiBrainPs2CoreApiV2) || !api->attach_xaml_surface ||
        !api->is_ready || !api->boot_disc || !api->poll_ui || !api->request_exit) {
        WriteDiag("PS2: ABI v2 table invalid");
        return NativePs2Unavailable;
    }
    using BindAchievements = decltype(&uaibrain_ps2_core_bind_achievement_memory_v1);
    const auto bind_achievements = reinterpret_cast<BindAchievements>(GetProcAddress(module,"uaibrain_ps2_core_bind_achievement_memory_v1"));
    std::shared_ptr<Ps2AchievementLease> achievement_lease;
    std::optional<Ps2AchievementPhase> achievement_phase;
    const auto post_achievement=[&](Ps2AchievementPhase phase){
        if(achievement_lease && achievement_phase!=phase){
            achievement_phase=phase;achievement_lease->Post(phase);
        }
    };
    bool attached = false;
    bool boot_accepted = false;
    int result = 2;
    // Publish a complete effective snapshot before attach initializes the core.
    // Failed publication must not boot using a stale profile.
    struct SessionSettingsCleanup {
        std::filesystem::path file;
        ~SessionSettingsCleanup() { if (!file.empty()) { std::error_code ignored; std::filesystem::remove(file, ignored); } }
    } session_settings;
    bool resume = false;
    int resume_from = 0; // 1 the state saved on exit, 2 the automatic one.
    // The disc's serial names the game in the profile's history. Read before the core starts.
    std::string serial;
    try {
        auto task = std::async(std::launch::async, [&] { return ReadPs2DiscSerial(native_game); });
        while (task.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
            window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
            ::Sleep(4);
        }
        serial = task.get();
    } catch (...) { WriteDiag("PS2: disc serial unavailable"); }
    const std::wstring serial_text = Utf8ToUtf16(serial);
    try {
        session_settings.file = Ps2SessionSettingsPath();
        if (!PreparePs2SessionSettings(path, resume)) { WriteDiag("PS2: failed to publish session settings"); return 2; }
        resume_from = TakePs2ResumeMark(path);
        if (resume_from) WriteDiag(resume_from == 2 ? "PS2: going back to the automatic state" : "PS2: going back to the state saved on exit");
        else if (resume) resume_from = 1;
    } catch (...) { WriteDiag("PS2: session settings exception"); return 2; }
    try {
        const auto local = winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path();
        if (window_closed) return 0;
        attached = api->attach_xaml_surface(surface.core_window, surface.width, surface.height) != 0;
        if (!attached && !window_closed) WriteDiag("PS2: attach_xaml_surface failed");
        int boot_result = -1;
        if (!window_closed && attached) {
            // A started native thread is not necessarily an initialized CPU.
            // Keep dispatching the shared UI while native initialization completes.
            const auto ready_deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
            while(!window_closed && !api->is_ready() && state()!=3 &&
                  std::chrono::steady_clock::now()<ready_deadline) {
                window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                api->poll_ui();
                ::Sleep(16);
            }
            if(window_closed) {
                result=0;
            } else if (!api->is_ready()) {
                WriteDiag("PS2: native CPU initialization failed or timed out");
            } else {
                // Acquire only a previously prepared worker-owned lease. Missing
                // catalog/rules never prevents playing a PS2 game.
                try {
                    auto preparation=std::async(std::launch::async,[path]{
#ifdef ARARA_ACHIEVEMENTS_ENABLED
                        (void)AchievementView::GetRuntime();
#endif
                        return AcquirePs2AchievementLease(path);
                    });
                    while(preparation.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready){
                        // Keep the owning window responsive while the universal Store prepares.
                        try{window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);api->poll_ui();}
                        catch(...){window_closed=true;}
                        ::Sleep(16);
                    }
                    achievement_lease=preparation.get();
                    if(window_closed){
                        post_achievement(Ps2AchievementPhase::released);
                        achievement_lease.reset();
                    }
                    if(achievement_lease){
                        const auto& a=*achievement_lease;
                        if(!a.Valid()||!bind_achievements||!bind_achievements(a.hash.c_str(),a.crc,
                            a.addresses.data(),a.widths.data(),static_cast<uint32_t>(a.addresses.size()),a.sink,a.context.get())){
                            post_achievement(Ps2AchievementPhase::released);
                            achievement_lease.reset();
                            WriteDiag("PS2: local achievements unavailable for this session");
                        }else post_achievement(Ps2AchievementPhase::paused);
                    }
                }catch(...){
                    post_achievement(Ps2AchievementPhase::released);achievement_lease.reset();
                    WriteDiag("PS2: local achievement preparation failed");
                }
                if(!window_closed) boot_result = static_cast<int>(api->boot_disc(native_game.c_str(), local.c_str(), resume_from));
                if (boot_result != UAIBRAIN_PS2_V2_BOOT_ACCEPTED)
                    WriteDiag("PS2: boot_disc rejected, code " + std::to_string(boot_result));
            }
        }
        boot_accepted = boot_result == UAIBRAIN_PS2_V2_BOOT_ACCEPTED;
        if (boot_accepted) {
            using namespace winrt::Windows::UI::Core;
            using namespace winrt::Windows::Gaming::Input;
            using Clock = std::chrono::steady_clock;
            constexpr auto startup_limit = std::chrono::minutes(2);
            constexpr auto shutdown_limit = std::chrono::minutes(1);
            const auto startup_deadline = Clock::now() + startup_limit;
            auto shutdown_deadline = Clock::time_point::max();
            bool saw_active = false;
            std::optional<PlaySession> play;
            bool exit_requested = false;
            bool user_exit_requested = false;
            bool exit_with_state = false;
            // A state of its own, so that closing the app or a failure costs little: when the menu opens, when
            // the player leaves to the console's home and, if it costs no frame, every few minutes.
            constexpr auto auto_save_every = std::chrono::minutes(3);
            auto auto_save_at = Clock::time_point::max();
            bool auto_save_quiet = false; ///< The command in flight is one of those: the menu says nothing.
            bool was_away = false;
            bool open_auto_save = false;
            auto menu_fading_until = Clock::time_point::min();
            int last_state = -1;
            // Require a release from the same connected pad, while focused.
            struct PadState {
                Gamepad pad;
                GamepadButtons previous;
                bool armed;
                std::chrono::steady_clock::time_point since{};
            };
            std::vector<PadState> pads_seen;
            Gamepad menu_owner{nullptr};
            bool menu_open = false;
            bool quick_settings = false;
            unsigned quick_bank=0;
            Ps2LiveGraphicsChanges live_graphics;
            // The command IDs remain stable across the ABI. Only their presentation changes.
            constexpr auto& pause_groups=Ps2Pause::Categories;
            constexpr auto& pause_lengths=Ps2Pause::Lengths;
            unsigned pause_category=0;
            bool info_page=false;
            unsigned info_offset=0;
            bool confirm = false;
            bool resume_after_release = false;
            using DiscPickerOperation = winrt::Windows::Foundation::IAsyncOperation<winrt::Windows::Storage::StorageFile>;
            DiscPickerOperation disc_picker{nullptr};
            int pending = 0, selected = 0, notice = 0;
            // Save states, chosen by their picture.
            bool picking = false, pick_empty = false;
            unsigned pick_list = 0, pick_row = 0;
            std::array<Ps2Pause::SavedState, 22> states;
            std::wstring failure; // The engine's words for the last command that failed.
            // The same screen as every other in-game menu of the app: drawn here, shown by the engine.
            std::optional<GameMenuSurface> menu_surface;
            std::vector<std::wstring> menu_info;
            const auto session_start = Clock::now();
            std::wstring session_text;
            const auto read_backdrop = [&]() {
                MenuPicture frame;
                if (!menu_surface || menu_frame(&frame.width, &frame.height, nullptr, 0) != 1 || !frame.width || !frame.height) return;
                frame.rgba.resize(std::size_t{frame.width} * frame.height * 4);
                if (menu_frame(&frame.width, &frame.height, frame.rgba.data(), static_cast<uint32_t>(frame.rgba.size())) != 1 || !frame.Valid()) return;
                D3D12::MenuImage picture{frame.width, frame.height, {}};
                picture.pixels = std::move(frame.rgba);
                menu_surface->SetBackdrop(picture);
            };
            const auto read_states = [&]() {
                for (uint32_t i = 0; i < states.size(); ++i) {
                    auto& state = states[i];
                    state = {};
                    int64_t modified = 0;
                    auto& picture = state.picture;
                    if (menu_state(i, &modified, &picture.width, &picture.height, nullptr, 0) != 1) continue;
                    state.used = true;
                    state.when = Ps2Pause::StateTime(modified);
                    picture.rgba.resize(std::size_t{picture.width} * picture.height * 4);
                    if (picture.rgba.empty() || menu_state(i, &modified, &picture.width, &picture.height, picture.rgba.data(),
                                                           static_cast<uint32_t>(picture.rgba.size())) != 1 || !picture.Valid())
                        picture = {};
                }
            };
            const auto open_surface = [&]() {
                const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - session_start).count();
                wchar_t clock[24]{};
                std::swprintf(clock, std::size(clock), L"%lld:%02lld:%02lld", static_cast<long long>(seconds / 3600),
                              static_cast<long long>(seconds / 60 % 60), static_cast<long long>(seconds % 60));
                session_text = clock;
                std::array<char, 4096> lines{};
                menu_info.clear();
                if (menu_details(lines.data(), static_cast<uint32_t>(lines.size())) > 0) {
                    std::string_view rest{lines.data()};
                    while (!rest.empty()) {
                        const auto end = rest.find('\n');
                        menu_info.push_back(Utf8ToUtf16(std::string{rest.substr(0, end)}));
                        rest = end == std::string_view::npos ? std::string_view{} : rest.substr(end + 1);
                    }
                }
                try {
                    menu_surface.emplace();
                    read_backdrop();
                } catch (...) { menu_surface.reset(); WriteDiag("PS2: no surface for the menu"); }
            };
            // Mapping a controller over the paused game. Not one of the engine's own commands.
            constexpr int BindPad = 1000;
            Ps2BindingWizard mapping;
            std::vector<Gamepad> mapping_pads; // Held, so that a controller keeps its number while mapping.
            const auto refresh_menu = [&]() {
                if (!menu_open || !menu_surface) {
                    if (!menu_open) {
                        (void)menu_image(nullptr, 0, 0);
                        menu_surface.reset();
                        states = {};
                    }
                    return;
                }
                // Stretched by the engine on a larger screen.
                uint32_t width = std::max(surface.width, 1u), height = std::max(surface.height, 1u);
                if (height > 1080) {
                    width = std::max(1u, static_cast<uint32_t>(uint64_t{width} * 1080 / height));
                    height = 1080;
                }
                try {
                    const std::wstring title = menu_info.empty() ? Utf8ToUtf16(serial) : menu_info.front();
                    GameMenuScene scene{title, menu_info.empty() ? std::wstring_view{} : std::wstring_view{serial_text}, session_text, L"", false, false};
                    scene.engine = L"PlayStation 2";
                    D3D12::MenuImage image;
                    if (mapping.Active() && pending != BindPad) {
                        image = menu_surface->DrawEngineMapping(Ps2Pause::BuildMapping(mapping), scene, {width, height});
                    } else {
                        std::array<int, 48> values{};
                        const int count = menu_values(values.data(), static_cast<uint32_t>(values.size()));
                        Ps2Pause::Model model;
                        model.category = pause_category; model.selected = selected;
                        model.quick = quick_settings; model.bank = quick_bank;
                        model.info = info_page; model.info_offset = info_offset;
                        model.picking = picking; model.list = pick_list; model.row = pick_row;
                        model.confirm = confirm; model.empty = pick_empty;
                        model.notice = notice; model.reason = failure;
                        model.values = std::span<const int>{values}.first(static_cast<std::size_t>(std::clamp(count, 0, 48)));
                        model.details = menu_info; model.states = states;
                        image = menu_surface->DrawEngineMenu(Ps2Pause::BuildPage(model), scene, {width, height});
                    }
                    if (!image.width || !image.height || image.pixels.size() != std::size_t{image.width} * image.height * 4 ||
                        menu_image(image.pixels.data(), image.width, image.height) != 1)
                        WriteDiag("PS2: the menu was not shown");
                } catch (...) { WriteDiag("PS2: the menu was not drawn"); }
            };
            // Each change is kept for this game as the engine confirms it: 6 saved, 7 refused, 2 nothing to keep.
            const auto keep_changes = [&]() -> int {
                if(live_graphics.Empty())return 2;
                try{
                    const auto profile=Ps2GameSettingsPath(path);
                    const auto bytes=ReadWholeFile(profile);
                    std::error_code ec;
                    const bool exists=std::filesystem::exists(profile,ec);
                    if(ec||(exists&&!bytes)||(bytes&&bytes->size()>2u*1024u*1024u))return 7;
                    const auto updated=live_graphics.Update(bytes.value_or(""));
                    if(!updated||!WriteFileAtomically(profile,*updated))return 7;
                    live_graphics.Clear();
                    return 6;
                }catch(...){return 7;}
            };
            // The engine already plays with it; this is for the next time the game opens.
            const auto keep_mapping = [&]() -> int {
                try {
                    const auto profile = Ps2GameSettingsPath(path);
                    const auto bytes = ReadWholeFile(profile);
                    std::error_code ec;
                    const bool exists = std::filesystem::exists(profile, ec);
                    if (ec || (exists && !bytes)) return 7;
                    return WriteFileAtomically(profile, UpdatePs2PadBindings(bytes.value_or(""), mapping.port, mapping.inputs)) ? 6 : 7;
                } catch (...) { return 7; }
            };
            const auto submit = [&](int command, int argument = 0) {
                confirm = false;
                failure.clear();
                if (menu_submit(command, argument)) {
                    pending = command;
                    notice = command == UAIBRAIN_PS2_MENU_PAUSE ? 5 : 1;
                } else {
                    notice = 3;
                    if (command == UAIBRAIN_PS2_MENU_PAUSE && menu_paused() != 1) menu_open = false;
                }
                refresh_menu();
            };
            const auto auto_save = [&](bool only_if_cheap) {
                if (pending || exit_requested || !menu_available) return false;
                auto_save_at = Clock::now() + auto_save_every;
                if (!menu_submit(UAIBRAIN_PS2_MENU_AUTO_SAVE, only_if_cheap ? 1 : 0)) return false;
                pending = UAIBRAIN_PS2_MENU_AUTO_SAVE;
                auto_save_quiet = true;
                return true;
            };
            const auto request_resume = [&]() {
                confirm = false;
                resume_after_release = true;
                notice = 1;
                refresh_menu();
            };
            const auto pick_disc = [&]() {
                confirm = false;
                try {
                    winrt::Windows::Storage::Pickers::FileOpenPicker picker;
                    picker.SuggestedStartLocation(winrt::Windows::Storage::Pickers::PickerLocationId::ComputerFolder);
                    for (const auto* ext : {L".iso", L".chd", L".bin", L".img", L".mdf", L".gz", L".cso", L".zso"})
                        picker.FileTypeFilter().Append(ext);
                    disc_picker = picker.PickSingleFileAsync();
                    notice = 1;
                } catch (...) { notice = 3; WriteDiag("PS2: disc picker unavailable"); }
                refresh_menu();
            };
            const auto chord = GamepadButtons::Menu | GamepadButtons::View;
            auto dispatcher = window.Dispatcher();
            for (;;) {
                dispatcher.ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                api->poll_ui();
                const int current = state();
                if (current != last_state) {
                    WriteDiag("PS2: session state " + std::to_string(last_state) + " -> " +
                              std::to_string(current));
                    last_state = current;
                }
                const bool playing = current == 2 && !exit_requested && menu_paused() != 1;
                if(current==2 && !exit_requested)
                    post_achievement(playing?Ps2AchievementPhase::running:Ps2AchievementPhase::paused);
                else if(current==0||current==3||current==4)
                    post_achievement(Ps2AchievementPhase::stopping);
                if (current == 3) {
                    // A failed bridge or dead CPU is not a successful save-and-exit.
                    WriteDiag("PS2: native session failed");
                    result=2;
                    break;
                }
                if (current == 0) {
                    if (!window_closed && (saw_active || (exit_requested && user_exit_requested)))
                        result = RETURN_TO_LIBRARY;
                    break;
                }
                if (current == 4) {
                    result = window_closed ? 0 : ((saw_active || user_exit_requested) ? RETURN_TO_LIBRARY : 2);
                    break;
                }
                if (current == 2 && !saw_active) {
                    saw_active = true;
                    auto_save_at = Clock::now() + auto_save_every;
                    WriteDiag("PS2: VM initialized (not a first-frame claim)");
                    // No program id: a foreign title never enters Eden's playtime.bin.
                    try {
                        PlayLaunch launch{path};
                        launch.serial = serial;
                        play.emplace(std::move(launch));
                    } catch (...) { WriteDiag("PS2: play history unavailable"); }
                }
                if (play) play->Tick(playing);
                bool exit_chord = false;
                if (disc_picker && disc_picker.Status() != winrt::Windows::Foundation::AsyncStatus::Started) {
                    try {
                        const auto file = disc_picker.GetResults();
                        if (file && !window_closed && !exit_requested) {
                            const auto selected_path = file.Path();
                            if (!selected_path.empty() && menu_disc(selected_path.c_str())) {
                                pending = UAIBRAIN_PS2_MENU_CHANGE_DISC;
                                notice = 1;
                            } else {
                                notice = 3;
                                WriteDiag("PS2: selected disc is not directly accessible or supported");
                            }
                        } else notice = 0;
                    } catch (...) { notice = 3; WriteDiag("PS2: disc selection failed"); }
                    disc_picker = nullptr;
                    pads_seen.clear();
                    refresh_menu();
                }
                if (menu_available && pending) {
                    const int outcome = menu_result();
                    if (outcome != UAIBRAIN_PS2_MENU_PENDING) {
                        const int finished = pending;
                        pending = 0;
                        if (std::exchange(auto_save_quiet, false)) {
                            const bool saved = outcome == UAIBRAIN_PS2_MENU_SUCCEEDED;
                            std::array<char, 256> reason{};
                            if (!saved) (void)menu_error(reason.data(), static_cast<uint32_t>(reason.size()));
                            const std::string why{reason.data()};
                            if (saved || why != "skipped") WriteDiag(saved ? "PS2: automatic state saved" : "PS2: no automatic state: " + why);
                            // Away from the game: if the console closes the app now, this is where it goes on.
                            if (saved && was_away && !exit_requested) {
                                try { (void)WriteFileAtomically(Ps2ResumeMarkPath(path), "2"); } catch (...) {}
                            }
                            continue;
                        }
                        const bool success = outcome == UAIBRAIN_PS2_MENU_SUCCEEDED;
                        notice = success ? 2 : 3;
                        if (finished == UAIBRAIN_PS2_MENU_SAVE_SLOT || finished == UAIBRAIN_PS2_MENU_LOAD_SLOT ||
                            finished == UAIBRAIN_PS2_MENU_LOAD_BACKUP || finished == UAIBRAIN_PS2_MENU_LIST_STATES) {
                            std::array<char, 512> reason{};
                            if (!success) (void)menu_error(reason.data(), static_cast<uint32_t>(reason.size()));
                            failure = Utf8ToUtf16(std::string{reason.data()});
                            WriteDiag("PS2: state command " + std::to_string(finished) +
                                      (success ? std::string(" done") : " failed: " + std::string(reason.data())));
                            if (finished == UAIBRAIN_PS2_MENU_LIST_STATES || finished == UAIBRAIN_PS2_MENU_SAVE_SLOT) read_states();
                            if (finished == UAIBRAIN_PS2_MENU_LIST_STATES) {
                                picking = success && menu_open;
                                if (success) notice = 0;
                            } else if (success && finished != UAIBRAIN_PS2_MENU_SAVE_SLOT) {
                                // Loaded: straight back to the game, once the buttons are released.
                                picking = false;
                                resume_after_release = true;
                            }
                        }
                        if(success&&finished==UAIBRAIN_PS2_MENU_ADJUST_SETTING){
                            live_graphics.Record(menu_adjusted_value());
                            notice=keep_changes();
                            read_backdrop();
                        }
                        if(finished==BindPad){
                            if(success)notice=keep_mapping();
                            WriteDiag(success?"PS2: controller mapped":"PS2: controller mapping refused");
                            mapping={};
                        }
                        if (finished == UAIBRAIN_PS2_MENU_PAUSE) {
                            if (success && menu_paused() == 1) {
                                notice = 0;
                                open_surface();
                                // Nothing to show: never leave the game stopped behind an invisible menu.
                                if (!menu_surface) resume_after_release = true;
                                open_auto_save = true;
                                menu_fading_until = Clock::now() + std::chrono::milliseconds(260);
                            }
                            else if (menu_paused() != 1) menu_open = false;
                        } else if (finished == UAIBRAIN_PS2_MENU_RESUME && success && menu_paused() == 0) {
                            menu_open = false;
                        }
                        if (!menu_open) menu_owner = nullptr;
                        refresh_menu();
                        if (finished != UAIBRAIN_PS2_MENU_PAUSE && std::exchange(open_auto_save, false)) (void)auto_save(false);
                    }
                }
                if (menu_open && Clock::now() < menu_fading_until) (void)menu_present();
                // With the menu already on the screen and still.
                else if (open_auto_save && !pending && menu_open) { open_auto_save = false; (void)auto_save(false); }
                if (focused == was_away && current == 2) {
                    was_away = !focused;
                    if (was_away) (void)auto_save(false);
                    else { std::error_code ignored; std::filesystem::remove(Ps2ResumeMarkPath(path), ignored); }
                }
                if (playing && focused && Clock::now() >= auto_save_at) (void)auto_save(true);
                if (input_focus_lost || !focused) {
                    pads_seen.clear();
                    input_focus_lost = false;
                    // Once sent to the engine it is no longer ours to cancel.
                    if (mapping.Active() && pending != BindPad) { mapping = {}; refresh_menu(); }
                    if (confirm || resume_after_release) {
                        confirm = false;
                        resume_after_release = false;
                        if (menu_open && !pending && !disc_picker) { notice = 0; refresh_menu(); }
                    }
                }
                if (focused) {
                    const auto pads = Gamepad::Gamepads();
                    std::erase_if(pads_seen, [&](const auto& known) {
                        for (const auto& pad : pads) if (pad == known.pad) return false;
                        return true;
                    });
                    if (menu_owner) {
                        bool present = false;
                        for (const auto& pad : pads) if (pad == menu_owner) present = true;
                        if (!present) { menu_owner = nullptr; confirm = false; resume_after_release = false; notice = Ps2Pause::ControllerLost; refresh_menu(); }
                    }
                    // Don't resume the guest with A/B/Menu/View still pressed.
                    // Wait for a neutral owner pad; if it disconnected, another
                    // pad can acquire ownership with the menu chord.
                    if (resume_after_release && !pending && !disc_picker && menu_owner) {
                        try {
                            if (menu_owner.GetCurrentReading().Buttons == GamepadButtons::None) {
                                resume_after_release = false;
                                submit(UAIBRAIN_PS2_MENU_RESUME);
                            }
                        } catch(...) {
                            // A wireless controller may disappear between enumeration and reading.
                            // Keep the VM paused and permit another controller to take ownership.
                            menu_owner=nullptr; resume_after_release=false; confirm=false; notice=0;
                            pads_seen.clear(); refresh_menu();
                        }
                    }
                    if (mapping.Active() && pending != BindPad) {
                        std::vector<Ps2BindingWizard::PadInputs> inputs;
                        for (const auto& pad : pads) {
                            auto number = std::find(mapping_pads.begin(), mapping_pads.end(), pad) - mapping_pads.begin();
                            if (number == static_cast<std::ptrdiff_t>(mapping_pads.size())) mapping_pads.push_back(pad);
                            try {
                                inputs.push_back({std::to_wstring(number), Ps2PadInputs(pad.GetCurrentReading())});
                            } catch (...) {} // Disconnected between the listing and this read.
                        }
                        // Only what is on the screen, not the blink of the library's diagram.
                        const auto shown = std::tuple{mapping.phase, mapping.step, mapping.candidate, mapping.duplicate, mapping.ambiguous, mapping.device_id};
                        mapping.UpdateAny(inputs, Clock::now());
                        if (exit_requested || mapping.phase == Ps2BindingWizard::Phase::Cancelled) {
                            mapping = {}; notice = 0; refresh_menu();
                        } else if (mapping.phase == Ps2BindingWizard::Phase::Complete) {
                            std::array<signed char, Ps2BindingCount> bound{};
                            for (std::size_t i = 0; i < bound.size(); ++i) bound[i] = static_cast<signed char>(mapping.inputs[i]);
                            if (menu_bind_pad(static_cast<int>(mapping.port), bound.data(), static_cast<uint32_t>(bound.size()))) {
                                pending = BindPad; notice = 1;
                            } else { mapping = {}; notice = 3; }
                            refresh_menu();
                        } else if (shown != std::tuple{mapping.phase, mapping.step, mapping.candidate, mapping.duplicate, mapping.ambiguous, mapping.device_id})
                            refresh_menu();
                        // The menu behind starts again from what is held now, not from these presses.
                        pads_seen.clear();
                    } else for (const auto& pad : pads) {
                        GamepadButtons buttons{};
                        try { buttons=pad.GetCurrentReading().Buttons; }
                        catch(...) {
                            std::erase_if(pads_seen,[&](const auto& item){return item.pad==pad;});
                            if(pad==menu_owner) {
                                menu_owner=nullptr; resume_after_release=false; confirm=false; notice=0;
                                refresh_menu();
                            }
                            continue;
                        }
                        auto known = std::find_if(pads_seen.begin(), pads_seen.end(),
                            [&](const auto& item) { return item.pad == pad; });
                        if (known == pads_seen.end()) {
                            pads_seen.push_back({pad, buttons, (buttons & chord) != chord});
                            continue; // Never act on buttons held when focus/connection is acquired.
                        }
                        const auto previous = known->previous;
                        known->previous = buttons;
                        const bool chord_down = (buttons & chord) == chord;
                        // Once per press, after the hold every engine asks for. With the menu open it
                        // answers at once: the buttons are Arara's then.
                        const auto chord_now = std::chrono::steady_clock::now();
                        if (!chord_down) { known->armed = true; known->since = chord_now; }
                        else if ((previous & chord) != chord) known->since = chord_now;
                        const bool chord_edge = chord_down && known->armed &&
                            (menu_open || chord_now - known->since >= MenuShortcutHold);
                        if (chord_edge) known->armed = false;
                        const auto pressed = [&](GamepadButtons key) {
                            return (buttons & key) == key && (previous & key) != key;
                        };
                        if (exit_requested || disc_picker) continue;
                        if (chord_edge && !menu_open && !pending) {
                            if (!menu_available || current != 2) { exit_chord = true; continue; }
                            menu_owner = pad;
                            menu_open = true;
                            quick_settings = false;
                            quick_bank=0;
                            pause_category=0;
                            info_page=false; info_offset=0; picking=false;
                            selected = 0;
                            submit(UAIBRAIN_PS2_MENU_PAUSE);
                            continue;
                        }
                        if (!menu_open || pending || resume_after_release) continue;
                        if (!menu_owner) {
                            // The one that opened the menu turned off: whichever is used next takes it, and
                            // that first press does nothing else.
                            if ((buttons & ~previous) != GamepadButtons::None) { menu_owner = pad; notice = 0; refresh_menu(); }
                            continue;
                        }
                        if (pad != menu_owner) continue;
                        if (picking) {
                            const unsigned count = Ps2Pause::StateCount(pick_list);
                            const bool up = pressed(GamepadButtons::DPadUp), down = pressed(GamepadButtons::DPadDown);
                            const bool back = pressed(GamepadButtons::DPadLeft), ahead = pressed(GamepadButtons::DPadRight);
                            if (chord_edge) {
                                picking = false;
                                request_resume();
                            } else if (pressed(GamepadButtons::B)) {
                                if (!confirm) picking = false;
                                confirm = pick_empty = false; notice = 0;
                            } else if (up || down || back || ahead) {
                                if (up) pick_row = (pick_row + count - 1) % count;
                                else if (down) pick_row = (pick_row + 1) % count;
                                else pick_row = back ? (pick_row > 5 ? pick_row - 5 : 0) : std::min(pick_row + 5, count - 1);
                                confirm = pick_empty = false; notice = 0;
                            } else if (pressed(GamepadButtons::A)) {
                                const bool used = states[Ps2Pause::StateNumber(pick_list, pick_row)].used;
                                pick_empty = !used && pick_list != 1;
                                notice = 0;
                                if (!pick_empty && used && !confirm) confirm = true;
                                else if (!pick_empty) {
                                    const int command = pick_list == 1 ? UAIBRAIN_PS2_MENU_SAVE_SLOT :
                                        pick_list == 2 ? UAIBRAIN_PS2_MENU_LOAD_BACKUP : UAIBRAIN_PS2_MENU_LOAD_SLOT;
                                    const int wanted = Ps2Pause::StateSlot(pick_list, pick_row);
                                    // Written before: if loading ends the game, the log says which one it was.
                                    WriteDiag("PS2: state command " + std::to_string(command) + ", slot " + std::to_string(wanted));
                                    submit(command, wanted);
                                }
                            } else continue;
                            refresh_menu();
                            continue;
                        }
                        if (info_page && !chord_edge) {
                            if (pressed(GamepadButtons::B)) {
                                info_page = false; info_offset = 0; notice = 0;
                                pause_category = 0; selected = 13;
                            } else if (pressed(GamepadButtons::DPadUp)) info_offset = info_offset ? info_offset - 1 : 0;
                            else if (pressed(GamepadButtons::DPadDown))
                                info_offset = std::min(info_offset + 1, menu_info.size() > 6 ? static_cast<unsigned>(menu_info.size() - 6) : 0u);
                            else continue;
                            refresh_menu();
                            continue;
                        }
                        if (quick_settings && !chord_edge && pressed(GamepadButtons::B)) {
                            quick_settings = false; selected = Ps2Pause::SettingsRow(quick_bank); notice = 0; refresh_menu();
                            continue;
                        }
                        if (!quick_settings && pause_category && !confirm && !chord_edge && pressed(GamepadButtons::B)) {
                            selected=pause_groups[0][pause_category];
                            pause_category=0; notice=0; refresh_menu();
                            continue;
                        }
                        if (chord_edge || pressed(GamepadButtons::B)) {
                            if (confirm && !chord_edge) {
                                confirm = false;
                                notice = 0;
                                refresh_menu();
                            } else {
                                request_resume();
                            }
                            continue;
                        }
                        if (quick_settings && (pressed(GamepadButtons::LeftShoulder) || pressed(GamepadButtons::RightShoulder))) {
                            quick_bank=(quick_bank+(pressed(GamepadButtons::LeftShoulder)?2u:1u))%3u;
                            selected=1;confirm=false;notice=0;refresh_menu();
                        } else if (pressed(GamepadButtons::DPadUp) || pressed(GamepadButtons::DPadDown)) {
                            const int count = quick_settings ? Ps2Pause::BankLength(quick_bank) : pause_lengths[pause_category];
                            const int delta=pressed(GamepadButtons::DPadUp)?count-1:1;
                            if(quick_settings) selected=1+(selected-1+(pressed(GamepadButtons::DPadUp)?count-2:1))%(count-1);
                            else {
                                int index=0;
                                for(int i=0;i<count;++i) if(pause_groups[pause_category][i]==selected) index=i;
                                selected=pause_groups[pause_category][(index+delta)%count];
                            }
                            confirm = false; notice = 0; refresh_menu();
                        } else if (quick_settings && (pressed(GamepadButtons::A) || pressed(GamepadButtons::DPadLeft) || pressed(GamepadButtons::DPadRight))) {
                            submit(UAIBRAIN_PS2_MENU_ADJUST_SETTING, (static_cast<int>(quick_bank)*16+selected)*2 + (pressed(GamepadButtons::DPadLeft) ? 0 : 1));
                        } else if (pressed(GamepadButtons::A)) {
                            if (quick_settings) continue;
                            if (!pause_category && selected!=0) {
                                for(unsigned i=1;i<6;++i) if(pause_groups[0][i]==selected) {
                                    pause_category=i;selected=pause_groups[i][0];info_page=i==3;info_offset=0;break;
                                }
                                confirm=false;notice=0;refresh_menu();continue;
                            }
                            if(pause_category==2&&Ps2Pause::SettingsBank(selected)>=0){
                                quick_settings=true;quick_bank=static_cast<unsigned>(Ps2Pause::SettingsBank(selected));selected=1;notice=0;refresh_menu();continue;
                            }
                            if (selected == 0) request_resume();
                            else if (const unsigned port = Ps2Pause::MappedPort(selected)) {
                                confirm = false; notice = 0;
                                mapping_pads.clear(); mapping.Start(port, {}, Clock::now()); refresh_menu();
                                break; // Every pad belongs to the assistant now.
                            }
                            else if (selected == 7) submit(UAIBRAIN_PS2_MENU_TOGGLE_LIMITER);
                            else if (selected == 8) submit(UAIBRAIN_PS2_MENU_TOGGLE_RENDERER);
                            else if (const int list = Ps2Pause::StateList(selected); list >= 0) {
                                pick_list = static_cast<unsigned>(list); pick_row = 0; pick_empty = false;
                                submit(UAIBRAIN_PS2_MENU_LIST_STATES);
                            }
                            else if (!confirm) { confirm = true; notice = 4; refresh_menu(); }
                            else if (selected == 3) submit(UAIBRAIN_PS2_MENU_RESET);
                            else if (selected == 4) pick_disc();
                            else if (selected == 9) submit(UAIBRAIN_PS2_MENU_SWAP_CARDS);
                            else if (selected == 12) submit(UAIBRAIN_PS2_MENU_EJECT_DISC);
                            else if (selected == 5 || selected == 6) {
                                confirm = false;
                                if (menu_exit_save(selected == 5 ? 1 : 0)) { exit_chord = true; exit_with_state = selected == 5; }
                                else { notice = 3; refresh_menu(); }
                            } else { confirm=false; notice=3; refresh_menu(); }
                        }
                    }
                }
                const auto now = Clock::now();
                const bool startup_expired = !saw_active && now >= startup_deadline;
                if (!exit_requested && (window_closed || startup_expired ||
                                        exit_chord)) {
                    if (startup_expired) WriteDiag("PS2: VM startup deadline exceeded; requesting stop");
                    else WriteDiag(window_closed ? "PS2: window closed; requesting stop"
                                                 : "PS2: exit chord; requesting stop");
                    user_exit_requested = exit_chord && !startup_expired && !window_closed;
                    exit_requested = true;
                    post_achievement(Ps2AchievementPhase::stopping);
                    if (disc_picker) {
                        try { disc_picker.Cancel(); } catch (...) {}
                        disc_picker = nullptr;
                    }
                    if (mapping.Active() && pending != BindPad) { mapping = {}; refresh_menu(); }
                    if (menu_open) { menu_open = false; picking = false; refresh_menu(); }
                    shutdown_deadline = now + shutdown_limit;
                    api->request_exit();
                }
                if (exit_requested && now >= shutdown_deadline) {
                    // A pending VM still owns the window. Never return to Eden until the
                    // provider confirms release; the caller ends this host on failure.
                    WriteDiag("PS2: VM shutdown deadline exceeded");
                    break;
                }
                ::Sleep(16);
            }
            if (exit_with_state && !window_closed && result == RETURN_TO_LIBRARY) {
                try {
                    if (!WriteFileAtomically(Ps2ResumeMarkPath(path), "1")) WriteDiag("PS2: could not mark the state saved on exit");
                } catch (...) { WriteDiag("PS2: could not mark the state saved on exit"); }
            }
            if (window_closed) result = 0;
        }
    } catch (...) {
        WriteDiag("PS2: native host exception");
        result = 2;
        if (attached) {
            api->request_exit();
            // request_exit is asynchronous. A controller/picker/dispatcher failure
            // must not turn a recoverable guest stop into an immediate host abort.
            if (boot_accepted) {
                const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(1);
                while (std::chrono::steady_clock::now() < deadline) {
                    const int current = state();
                    if (current == 0 || current == 3 || current == 4) break;
                    try {
                        window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                    } catch (...) {
                        // Dispatcher errors must not skip the remaining native stop wait.
                    }
                    api->poll_ui();
                    ::Sleep(16);
                }
            }
        }
    }
    // Do not start Eden or rebuild its library swapchain while PCSX2 still
    // owns GPU/CPU resources. A failed release terminates this host session.
    post_achievement(Ps2AchievementPhase::stopping);
    WriteDiag("PS2: waiting for engine release, state " + std::to_string(state()));
    // A busy provider can reject release transiently (e.g. its lifecycle lock).
    // Keep the same owner and dispatcher alive until release is acknowledged.
    // A faulted provider is never treated as a successful return to the library.
    bool released = release() != 0;
    const auto release_deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!released && !window_closed && state() != 3 &&
           std::chrono::steady_clock::now() < release_deadline) {
        try {
            window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
            api->poll_ui();
        } catch (...) {
            WriteDiag("PS2: dispatcher failed while waiting for release");
            break;
        }
        ::Sleep(16);
        released = release() != 0;
    }
    if (!released) {
        post_achievement(Ps2AchievementPhase::faulted);
        ps2_faulted_achievement_lease=std::move(achievement_lease);
        WriteDiag("PS2: release failed; refusing another engine in this process");
        return NativePs2ReleaseFailed;
    }
    post_achievement(Ps2AchievementPhase::released);
    achievement_lease.reset();
    WriteDiag("PS2: engine released, result " + std::to_string(window_closed ? 0 : result));
    return window_closed ? 0 : result;
}
} // namespace Jadyx
