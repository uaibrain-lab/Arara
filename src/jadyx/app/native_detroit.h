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
#ifdef ARARA_PS4_ENABLED
#include <openssl/sha.h>
#ifdef ARARA_ACHIEVEMENTS_ENABLED
#include "jadyx/achievements/achievement_runtime.h"
#endif
#endif
namespace Jadyx {
inline bool NativePs4Candidate(std::string_view path) { return PS4::Candidate(path); }
inline std::filesystem::path Ps4Local() {
    return std::filesystem::path{winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()};
}
inline std::filesystem::path Ps4Installed() {
    return std::filesystem::path{winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
}
inline bool NativePs4Staged(std::string_view path) {
#ifdef ARARA_PS4_ENABLED
    try { const auto* title = PS4::CandidateTitle(path); return title && PS4::Staged(Ps4Installed(), *title); } catch (...) {}
#endif
    return false;
}
inline bool NativePs4Prepared(std::string_view path) {
#ifdef ARARA_PS4_ENABLED
    try {
        const auto* title = PS4::CandidateTitle(path);
        if (!title) return false;
        const auto game = PS4::GameRoot(Ps4Local(), *title);
        const auto candidate = std::filesystem::path{winrt::to_hstring(path).c_str()};
        // The initial integration intentionally accepts only the internal prepared folder.
        return candidate == PS4::Boot(game, *title) && PS4::Prepared(game, *title);
    } catch (...) {}
#endif
    (void)path;
    return false;
}
#ifdef ARARA_PS4_ENABLED
inline bool VerifyPs4Hash(const std::filesystem::path& path, std::string_view expected) {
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
    return hex == expected;
}
inline bool VerifyPs4Prepared(std::string_view path) {
    const auto* title = PS4::CandidateTitle(path);
    if (!title || !NativePs4Prepared(path)) return false;
    const auto game = PS4::GameRoot(Ps4Local(), *title);
    const auto boot = PS4::BootFolder(game, *title);
    if (!VerifyPs4Hash(PS4::Boot(game, *title), title->boot_hash)) return false;
    return title->abi != 2 || (VerifyPs4Hash(boot / "boot-memory.bin", PS4::BloodborneMemoryHash) &&
        VerifyPs4Hash(boot / "patches.bin", PS4::BloodbornePatchHash) &&
        VerifyPs4Hash(boot / "patches-540p.bin", PS4::BloodbornePatchHash));
}
#endif
inline bool RequestPs4Restart(const winrt::Windows::UI::Core::CoreWindow& window,
                                  std::string_view path) {
#ifdef ARARA_PS4_ENABLED
    const auto* title = PS4::CandidateTitle(path);
    if (!title || !NativePs4Staged(path) || !NativePs4Prepared(path)) return false;
    const auto root = Ps4Local();
    try {
        std::string profile = "default";
#ifdef ARARA_ACHIEVEMENTS_ENABLED
        AchievementView::Runtime runtime;
        const auto active = runtime.store.active_profile();
        if (!active) return false;
        profile = *active;
#endif
        if (!PS4::Queue(root, profile, *title)) return false;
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
        PS4::Cancel(root);
        WriteDiag("PS4: restart denied or timed out");
    } catch (...) { PS4::Cancel(root); }
#else
    (void)window; (void)path;
#endif
    return false;
}
} // namespace Jadyx
