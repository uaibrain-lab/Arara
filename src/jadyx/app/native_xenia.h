// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <chrono>
#include <filesystem>
#include <future>
#include <fstream>
#include <optional>
#include <string>
#include <thread>
#include <vector>
#include <algorithm>
#include <windows.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/Windows.Graphics.Display.h>
#include "jadyx/ui/launch_splash.h"
#include "jadyx/app/boot_session.h"
#include "jadyx/app/menu_shortcut_hold.h"
#include "jadyx/app/engine_recovery.h"
#include "jadyx/app/xenia_pause_policy.h"
#include "jadyx/app/boot_diag.h"
#include "jadyx/game/game_menu.h"
#include "jadyx/game/game_menu_surface.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/play_history.h"
#include "jadyx/library/x360_player.h"
#include "jadyx/storage/utf8.h"
#ifdef ARARA_ACHIEVEMENTS_ENABLED
#include "jadyx/achievements/xenia_play.h"
#endif
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/atomic_file.h"
#include "jadyx/library/xenia_game_settings.h"
#include "jadyx/settings/uwp_system_settings.h"
#include <cmath>
#include "jadyx/storage/uwp_rom_storage.h"

namespace Jadyx {
inline constexpr int NativeXeniaUnavailable = 10001;
inline constexpr int NativeXeniaReleaseFailed = 10003;

inline bool NativeXeniaCandidate(std::string_view path) {
    const auto kind = ClassifyMediaPath(path);
    return IsXbox360Media(kind);
}

inline bool NativeXeniaStaged() {
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        return std::filesystem::is_regular_file(root / L"Xenia-Native-Dependencies.json") &&
               std::filesystem::is_regular_file(root / L"uaibrain_xenia_embedded.dll");
    } catch (...) { return false; }
}

// Owns a single foreign guest on the existing UI thread. The caller has
// already released the library and splash presenters; it may only resume
// them after release returns success. No DLL is loaded from writable storage.
inline int RunNativeXenia(const winrt::Windows::UI::Core::CoreWindow& window,
                          const BootSurface& surface, const std::string& path) {
    struct EndSplash { ~EndSplash() { ReleaseLaunchSplash(); } } end_splash; // However this ends.
    if (!NativeXeniaStaged() || !NativeXeniaCandidate(path)) return NativeXeniaUnavailable;
    using namespace winrt::Windows::UI::Core;
    using namespace winrt::Windows::Gaming::Input;
    bool closed = false;
    bool focused = true;
    bool input_focus_lost = false;
    std::wstring native_game;
    std::uint32_t title = 0; // 0: the file does not say; it plays without achievements.
    std::string game_name;
    X360::Player player;
    // Keep the close subscription alive across media resolution, boot and release.
    CoreWindow::Closed_revoker close;
    CoreWindow::Activated_revoker activation;
    try {
        close = window.Closed(winrt::auto_revoke, [&](auto&&, auto&&) { closed = true; });
        activation = window.Activated(winrt::auto_revoke, [&](auto&&, const WindowActivatedEventArgs& args) {
            focused = args.WindowActivationState() != CoreWindowActivationState::Deactivated;
            // Remember even a deactivate/reactivate pair delivered in one event pump.
            if (!focused) input_focus_lost = true;
        });
        {
            // Off this thread: the drive, the game's header and the profile's database are all slow.
            auto task = std::async(std::launch::async, [&, path]() -> std::wstring {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
                const std::wstring file{IsStoragePath(path) ? ResolveDirectExternalGame(path)
                                                            : std::wstring{winrt::to_hstring(path)}};
                if (file.empty()) return file;
                if (const auto known = X360::ReadTitle(file)) title = known->id;
                if (const auto package = X360::ReadPackage(file, X360::ContentLanguage())) game_name = package->name;
                if (game_name.empty()) {
                    game_name = Utf16ToUtf8(std::filesystem::path{file}.stem().wstring());
                    if (game_name.ends_with(".x360")) game_name.resize(game_name.size() - 5);
                }
                player = X360::CurrentPlayer();
                return file;
            });
            while (task.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
                // Once Closed is delivered, stop dispatching against the closing window.
                // The async resolver still owns its work; wait for it before leaving.
                if (closed) { task.wait(); return 0; }
                window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                ::Sleep(16);
            }
            if (closed) return 0;
            native_game = task.get();
        }
        window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
        if (closed) return 0;
        if (native_game.empty() || !std::filesystem::path(native_game).is_absolute()) return 16;
    } catch (...) { WriteDiag("Xenia: media resolution failed"); return 16; }

    // Retry a failed load on a subsequent launch; retain successful modules for callbacks.
    static HMODULE module = nullptr;
    if (!module) module = LoadPackagedLibrary(L"uaibrain_xenia_embedded.dll", 0);
    if (!module) {
        const auto error = GetLastError();
        WriteDiag("Xenia: packaged DLL unavailable; Win32 error " + std::to_string(error));
        return NativeXeniaUnavailable;
    }
    using Version = uint32_t (*)();
    using Create = void* (*)(IUnknown*, uint32_t, uint32_t, const wchar_t*);
    using Boot = int (*)(void*, const wchar_t*);
    using SetFrameLimit = int (*)(void*, uint32_t);
    using SetDisplay = int (*)(void*, uint32_t, uint32_t, uint32_t);
    using Tick = int (*)(void*, uint32_t, uint32_t, int);
    using SetPaused = int (*)(void*, int);
    using SetControls = int (*)(void*, uint32_t, uint32_t, uint32_t, uint32_t);
    using SetBootGraphics = int (*)(void*, uint32_t, int32_t);
    using SetMenuImage = int (*)(void*, const uint8_t*, uint32_t, uint32_t);
    using CaptureBackdrop = int (*)(void*, uint8_t*, size_t, uint32_t*, uint32_t*);
    using Release = int (*)(void*);
    // Optional extensions of the same ABI.
    using SetProfile = int (*)(void*, uint64_t, const char*);
    using ProfileReady = int (*)(void*);
    using AchievementSink = int (*)(void*, uint32_t, uint64_t, uint32_t, uint32_t, uint32_t, uint32_t, const char*,
                                    const char*, const char*, const uint8_t*, uint32_t);
    using SetAchievementSink = int (*)(void*, AchievementSink, void*);
    using SetNotice = int (*)(void*, const uint8_t*, uint32_t, uint32_t, float, float, float, float);
    const auto version = reinterpret_cast<Version>(GetProcAddress(module, "uaibrain_xenia_core_abi_v1"));
    const auto create = reinterpret_cast<Create>(GetProcAddress(module, "uaibrain_xenia_core_create_v1"));
    const auto boot = reinterpret_cast<Boot>(GetProcAddress(module, "uaibrain_xenia_core_boot_v1"));
    const auto set_frame_limit = reinterpret_cast<SetFrameLimit>(GetProcAddress(module, "uaibrain_xenia_core_set_frame_limit_v1"));
    const auto tick = reinterpret_cast<Tick>(GetProcAddress(module, "uaibrain_xenia_core_tick_v1"));
    const auto set_paused = reinterpret_cast<SetPaused>(GetProcAddress(module, "uaibrain_xenia_core_set_paused_v1"));
    const auto set_controls = reinterpret_cast<SetControls>(GetProcAddress(module, "uaibrain_xenia_core_set_controls_v1"));
    const auto set_display = reinterpret_cast<SetDisplay>(GetProcAddress(module, "uaibrain_xenia_core_set_display_v1"));
    const auto set_boot_graphics = reinterpret_cast<SetBootGraphics>(GetProcAddress(module, "uaibrain_xenia_core_set_boot_graphics_v1"));
    const auto set_menu_image = reinterpret_cast<SetMenuImage>(GetProcAddress(module, "uaibrain_xenia_core_set_menu_image_v1"));
    const auto capture_backdrop = reinterpret_cast<CaptureBackdrop>(GetProcAddress(module, "uaibrain_xenia_core_capture_menu_backdrop_v1"));
    const auto set_profile = reinterpret_cast<SetProfile>(GetProcAddress(module, "uaibrain_xenia_core_set_profile_v1"));
    const auto profile_ready = reinterpret_cast<ProfileReady>(GetProcAddress(module, "uaibrain_xenia_core_profile_ready_v1"));
    [[maybe_unused]] const auto set_sink = reinterpret_cast<SetAchievementSink>(GetProcAddress(module, "uaibrain_xenia_core_set_achievement_sink_v1"));
    [[maybe_unused]] const auto set_notice = reinterpret_cast<SetNotice>(GetProcAddress(module, "uaibrain_xenia_core_set_notice_image_v1"));
    const auto release = reinterpret_cast<Release>(GetProcAddress(module, "uaibrain_xenia_core_release_v1"));
    if (!version || !create || !boot || !tick || !release || !set_paused || !set_menu_image || !capture_backdrop || !set_controls || !set_display || !set_boot_graphics || !set_frame_limit) {
        WriteDiag("Xenia: required ABI export missing");
        return NativeXeniaUnavailable;
    }
    if (version() != 1) {
        WriteDiag("Xenia: unsupported embedded ABI version");
        return NativeXeniaUnavailable;
    }

    void* handle = nullptr;
    int result = 2;
#ifdef ARARA_ACHIEVEMENTS_ENABLED
    std::shared_ptr<AchievementView::XeniaPlay> achievements; // Outlives the engine's calls.
#endif
    std::optional<PlaySession> history;
    try {
        const std::filesystem::path local{
            winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()};
        const auto root = local / L"xenia";
        const auto controls_path = root / L"controller.txt";
        const auto display_path = root / L"display.txt";
        GameMenuSettings controls{};
        bool combined_display_preferences = false;
        {
            std::ifstream in(display_path);
            unsigned effect = 0, sharp = 50, flags = 0, boot_flags = 3;
            int af = -1; char extra = 0;
            unsigned fps = 0;
            if ((in >> effect >> sharp >> flags >> boot_flags >> af) &&
                effect <= 2 && sharp <= 100 && flags <= 7 && boot_flags <= 3 && af >= -1 && af <= 5) {
                // Five fields were used by older versions; six form a single atomic record.
                if (in >> fps) {
                    combined_display_preferences = !(in >> extra) && (fps == 0 || fps == 30 || fps == 60);
                }
                controls.xenia_fps = combined_display_preferences ? fps : 0;
                controls.xenia_effect = effect;
                controls.xenia_sharpness = sharp;
                controls.xenia_display_flags = flags & 3;
                controls.show_performance_stats = (flags & 4) != 0;
                controls.xenia_boot_flags = boot_flags;
                controls.xenia_anisotropy = af;
            }
        }
        // Settings > Emulators > Xenia is the authority once it holds a value; the legacy
        // display.txt only seeds fields the pane has never stated. A game with settings of its own uses
        // those, and only those change from its menu.
        const auto own_display_path = XeniaGameDisplayPath(path);
        std::error_code own_error;
        const bool own_display = std::filesystem::is_regular_file(own_display_path, own_error);
        const auto global_display_path = own_display ? own_display_path : root / L"arara-display.cfg";
        if (const auto bytes = ReadWholeFile(global_display_path)) {
            const auto global_display = ParseXeniaDisplay(*bytes);
            controls.xenia_effect = global_display.effect;
            controls.xenia_sharpness = global_display.sharpness;
            controls.xenia_display_flags = XeniaDisplayFlags(global_display, false) & 3u;
            if (global_display.has_launch_fields) {
                controls.xenia_fps = global_display.fps;
                controls.xenia_boot_flags = XeniaBootFlags(global_display);
                controls.xenia_anisotropy = global_display.anisotropy;
                // The frame limit now lives in the same record: skip the legacy frame_limit.txt file.
                combined_display_preferences = true;
            }
        }
        {
            const auto preferences = LoadSystemSettings();
            controls.show_performance_stats = preferences.show_performance_stats &&
                (OverlayMask(preferences.stats) & OverlayItem::Fps);
        }
        const auto apply_display = [&](const GameMenuSettings& settings, bool save) {
            const uint32_t flags = settings.xenia_display_flags | (settings.show_performance_stats ? 4u : 0u);
            if (set_display(handle, settings.xenia_effect, settings.xenia_sharpness, flags) != 1) return false;
            if (save) {
                const auto data = std::to_string(settings.xenia_effect) + " " + std::to_string(settings.xenia_sharpness) + " " +
                    std::to_string(flags) + " " + std::to_string(settings.xenia_boot_flags) + " " +
                    std::to_string(settings.xenia_anisotropy) + " " + std::to_string(settings.xenia_fps) + "\n";
                if (!own_display && !WriteFileAtomically(display_path, data))
                    WriteDiag("Xenia: graphics preferences could not be saved");
                // Every field, so the settings pages show what the in-game menu chose.
                XeniaDisplaySettings shared;
                shared.effect = settings.xenia_effect;
                shared.sharpness = settings.xenia_sharpness;
                shared.overscan = (settings.xenia_display_flags & 1u) != 0;
                shared.dither = (settings.xenia_display_flags & 2u) != 0;
                shared.fps = settings.xenia_fps;
                shared.vsync = (settings.xenia_boot_flags & 1u) != 0;
                shared.async_shaders = (settings.xenia_boot_flags & 2u) != 0;
                shared.anisotropy = settings.xenia_anisotropy;
                if (!WriteFileAtomically(global_display_path, SerializeXeniaDisplay(shared)))
                    WriteDiag("Xenia: global display preferences could not be saved");
            }
            return true;
        };
        {
            std::ifstream in(controls_path);
            unsigned flags = 0, dz = 12, sensitivity = 100, rumble_on = 1, strength = 100;
            char trailing = 0;
            if ((in >> flags >> dz >> sensitivity >> rumble_on >> strength) && !(in >> trailing) &&
                flags <= 7 && (dz == 8 || dz == 12 || dz == 18) && rumble_on <= 1 &&
                IsSensitivityStep(StickSensitivitySteps, sensitivity) && IsSensitivityStep(RumbleStrengthSteps, strength)) {
                controls.swap_face_buttons = controls.controller_global.swap_face_buttons = (flags & 1) != 0;
                controls.deadzone = controls.controller_global.deadzone = float(dz) / 100.0f;
                controls.right_stick_global.invert_x = (flags & 2) != 0;
                controls.right_stick_global.invert_y = (flags & 4) != 0;
                controls.right_stick_global.stick_sensitivity = static_cast<uint8_t>(sensitivity);
                controls.rumble_global = {rumble_on != 0, static_cast<uint8_t>(strength)};
            }
        }
        const auto apply_controls = [&](const GameMenuSettings& settings, bool save) {
            const auto right = ResolveRightStick(settings.right_stick_global, settings.right_stick);
            const auto rumble = ResolveRumble(settings.rumble_global, settings.rumble);
            const uint32_t flags = (settings.swap_face_buttons ? 1u : 0u) |
                (right.invert_x ? 2u : 0u) | (right.invert_y ? 4u : 0u);
            const auto dz = static_cast<uint32_t>(std::lround(settings.deadzone * 100));
            if (set_controls(handle, flags, dz, right.stick_sensitivity, rumble.on ? rumble.strength : 0u) != 1)
                return false;
            if (save) {
                const std::string data = std::to_string(flags) + " " + std::to_string(dz) + " " +
                    std::to_string(right.stick_sensitivity) + " " + std::to_string(rumble.on ? 1 : 0) + " " +
                    std::to_string(rumble.strength) + "\n";
                if (!WriteFileAtomically(controls_path, data)) WriteDiag("Xenia: controller preferences could not be saved");
            }
            return true;
        };
        window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
        if (closed) return 0;
        // The library may have released its presenter before a display resize.
        // Re-read the current physical viewport before creating the guest.
        uint32_t initial_width = surface.width, initial_height = surface.height;
        try {
            const auto bounds = window.Bounds();
            const auto scale = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
            if (bounds.Width > 0 && bounds.Height > 0 && scale > 0) {
                initial_width = static_cast<uint32_t>(bounds.Width * scale + 0.5);
                initial_height = static_cast<uint32_t>(bounds.Height * scale + 0.5);
            }
        } catch (...) {} // retain the last known physical viewport
        if (!surface.core_window || !initial_width || !initial_height) {
            WriteDiag("Xenia: invalid initial CoreWindow surface");
            return NativeXeniaUnavailable;
        }
        ReleaseLaunchSplash(); // It covered the slow part: the drive, the header, the profile.
        handle = create(static_cast<IUnknown*>(surface.core_window), initial_width, initial_height, root.c_str());
        // Migrate the legacy separate frame-limit file on the next preferences write.
        uint32_t frame_limit = controls.xenia_fps;
        if (!combined_display_preferences) {
            std::ifstream settings(root / L"frame_limit.txt");
            unsigned value = 0;
            char trailing = 0;
            if ((settings >> value) && !(settings >> trailing) &&
                (value == 30 || value == 60)) frame_limit = value;
        }
        controls.xenia_fps = frame_limit;
        const bool configured = handle && apply_controls(controls, false) && apply_display(controls, false) &&
            set_boot_graphics(handle, controls.xenia_boot_flags, controls.xenia_anisotropy) == 1 &&
            set_frame_limit(handle, frame_limit) == 1;
        // Without an account signed in, games neither save nor give achievements.
        if (configured && (!set_profile || set_profile(handle, player.id, player.gamertag.c_str()) != 1))
            WriteDiag("Xenia: the engine did not take the profile; games may not save");
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        if (configured && set_sink && title) {
            auto begin = std::async(std::launch::async, [&] {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
                return AchievementView::XeniaPlay::Begin(title, player.id, game_name);
            });
            while (begin.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
                if (!closed) window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                ::Sleep(5);
            }
            achievements = begin.get();
            if (achievements && set_sink(handle, &AchievementView::XeniaPlay::Receive, achievements.get()) != 1)
                WriteDiag("Xenia: the engine did not take the achievement sink");
        }
#endif
        if (handle && !configured) WriteDiag("Xenia: engine rejected initial preferences; boot refused");
        // Closing during synchronous creation/configuration must not start a guest.
        window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
        int boot_result = 0;
        if (!handle) WriteDiag("Xenia: engine creation failed");
        if (handle && configured && !closed) {
            boot_result = boot(handle, native_game.c_str());
            if (boot_result != 1) WriteDiag("Xenia: boot rejected, code " + std::to_string(boot_result));
        }
        if (boot_result == 1) {
            if (profile_ready && profile_ready(handle) != 1) WriteDiag("Xenia: no profile signed in; this game cannot save");
            bool saw_running = false;
            bool guest_paused = false;
            std::optional<GameMenu> menu;
            std::optional<GameMenuSurface> menu_surface;
            std::pair<uint32_t, uint32_t> last_menu_size{};
            const std::wstring menu_title = Utf8ToUtf16(game_name);
#ifdef ARARA_ACHIEVEMENTS_ENABLED
            std::optional<GameMenuSurface> notice_surface;
            std::chrono::steady_clock::time_point notice_until{};
            // One achievement at a time, at the top right, for five seconds; none over the menu.
            const auto show_awards = [&](uint32_t width, uint32_t height, bool hidden) {
                if (!achievements || !set_notice) return;
                const auto now = std::chrono::steady_clock::now();
                if (notice_surface && (hidden || now >= notice_until)) {
                    (void)set_notice(handle, nullptr, 0, 0, 0, 0, 0, 0);
                    notice_surface.reset();
                }
                if (hidden || notice_surface || !width || !height) return;
                const auto award = achievements->TakeAward();
                if (!award) return;
                try {
                    notice_surface.emplace();
                    notice_until = now + std::chrono::seconds(5);
                    const auto text = Utf8ToUtf16(award->title);
                    AwardNoticeView view{.title = text, .points = award->points};
                    if (award->icon) {
                        view.icon_width = static_cast<uint32_t>(award->icon->width);
                        view.icon_height = static_cast<uint32_t>(award->icon->height);
                        view.icon = award->icon->rgba;
                    }
                    // The engine takes at most 1024 pixels a side: on a larger screen it stretches.
                    const uint32_t drawn_height = std::min(height, 1440u);
                    const uint32_t drawn_width = std::max(1u, static_cast<uint32_t>(uint64_t{width} * drawn_height / height));
                    const auto image = notice_surface->DrawAward(view, {drawn_width, drawn_height});
                    const float w = static_cast<float>(image.width) / static_cast<float>(drawn_width);
                    const float h = static_cast<float>(image.height) / static_cast<float>(drawn_height);
                    const float top = 24.0f / 720.0f, side = top * static_cast<float>(drawn_height) / static_cast<float>(drawn_width);
                    if (set_notice(handle, image.pixels.data(), image.width, image.height, 1 - side - w, top, 1 - side, top + h) != 1)
                        WriteDiag("Xenia: the achievement notice was not drawn");
                } catch (...) {}
            };
#endif
            std::vector<Gamepad> released_pads;
            Gamepad chord_pad{nullptr}, menu_pad{nullptr};
            auto chord_since = std::chrono::steady_clock::now();
            bool menu_ready = false, resume_gate = false;
            auto previous_buttons = GamepadButtons::None;
            const auto chord = GamepadButtons::Menu | GamepadButtons::View;
            const auto menu_buttons = chord | GamepadButtons::A | GamepadButtons::B |
                GamepadButtons::DPadUp | GamepadButtons::DPadDown |
                GamepadButtons::DPadLeft | GamepadButtons::DPadRight;
            const auto draw_menu = [&](uint32_t width, uint32_t height) {
                // A 4K texture is the largest menu the ABI accepts. Preserve aspect.
                const auto original_size = std::pair{width, height};
                const auto limit = std::max(width, height);
                if (limit > 4096) {
                    width = std::max(1u, static_cast<uint32_t>(uint64_t(width) * 4096 / limit));
                    height = std::max(1u, static_cast<uint32_t>(uint64_t(height) * 4096 / limit));
                }
                const GameMenuScene scene{menu_title, L"Xbox 360", L"", L"", false, false};
                auto image = menu_surface->DrawMenu(*menu, scene, {width, height});
                if (!image.width || !image.height ||
                    image.pixels.size() != size_t(image.width) * image.height * 4)
                    return false;
                if (set_menu_image(handle, image.pixels.data(), image.width, image.height) != 1)
                    return false;
                last_menu_size = original_size;
                return true;
            };
            auto dispatcher = window.Dispatcher();
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes(2);
            uint32_t width = initial_width, height = initial_height;
            for (;;) {
                dispatcher.ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                if (closed) { result = 0; break; }
                // CoreWindow bounds are DIPs; the runtime expects physical pixels.
                try {
                    const auto bounds = window.Bounds();
                    const auto scale = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView().RawPixelsPerViewPixel();
                    if (bounds.Width > 0 && bounds.Height > 0 && scale > 0) {
                        width = static_cast<uint32_t>(bounds.Width * scale + 0.5);
                        height = static_cast<uint32_t>(bounds.Height * scale + 0.5);
                    }
                } catch (...) {} // retain the last valid physical viewport
                const int state = tick(handle, width, height, focused ? 1 : 0);
                // The engine may pump CoreWindow events inside tick. Do not poll
                // input or record play time after a close delivered by that pump.
                if (closed) { result = 0; break; }
                if (history) {
                    try { history->Tick(state == 1 && focused && !guest_paused); }
                    catch (...) { history.reset(); }
                }
                if (state == -2) {
                    WriteDiag("Xenia: graphics device lost; releasing guest before library recovery");
                    result = 15;
                    break;
                }
                if (state < 0 || state > 2) {
                    WriteDiag("Xenia: invalid or failed guest state " + std::to_string(state));
                    break;
                }
                if (state == 2) { result = saw_running ? RETURN_TO_LIBRARY : 2; break; }
                if (state == 1 && !saw_running) {
                    saw_running = true;
                    WriteDiag("Xenia: guest running (not first-frame proof)");
                    try { history.emplace(PlayLaunch{path, 0, game_name, title ? X360::TitleHex(title) : std::string{}}); } catch (...) {}
                }
#ifdef ARARA_ACHIEVEMENTS_ENABLED
                show_awards(width, height, menu.has_value() || state != 1);
#endif
                if (input_focus_lost || !focused) {
                    // Require neutral input before resuming after reactivation.
                    if (!menu) resume_gate = true;
                    released_pads.clear();
                    chord_pad = nullptr;
                    menu_ready = false;
                    previous_buttons = GamepadButtons::None;
                    input_focus_lost = false;
                }
                // Keep both focus loss and the shared menu as independent pause
                // reasons. Resume only after the triggering buttons are released.
                bool neutral = false;
                if (state == 1 && focused && !menu && resume_gate) {
                    neutral = true;
                    for (const auto& pad : Gamepad::Gamepads()) {
                        const auto reading = pad.GetCurrentReading();
                        if (reading.Buttons != GamepadButtons::None ||
                            reading.LeftTrigger > 0.12 || reading.RightTrigger > 0.12 ||
                            std::hypot(reading.LeftThumbstickX, reading.LeftThumbstickY) > controls.deadzone ||
                            std::hypot(reading.RightThumbstickX, reading.RightThumbstickY) > controls.deadzone)
                            neutral = false;
                    }
                }
                const auto pause_result = ApplyXeniaPause(state == 1, focused,
                    menu.has_value(), neutral, guest_paused, resume_gate,
                    [&](bool pause) { return set_paused(handle, pause ? 1 : 0); });
                if (pause_result == XeniaPauseResult::Rejected) {
                    WriteDiag("Xenia: guest pause/resume failed");
                    break;
                }
                if (pause_result == XeniaPauseResult::Accepted && closed) {
                    result = 0; break;
                }
                if (focused && state == 1) {
                    const auto pads = Gamepad::Gamepads();
                    if (menu) {
                        // Only the selected connected pad can navigate the menu.
                        // A replacement pad must first release every menu button.
                        Gamepad selected_pad{nullptr};
                        for (const auto& pad : pads) if (pad == menu_pad) selected_pad = pad;
                        if (!selected_pad) {
                            menu_pad = nullptr;
                            menu_ready = false;
                            for (const auto& pad : pads) {
                                if ((pad.GetCurrentReading().Buttons & menu_buttons) == GamepadButtons::None) {
                                    menu_pad = selected_pad = pad;
                                    break;
                                }
                            }
                        }
                        bool redraw = last_menu_size != std::pair{width, height};
                        if (selected_pad) {
                            const auto buttons = selected_pad.GetCurrentReading().Buttons;
                            if ((buttons & menu_buttons) == GamepadButtons::None) menu_ready = true;
                            if (menu_ready) {
                                const auto pressed = buttons & ~previous_buttons;
                                std::optional<MenuAction> action;
                                if ((pressed & GamepadButtons::B) != GamepadButtons::None) action = MenuAction::Back;
                                else if ((pressed & GamepadButtons::A) != GamepadButtons::None) action = MenuAction::Confirm;
                                else if ((pressed & GamepadButtons::DPadUp) != GamepadButtons::None) action = MenuAction::Up;
                                else if ((pressed & GamepadButtons::DPadDown) != GamepadButtons::None) action = MenuAction::Down;
                                else if ((pressed & GamepadButtons::DPadLeft) != GamepadButtons::None) action = MenuAction::Left;
                                else if ((pressed & GamepadButtons::DPadRight) != GamepadButtons::None) action = MenuAction::Right;
                                if (action) {
                                    const auto choice = menu->Apply(*action);
                                    if (choice == GameMenuResult::Library || choice == GameMenuResult::LibraryWithoutSession) {
                                        result = RETURN_TO_LIBRARY;
                                        break;
                                    }
                                    if (choice == GameMenuResult::Resume) {
                                        if (set_menu_image(handle, nullptr, 0, 0) != 1) {
                                            WriteDiag("Xenia: menu detach failed");
                                            break;
                                        }
                                        menu.reset();
                                        menu_surface.reset();
                                        resume_gate = true;
                                        released_pads.clear();
                                        chord_pad = nullptr;
                                    } else {
                                        if (choice == GameMenuResult::SettingsChanged || choice == GameMenuResult::RightStickChanged ||
                                            choice == GameMenuResult::RumbleChanged) {
                                            if (!apply_controls(menu->Settings(), true)) {
                                                WriteDiag("Xenia: controller setting rejected by engine");
                                                break;
                                            }
                                            controls = menu->Settings();
                                        } else if (choice == GameMenuResult::GraphicsChanged || choice == GameMenuResult::PerformanceStatsChanged) {
                                            if (choice == GameMenuResult::PerformanceStatsChanged) {
                                                // Same global HUD preference the other engines persist.
                                                auto preferences = LoadSystemSettings();
                                                preferences.show_performance_stats = menu->Settings().show_performance_stats;
                                                if (!SaveSystemSettings(preferences))
                                                    WriteDiag("Xenia: statistics preference could not be saved");
                                            }
                                            if (!apply_display(menu->Settings(), true)) {
                                                WriteDiag("Xenia: display setting rejected by engine");
                                                break;
                                            }
                                            controls = menu->Settings();
                                        }
                                        redraw = true;
                                    }
                                }
                            }
                            previous_buttons = buttons;
                        }
                        if (menu && redraw && !draw_menu(width, height)) {
                            WriteDiag("Xenia: shared menu redraw failed");
                            break;
                        }
                    } else if (!resume_gate) {
                        std::vector<Gamepad> next_released;
                        Gamepad held{nullptr};
                        for (const auto& pad : pads) {
                            const auto buttons = pad.GetCurrentReading().Buttons;
                            const bool armed = std::find(released_pads.begin(), released_pads.end(), pad) != released_pads.end();
                            if ((buttons & chord) == chord) {
                                if (armed && (!held || pad == chord_pad)) held = pad;
                                if (armed) next_released.push_back(pad);
                            } else if ((buttons & chord) == GamepadButtons::None || armed) {
                                next_released.push_back(pad);
                            }
                        }
                        released_pads.swap(next_released);
                        const auto now = std::chrono::steady_clock::now();
                        if (held != chord_pad) {
                            chord_pad = held;
                            chord_since = now;
                        }
                        if (held && now - chord_since >= MenuShortcutHold) {
                            if (!guest_paused && set_paused(handle, 1) != 1) {
                                WriteDiag("Xenia: menu pause failed");
                                break;
                            }
                            guest_paused = true;
                            menu.emplace(controls, false, true);
                            menu_surface.emplace();
                            D3D12::MenuImage backdrop;
                            if (capture_backdrop(handle, nullptr, 0, &backdrop.width, &backdrop.height) == 1 &&
                                backdrop.width && backdrop.height && backdrop.width <= 4096 && backdrop.height <= 4096) {
                                backdrop.pixels.resize(size_t(backdrop.width) * backdrop.height * 4);
                                if (capture_backdrop(handle, backdrop.pixels.data(), backdrop.pixels.size(),
                                                     &backdrop.width, &backdrop.height) == 1)
                                    menu_surface->SetBackdrop(backdrop);
                            }
                            menu_pad = held;
                            menu_ready = false;
                            previous_buttons = GamepadButtons::None;
                            if (!draw_menu(width, height)) {
                                WriteDiag("Xenia: shared menu attach failed");
                                break;
                            }
                        }
                    }
                }
                if (!saw_running && std::chrono::steady_clock::now() >= deadline) {
                    WriteDiag("Xenia: guest startup deadline exceeded");
                    break;
                }
                ::Sleep(16);
            }
        }
    } catch (...) { WriteDiag("Xenia: host session exception"); }
    // A failed release still owns the CoreWindow. Do not restore Eden.
    if (handle) {
        bool released = false;
        // It runs on this thread and joins the engine's own: one that never ends would freeze the app.
        const HANDLE ended = CreateEventExW(nullptr, nullptr, CREATE_EVENT_MANUAL_RESET, EVENT_ALL_ACCESS);
        std::thread watch([ended] {
            if (!ended || WaitForSingleObject(ended, 45'000) != WAIT_TIMEOUT) return;
            WriteDiag("Xenia: the exit did not finish; restarting the app");
            (void)EngineRecovery::Fail(static_cast<unsigned>(NativeXeniaReleaseFailed));
        });
        try { released = release(handle) == 1; }
        catch (...) { WriteDiag("Xenia: release raised an exception"); }
        if (ended) SetEvent(ended);
        watch.join();
        if (ended) CloseHandle(ended);
        if (!released) {
            WriteDiag("Xenia: release failed; refusing to restore host presenter");
#ifdef ARARA_ACHIEVEMENTS_ENABLED
            // The engine may still call it: kept for as long as this process lasts.
            static std::shared_ptr<AchievementView::XeniaPlay> kept;
            kept = std::move(achievements);
#endif
            return NativeXeniaReleaseFailed;
        }
    }
    return closed ? 0 : result;
}
} // namespace Jadyx
