// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <memory>
#include <string>
#include <mutex>
#include <optional>
#include <vector>
#include <algorithm>
#include <windows.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.Gaming.Input.h>
#include "jadyx/app/boot_diag.h"
#include "jadyx/app/boot_session.h"
#include "jadyx/app/menu_shortcut_hold.h"
#include "jadyx/app/engine_recovery.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/gow3_graphics_settings.h"
#include "jadyx/library/play_history.h"
#ifdef ARARA_ACHIEVEMENTS_ENABLED
#include "jadyx/achievements/gow3_trophies.h"
#endif
#include "jadyx/storage/uwp_rom_storage.h"
#include "jadyx/i18n/localization.h"
#include "jadyx/ui/launch_splash.h"
#include "jadyx/settings/uwp_system_settings.h"
#include "jadyx/settings/gow3_hud_preferences.h"

namespace Jadyx {
inline constexpr int NativeGow3Unavailable = 10001;
inline constexpr int NativeGow3ReleaseFailed = 10003;
inline bool NativeGow3Candidate(std::string_view path) {
    return ClassifyMediaPath(path) == MediaKind::NativePortExecutable;
}

// The marker is written by stage-embedded-gow3.py after it verified the DLLs.
inline bool NativeGow3Staged() {
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        return std::filesystem::is_regular_file(root / L"GoW3-Native-Dependencies.json") &&
               std::filesystem::is_regular_file(root / L"uaibrain_gow3_embedded.dll");
    } catch (...) { return false; }
}

// Match the actual exported C ABI of gow3_xboxteste 5cde0d7, not the
// standalone entry point or an independently invented create/tick ABI.
struct Gow3HostApi {
    struct Plan;
    unsigned (*version)();
    int (*prepare)(const char*, const char*, const char*, Plan**);
    void (*destroy)(Plan*);
    int (*bind)(void*);
    int (*run)(Plan*, int*);
    int (*stop)();
    int (*release)(unsigned*);
    int (*rearm)(unsigned*);
    int (*toggle_exit_menu)();
    int (*exit_menu_state)();
    int (*set_hud_defaults)(Plan*, int, unsigned); // optional ABI v1 extension
    using TrophySink = int (*)(void*, std::int32_t, std::int32_t);
    int (*bind_trophies)(const std::uint32_t*, const std::uint32_t*, const std::uint32_t*, std::int32_t,
                         TrophySink, void*); // optional ABI v1 extension
    using TerminalSink = void (*)(void*, int);
    int (*bind_terminal)(TerminalSink, void*); // optional ABI v1 extension
    using HandoffSink = void (*)(void*);
    void (*bind_handoff)(HandoffSink, void*); // optional ABI v1 extension
    int (*set_session)(Plan*, const char*, const char*); // optional ABI v1 extension
    explicit operator bool() const {
        return version && prepare && destroy && bind && run && stop && release &&
               rearm && toggle_exit_menu && exit_menu_state && version() == 1;
    }
    static Gow3HostApi Load() {
        // Keep loaded for process lifetime. Never load from writable game data.
        static HMODULE dll = LoadPackagedLibrary(L"uaibrain_gow3_embedded.dll", 0);
        if (!dll) return {};
        return {
            reinterpret_cast<decltype(version)>(GetProcAddress(dll, "gow3_uwp_embedded_abi_version")),
            reinterpret_cast<decltype(prepare)>(GetProcAddress(dll, "gow3_uwp_prepare_boot_plan")),
            reinterpret_cast<decltype(destroy)>(GetProcAddress(dll, "gow3_uwp_destroy_boot_plan")),
            reinterpret_cast<decltype(bind)>(GetProcAddress(dll, "gow3_uwp_bind_host_window")),
            reinterpret_cast<decltype(run)>(GetProcAddress(dll, "gow3_uwp_run_prepared_plan")),
            reinterpret_cast<decltype(stop)>(GetProcAddress(dll, "gow3_uwp_request_guest_stop")),
            reinterpret_cast<decltype(release)>(GetProcAddress(dll, "gow3_uwp_release_session_quiescent")),
            reinterpret_cast<decltype(rearm)>(GetProcAddress(dll, "gow3_uwp_rearm_session_quiescent")),
            reinterpret_cast<decltype(toggle_exit_menu)>(GetProcAddress(dll, "gow3_uwp_toggle_host_exit_menu")),
            reinterpret_cast<decltype(exit_menu_state)>(GetProcAddress(dll, "gow3_uwp_host_exit_menu_state")),
            reinterpret_cast<decltype(set_hud_defaults)>(GetProcAddress(dll, "gow3_uwp_boot_plan_set_hud_defaults")),
            reinterpret_cast<decltype(bind_trophies)>(GetProcAddress(dll, "gow3_uwp_bind_trophies_v1")),
            reinterpret_cast<decltype(bind_terminal)>(GetProcAddress(dll, "gow3_uwp_bind_terminal_v1")),
            reinterpret_cast<decltype(bind_handoff)>(GetProcAddress(dll, "gow3_uwp_bind_window_handoff_v1")),
            reinterpret_cast<decltype(set_session)>(GetProcAddress(dll, "gow3_uwp_boot_plan_set_session_v1"))
        };
    }
};

// The session a trophy belongs to. The engine keeps the sink until its release, which can outlast
// the session object when a teardown fails, so it goes through this process-wide slot.
struct Gow3PlaySlot {
    std::mutex mutex;
    PlaySession* play = nullptr;
    static Gow3PlaySlot& Get() { static Gow3PlaySlot slot; return slot; }
    void Set(PlaySession* value) { std::lock_guard lock{mutex}; play = value; }
    static int Sink(void*, std::int32_t id, std::int32_t platinum) noexcept {
        auto& slot = Get();
        try {
            std::lock_guard lock{slot.mutex};
            return slot.play && slot.play->Earned(id, platinum) ? 1 : 0;
        } catch (...) { return 0; }
    }
};

// Call only after library/splash presenters have relinquished the CoreWindow.
// Return-to-library is forbidden until the loader has joined, release and
// rearm both succeed. Failed teardown is never represented as a normal exit.
inline int RunNativeGow3(const winrt::Windows::UI::Core::CoreWindow& window,
                        const BootSurface& surface, const std::string& path) {
    using namespace winrt::Windows::UI::Core;
    using namespace winrt::Windows::Gaming::Input;
    using Clock = std::chrono::steady_clock;
    using namespace std::chrono_literals;
    // The launch splash is still on the window. It goes when the engine makes its swapchain, or here.
    struct EndSplash { ~EndSplash() { ReleaseLaunchSplash(); } } end_splash;
    if (!NativeGow3Staged() || !NativeGow3Candidate(path)) return NativeGow3Unavailable;
    const auto api = Gow3HostApi::Load();
    if (!api || !NativeGow3Candidate(path) || !surface.core_window) {
        WriteDiag("GoW3: packaged engine ABI unavailable");
        return NativeGow3Unavailable;
    }
    bool closed = false, focused = true;
    const auto on_close = window.Closed(winrt::auto_revoke, [&](auto&&, auto&&) { closed = true; });
    const auto on_focus = window.Activated(winrt::auto_revoke,
        [&](auto&&, const WindowActivatedEventArgs& e) {
            focused = e.WindowActivationState() != CoreWindowActivationState::Deactivated;
        });
    const auto pump = [&] {
        try { window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent); }
        catch (...) { closed = true; }
        ::Sleep(16);
    };
    using Plan = Gow3HostApi::Plan;
    using PlanOwner = std::unique_ptr<Plan, decltype(api.destroy)>;
    PlanOwner plan{nullptr, api.destroy};
#ifdef ARARA_ACHIEVEMENTS_ENABLED
    AchievementView::Gow3TrophySet trophies; // Written by the preparation worker, read after it.
#endif
    try {
        auto prepare = std::async(std::launch::async, [&] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
            const auto dump = ResolveDirectGow3Dump(path);
            if (dump.empty()) return PlanOwner{nullptr, api.destroy};
            const auto local = winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path();
            const auto root = std::filesystem::path{local.c_str()} / L"gow3";
            std::ifstream cfg(root / L"user" / L"graphics.cfg", std::ios::binary);
            const std::string content{std::istreambuf_iterator<char>{cfg}, std::istreambuf_iterator<char>{}};
            const auto settings = ParseGow3Graphics(content);
            const std::string resolution{Gow3Resolutions[settings.choices[0]]};
            Plan* raw = nullptr;
            const int status = api.prepare(winrt::to_string(winrt::hstring{dump}).c_str(),
                winrt::to_string(winrt::hstring{root.wstring()}).c_str(), resolution.c_str(), &raw);
            PlanOwner result{raw, api.destroy};
            if (status != 0) {
                WriteDiag("GoW3: preparation rejected " + std::to_string(status));
                result.reset();
            }
#ifdef ARARA_ACHIEVEMENTS_ENABLED
            if (result && api.bind_trophies) trophies = AchievementView::PrepareGow3Trophies(dump);
#endif
            return result;
        });
        while (prepare.wait_for(0ms) != std::future_status::ready) pump();
        plan = prepare.get();
    } catch (...) {
        WriteDiag("GoW3: boot preparation failed");
        return closed ? 0 : 16;
    }
    if (closed) return 0;
    if (!plan) return 16;
    // The plan is exclusively owned here, before the loader or graphics threads.
    const auto preferences = LoadSystemSettings();
    const auto hud = Gow3HudDefaults(preferences.show_performance_stats, OverlayMask(preferences.stats));
    if (api.set_hud_defaults) {
        if (!api.set_hud_defaults(plan.get(), hud.shown, hud.items))
            WriteDiag("GoW3: inherited performance preference rejected");
    } else if (hud.shown) {
        WriteDiag("GoW3: packaged engine lacks the optional performance control");
    }
    if (api.set_session) {
        const auto& tag = I18n::CurrentUiLanguage().tag;
        std::string log;
        try {
            // With the other logs, so the portal's export carries it.
            const auto folder = std::filesystem::path{winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()} /
                                L"jadyx" / L"log";
            std::error_code ec;
            std::filesystem::create_directories(folder, ec);
            log = winrt::to_string(winrt::hstring{(folder / L"gow3_engine.txt").wstring()});
        } catch (...) {}
        api.set_session(plan.get(), tag.starts_with(L"pt") ? "pt" : tag.starts_with(L"es") ? "es" : "en", log.c_str());
    }
    if (api.bind_handoff) api.bind_handoff([](void*) { ReleaseLaunchSplash(); }, nullptr);
    else ReleaseLaunchSplash();
    if (!api.bind(surface.core_window)) {
        WriteDiag("GoW3: host window binding failed");
        return 2;
    }
    // What the engine cannot play on from restarts the app (engine_recovery.h) instead of ending it.
    if (!api.bind_terminal || api.bind_terminal([](void*, int status) {
            (void)EngineRecovery::Fail(static_cast<unsigned>(status));
        }, nullptr) != 1)
        WriteDiag("GoW3: the engine cannot report a fatal failure");
    std::optional<PlaySession> play;
    struct ForgetPlay { ~ForgetPlay() { Gow3PlaySlot::Get().Set(nullptr); } } forget_play; // Before `play` ends.
    try {
        PlayLaunch launch{path};
        launch.title = "God of War III Remastered";
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        if (trophies.ready) {
            if (api.bind_trophies(trophies.valid.data(), trophies.earned.data(), trophies.required.data(),
                                  trophies.platinum, &Gow3PlaySlot::Sink, nullptr) == 1)
                launch.awards = "ps4-native";
            else WriteDiag("GoW3: the engine did not take the trophy set");
        }
#endif
        play.emplace(std::move(launch));
        Gow3PlaySlot::Get().Set(&*play);
    } catch (...) { WriteDiag("GoW3: play history unavailable"); }
    // After successful binding, unexpected failures are terminal for this
    // host session; do not restore the library's GPU ownership speculatively.
    try {
        // The original standalone loader needs a fully committed 16 MiB
        // stack (guest code does not use Win32 stack probes). std::async may
        // run on a default-sized pool thread and does not expose its OS join.
        // Limit this change to GoW III; other engines retain their threads.
        struct GuestWorker {
            Gow3HostApi api;
            Plan* plan;
            int accepted = 0;
            int status = -1;
            static DWORD WINAPI Run(void* context) noexcept {
                auto& self = *static_cast<GuestWorker*>(context);
                try {
                    winrt::init_apartment(winrt::apartment_type::multi_threaded);
                    struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
                    self.accepted = self.api.run(self.plan, &self.status);
                } catch (...) {
                    self.accepted = 0;
                }
                return 0;
            }
        } worker{api, plan.get()};
        HANDLE native = CreateThread(nullptr, 16u * 1024u * 1024u,
                                     &GuestWorker::Run, &worker, 0, nullptr);
        if (!native) {
            WriteDiag("GoW3: dedicated loader thread creation failed");
            return NativeGow3ReleaseFailed;
        }
        // The context and plan remain alive through OS thread exit even
        // on an exception. Never detach a running native guest.
        // The future outlives the guard, including exceptional unwinding.
        // Do not let std::future's destructor or a synchronous stop block
        // CoreWindow dispatch while a native guest still owns the window.
        std::future<int> stop_attempt;
        struct JoinOnExit {
            HANDLE handle;
            Gow3HostApi api;
            std::future<int>& attempt;
            const decltype(pump)& dispatch;
            ~JoinOnExit() noexcept {
                while (WaitForSingleObject(handle, 0) != WAIT_OBJECT_0) {
                    dispatch();
                    if (attempt.valid()) {
                        if (attempt.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
                            continue;
                        try { (void)attempt.get(); } catch (...) {}
                    }
                    try {
                        const auto stop=api.stop;
                        attempt=std::async(std::launch::async,[stop] { return stop(); });
                    } catch (...) { ::Sleep(50); }
                }
                // Even after native exit, a stop coordinator can still
                // hold engine resources; keep dispatching until it returns.
                while(attempt.valid() && attempt.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
                    dispatch();
                if(attempt.valid()) { try { (void)attempt.get(); } catch (...) {} }
                CloseHandle(handle);
            }
        } guest{native, api, stop_attempt, pump};
        struct Pad { Gamepad pad; bool armed; Clock::time_point since{}; };
        std::vector<Pad> pads;
        const auto chord = GamepadButtons::Menu | GamepadButtons::View;
        bool stop_requested = false, stop_accepted = false;
        auto next_stop_attempt = Clock::now();
        auto stop_since = Clock::time_point{};
        auto next_stop_report = Clock::time_point{};
        // An exit the player confirmed and that no unfinished save holds back.
        constexpr auto stuck_limit = 45s;
        auto stuck_since = Clock::time_point{};
        bool stuck_reported = false;
        while (WaitForSingleObject(native, 0) != WAIT_OBJECT_0) {
            pump();
            if (closed) stop_requested = true;
            if (!focused) pads.clear();
            const bool can_cancel_deferred = !closed && !stop_accepted &&
                !stop_attempt.valid() && api.exit_menu_state()==3;
            if (focused && (!stop_requested || can_cancel_deferred)) {
                try {
                    const auto connected = Gamepad::Gamepads();
                    std::erase_if(pads, [&](const Pad& known) {
                        for (const auto& pad : connected) if (pad == known.pad) return false;
                        return true;
                    });
                    if (connected.Size()) {
                        const auto pad = connected.GetAt(0);
                        const bool down = (pad.GetCurrentReading().Buttons & chord) == chord;
                        auto it = std::find_if(pads.begin(), pads.end(),
                            [&](const Pad& known) { return known.pad == pad; });
                        if (it == pads.end()) { pads.push_back({pad, !down}); }
                        else if (!down) { it->armed = true; it->since = {}; }
                        else if (it->armed && it->since == Clock::time_point{}) it->since = Clock::now();
                        else if (it->armed && Clock::now() - it->since >= MenuShortcutHold) {
                            // Opens or closes the confirmation, or cancels a deferred exit.
                            // 0 = the overlay was busy drawing: try again while still held,
                            // instead of losing the player's press.
                            it->armed = api.toggle_exit_menu() == 0;
                        }
                    }
                } catch (...) { pads.clear(); }
            }
            const int exit_state=api.exit_menu_state();
            if (play) play->Tick(focused && !stop_requested && exit_state == 0);
            if (exit_state==2 || exit_state==3) stop_requested=true;
            else if (!closed && !stop_accepted && !stop_attempt.valid())
                stop_requested=false; // cancellation before terminal publication only
            // Observe a stalled shutdown without abandoning a native worker.
            // A deferred save must remain cancellable, and no deadline grants
            // ownership of a still-live guest to the library.
            const auto now = Clock::now();
            if (stop_requested) {
                if (stop_since == Clock::time_point{}) {
                    stop_since = now;
                    next_stop_report = now + 2s;
                }
                if (now >= next_stop_report) {
                    WriteDiag("GoW3: stop pending ms=" + std::to_string(
                        std::chrono::duration_cast<std::chrono::milliseconds>(now - stop_since).count()) +
                        ", accepted=" + std::to_string(stop_accepted) +
                        ", in_flight=" + std::to_string(stop_attempt.valid()) +
                        ", menu_state=" + std::to_string(exit_state));
                    next_stop_report = now + 5s;
                }
            } else {
                stop_since = {};
            }
            if (!stop_requested || closed || exit_state == 3) stuck_since = {};
            else if (stuck_since == Clock::time_point{}) stuck_since = now;
            else if (!stuck_reported && now - stuck_since > stuck_limit) {
                // Its threads are still running: only a new process is the library's again.
                stuck_reported = true;
                WriteDiag("GoW3: the exit did not finish; restarting the app");
                (void)EngineRecovery::Fail(static_cast<unsigned>(NativeGow3ReleaseFailed));
            }
            // Each call moves the threads it finds inside the game out of it and
            // returns 1 once none is left, so it is repeated until then. It may
            // take up to 200 ms: keep it off the thread that dispatches the
            // window. An unfinished save defers it without stopping anything.
            if (stop_attempt.valid() && stop_attempt.wait_for(0ms) == std::future_status::ready) {
                try { stop_accepted = stop_attempt.get() != 0; }
                catch (...) { stop_accepted = false; }
                next_stop_attempt = Clock::now() + 50ms;
            }
            if (stop_requested && !stop_accepted && !stop_attempt.valid() &&
                Clock::now() >= next_stop_attempt) {
                try {
                    stop_attempt = std::async(std::launch::async, [api] {
                        return api.stop();
                    });
                } catch (...) {
                    next_stop_attempt = Clock::now() + 50ms;
                }
            }
        }
        // No terminal request may overlap release/rearm. Keep pumping
        // until the in-flight request completes even if the guest returned.
        if (stop_attempt.valid()) {
            while (stop_attempt.wait_for(0ms) != std::future_status::ready) pump();
            try { stop_accepted = stop_attempt.get() != 0; }
            catch (...) { stop_accepted = false; }
        }
        // The OS handle is signaled only after the native worker exits.
        const int accepted = worker.accepted, status = worker.status;
        WriteDiag("GoW3: worker returned " + std::to_string(status) +
                  ", accepted=" + std::to_string(accepted));
        auto teardown = std::async(std::launch::async, [&] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Apartment { ~Apartment() { winrt::uninit_apartment(); } } apartment;
            const auto complete = [&](auto operation, const char* name) {
                unsigned pending = 0, last = ~0u;
                auto deadline = Clock::now() + 60s;
                do {
                    if (operation(&pending)) return true;
                    if (pending != last) {
                        WriteDiag(std::string{"GoW3: "} + name + " pending " + std::to_string(pending));
                        last = pending;
                        deadline = Clock::now() + 60s;
                    }
                    ::Sleep(50);
                } while (Clock::now() < deadline);
                return false;
            };
            return complete(api.release, "release") && complete(api.rearm, "rearm");
        });
        while (teardown.wait_for(0ms) != std::future_status::ready) pump();
        if (!teardown.get()) {
            WriteDiag("GoW3: teardown/rearm failed; host presenter must not resume");
            return NativeGow3ReleaseFailed;
        }
        WriteDiag("GoW3: release and rearm succeeded");
        // Process already queued CoreWindow work after the renderer has
        // released ownership and before the host creates a new presenter.
        try { window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent); }
        catch (...) { closed = true; }
        if (closed) return 0;
        // Negative runtime status denotes a contained native failure, not
        // a successful user-confirmed exit. The library owns failure UI.
        if (status < 0) return 2;
        // A requested stop must not conceal a positive loader error.
        // The engine reports successful pre-entry cancellation as zero.
        return (accepted && status == 0) ? RETURN_TO_LIBRARY : 2;
    } catch (...) {
        WriteDiag("GoW3: post-bind lifecycle failure; refusing library restoration");
        return NativeGow3ReleaseFailed;
    }
}
} // namespace Jadyx
