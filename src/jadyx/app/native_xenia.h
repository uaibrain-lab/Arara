// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <chrono>
#include <filesystem>
#include <future>
#include <fstream>
#include <optional>
#include <string>
#include <vector>
#include <algorithm>
#include <windows.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/Windows.Graphics.Display.h>
#include "jadyx/app/boot_session.h"
#include "jadyx/app/boot_diag.h"
#include "jadyx/app/xenia_achievement_runtime.h"
#include "jadyx/input/native_exit_chord.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/play_history.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/uwp_rom_storage.h"

namespace Jadyx {
inline constexpr int NativeXeniaUnavailable = 10001;
inline constexpr int NativeXeniaReleaseFailed = 10003;

inline bool NativeXeniaCandidate(std::string_view path) {
    const auto kind = ClassifyMediaPath(path);
    return kind == MediaKind::Xbox360Executable || kind == MediaKind::Xbox360Disc;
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
    if (!NativeXeniaStaged() || !NativeXeniaCandidate(path)) return NativeXeniaUnavailable;
    using namespace winrt::Windows::UI::Core;
    using namespace winrt::Windows::Gaming::Input;
    bool closed = false;
    bool focused = true;
    bool input_focus_lost = false;
    std::wstring native_game;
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
        if (IsStoragePath(path)) {
            auto task = std::async(std::launch::async, [path] { return ResolveDirectExternalGame(path); });
            while (task.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
                // Once Closed is delivered, stop dispatching against the closing window.
                // The async resolver still owns its work; wait for it before leaving.
                if (closed) { task.wait(); return 0; }
                window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
                ::Sleep(16);
            }
            if (closed) return 0;
            native_game = task.get();
        } else {
            native_game = winrt::to_hstring(path).c_str();
        }
        window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
        if (closed) return 0;
        if (native_game.empty() || !std::filesystem::path(native_game).is_absolute()) return 16;
    } catch (...) { WriteDiag("Xenia: media resolution failed"); return 16; }

    // Retry a failed load on a subsequent launch; retain successful modules for callbacks.
    static HMODULE module = nullptr;
    if (!module) module = LoadPackagedLibrary(L"uaibrain_xenia_embedded.dll", 0);
    if (!module) { WriteDiag("Xenia: packaged DLL unavailable"); return NativeXeniaUnavailable; }
    using Version = uint32_t (*)();
    using Create = void* (*)(IUnknown*, uint32_t, uint32_t, const wchar_t*);
    using Boot = int (*)(void*, const wchar_t*);
    using SetFrameLimit = int (*)(void*, uint32_t);
    using SetAchievementAdmission = int (*)(void*, XeniaAchievementWorker::Admission, void*);
    using SetAchievementSink = int (*)(void*, XeniaAchievementWorker::Sink, void*);
    const auto set_admission = reinterpret_cast<SetAchievementAdmission>(GetProcAddress(module, "uaibrain_xenia_core_set_achievement_admission_v2"));
    const auto set_sink = reinterpret_cast<SetAchievementSink>(GetProcAddress(module, "uaibrain_xenia_core_set_achievement_sink_v1"));
    using Tick = int (*)(void*, uint32_t, uint32_t, int);
    using Release = int (*)(void*);
    const auto version = reinterpret_cast<Version>(GetProcAddress(module, "uaibrain_xenia_core_abi_v1"));
    const auto create = reinterpret_cast<Create>(GetProcAddress(module, "uaibrain_xenia_core_create_v1"));
    const auto boot = reinterpret_cast<Boot>(GetProcAddress(module, "uaibrain_xenia_core_boot_v1"));
    const auto set_frame_limit = reinterpret_cast<SetFrameLimit>(GetProcAddress(module, "uaibrain_xenia_core_set_frame_limit_v1"));
    const auto tick = reinterpret_cast<Tick>(GetProcAddress(module, "uaibrain_xenia_core_tick_v1"));
    const auto release = reinterpret_cast<Release>(GetProcAddress(module, "uaibrain_xenia_core_release_v1"));
    if (!version || !create || !boot || !tick || !release) {
        WriteDiag("Xenia: required ABI export missing");
        return NativeXeniaUnavailable;
    }
    if (version() != 1) {
        WriteDiag("Xenia: unsupported embedded ABI version");
        return NativeXeniaUnavailable;
    }

    void* handle = nullptr;
    int result = 2;
    std::optional<PlaySession> history;
    std::shared_ptr<XeniaAchievementWorker> achievements;
    try {
        const std::filesystem::path local{
            winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()};
        const auto root = local / L"xenia";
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
        handle = create(static_cast<IUnknown*>(surface.core_window), initial_width, initial_height, root.c_str());
        // Optional additive ABI: older packaged engines retain their default pacing.
        // A small per-engine setting is read before graphics initialization.
        uint32_t frame_limit = 0;
        {
            std::ifstream settings(root / L"frame_limit.txt");
            unsigned value = 0;
            char trailing = 0;
            if ((settings >> value) && !(settings >> trailing) &&
                (value == 30 || value == 60)) frame_limit = value;
        }
        const bool configured = !frame_limit ||
            (handle && set_frame_limit && set_frame_limit(handle, frame_limit) == 1);
        if (handle && !configured) WriteDiag("Xenia: requested frame limit unsupported; boot refused");
        // Closing during synchronous creation/configuration must not start a guest.
        window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
        int boot_result = 0;
        if (!handle) WriteDiag("Xenia: engine creation failed");
        if (handle && configured && !closed) {
            // Both exports are required. Older engines keep ordinary gameplay.
            if (set_admission && set_sink) {
                try {
                    achievements = AcquireXeniaAchievementWorker();
                    if (achievements &&
                        (set_sink(handle, &XeniaAchievementWorker::Receive, achievements.get()) != 1 ||
                         set_admission(handle, &XeniaAchievementWorker::Admit, achievements.get()) != 1)) {
                        // Keep the lease alive until release even after partial registration.
                        WriteDiag("Xenia: achievement registration rejected");
                    }
                } catch (...) { WriteDiag("Xenia: achievement provider unavailable"); }
            }
            boot_result = boot(handle, native_game.c_str());
            if (boot_result != 1) WriteDiag("Xenia: boot rejected, code " + std::to_string(boot_result));
        }
        if (boot_result == 1) {
            bool saw_running = false;
            NativeExitChord<Gamepad> exit_latch;
            const auto chord = GamepadButtons::Menu | GamepadButtons::View;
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
                if (achievements) achievements->Observe(state == 1, focused && !input_focus_lost);
                if (history) {
                    try { history->Tick(state == 1 && focused); }
                    catch (...) { history.reset(); }
                }
                if (state < 0 || state > 2) {
                    WriteDiag("Xenia: invalid or failed guest state " + std::to_string(state));
                    break;
                }
                if (state == 2) { result = saw_running ? RETURN_TO_LIBRARY : 2; break; }
                if (state == 1 && !saw_running) {
                    saw_running = true;
                    WriteDiag("Xenia: guest running (not first-frame proof)");
                    try { history.emplace(path, 0); } catch (...) {}
                }
                // A disconnected controller must not terminate the guest.
                // Require a fresh, focused release before accepting the exit chord.
                if (input_focus_lost) {
                    exit_latch.Reset();
                    input_focus_lost = false;
                }
                if (!focused) {
                    exit_latch.Reset();
                } else {
                    try {
                        if (exit_latch.Poll(Gamepad::Gamepads(), [chord](const Gamepad& pad) {
                            const auto pressed = pad.GetCurrentReading().Buttons & chord;
                            return pressed == chord ? ExitChordState::Pressed :
                                pressed == GamepadButtons::None ? ExitChordState::Released : ExitChordState::Partial;
                        })) { result = RETURN_TO_LIBRARY; break; }
                    } catch (...) {
                        exit_latch.Reset();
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
        try { released = release(handle) == 1; }
        catch (...) { WriteDiag("Xenia: release raised an exception"); }
        if (!released) {
            if (achievements) {
                achievements->Fault();
                xenia_faulted_achievement_worker = achievements;
            }
            WriteDiag("Xenia: release failed; refusing to restore host presenter");
            return NativeXeniaReleaseFailed;
        }
    }
    if (achievements) achievements->Released();
    return closed ? 0 : result;
}
} // namespace Jadyx
