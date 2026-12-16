// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/ps4/detroit_launch.h"
#include "jadyx/app/boot_diag.h"
#include <chrono>
#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.UI.Core.h>
#ifdef ARARA_DETROIT_ENABLED
#include <openssl/sha.h>
#ifdef ARARA_ACHIEVEMENTS_ENABLED
#include "jadyx/achievements/achievement_runtime.h"
#endif
#endif
namespace Jadyx {
inline bool NativeDetroitCandidate(std::string_view path) { return Detroit::Candidate(path); }
inline std::filesystem::path DetroitLocal() {
    return std::filesystem::path{winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()};
}
inline std::filesystem::path DetroitInstalled() {
    return std::filesystem::path{winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
}
inline bool NativeDetroitStaged() {
#ifdef ARARA_DETROIT_ENABLED
    try { return Detroit::Staged(DetroitInstalled()); } catch (...) {}
#endif
    return false;
}
inline bool NativeDetroitPrepared(std::string_view path) {
#ifdef ARARA_DETROIT_ENABLED
    try {
        const auto game = Detroit::GameRoot(DetroitLocal());
        const auto candidate = std::filesystem::path{winrt::to_hstring(path).c_str()};
        // The initial integration intentionally accepts only the internal prepared folder.
        return candidate == Detroit::Boot(game) && Detroit::Prepared(game);
    } catch (...) {}
#endif
    (void)path;
    return false;
}
#ifdef ARARA_DETROIT_ENABLED
inline bool VerifyDetroitBoot(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    SHA256_CTX ctx{};
    if (SHA256_Init(&ctx) != 1) return false;
    char buffer[64 * 1024];
    while (in.read(buffer, sizeof(buffer)) || in.gcount()) {
        if (SHA256_Update(&ctx, buffer, static_cast<std::size_t>(in.gcount())) != 1) return false;
    }
    if (!in.eof() || in.bad()) return false;
    unsigned char digest[SHA256_DIGEST_LENGTH]{};
    if (SHA256_Final(digest, &ctx) != 1) return false;
    std::string hex;
    for (auto byte : digest) { hex += "0123456789abcdef"[byte >> 4]; hex += "0123456789abcdef"[byte & 15]; }
    return hex == Detroit::BootHash;
}
#endif
inline bool RequestDetroitRestart(const winrt::Windows::UI::Core::CoreWindow& window,
                                  std::string_view path) {
#ifdef ARARA_DETROIT_ENABLED
    if (!NativeDetroitStaged() || !NativeDetroitPrepared(path)) return false;
    const auto root = DetroitLocal();
    try {
        std::string profile = "default";
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        AchievementView::Runtime runtime;
        const auto active = runtime.store.active_profile();
        if (!active) return false;
        profile = *active;
#endif
        if (!Detroit::Queue(root, profile)) return false;
        using namespace winrt::Windows::ApplicationModel::Core;
        using namespace winrt::Windows::Foundation;
        using namespace winrt::Windows::UI::Core;
        auto restart = CoreApplication::RequestRestartAsync(L"");
        // This operation is initiated on the UI thread. Keep pumping, never use blocking get().
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        while (restart.Status() == AsyncStatus::Started && std::chrono::steady_clock::now() < deadline) {
            window.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessAllIfPresent);
            Sleep(10);
        }
        if (restart.Status() == AsyncStatus::Completed &&
            restart.GetResults() == AppRestartFailureReason::RestartPending) return true;
        if (restart.Status() == AsyncStatus::Started) restart.Cancel();
        Detroit::Cancel(root);
        WriteDiag("Detroit: restart denied or timed out");
    } catch (...) { Detroit::Cancel(root); }
#else
    (void)window; (void)path;
#endif
    return false;
}
} // namespace Jadyx
