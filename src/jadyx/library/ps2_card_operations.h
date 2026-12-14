// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/ps2_local_files.h"
#include <chrono>
#include <windows.h>
#include <winrt/Windows.ApplicationModel.h>

namespace Jadyx {
inline bool CreateNativePs2Card(unsigned kind) {
    if (kind > 5) return false;
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if (!std::filesystem::is_regular_file(root / L"PS2-Native-Dependencies.json") ||
            !std::filesystem::is_regular_file(root / L"uaibrain_ps2_embedded.dll")) return false;
        // Keep the packaged module loaded for the process, as native_ps2.h does.
        static HMODULE module = LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll", 0);
        if (!module) return false;
        using CreateCard = int (*)(const wchar_t*, int);
        const auto create = reinterpret_cast<CreateCard>(GetProcAddress(module, "uaibrain_ps2_core_create_card_v2"));
        if (!create) return false;
        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
        const std::wstring name = L"Arara-" + std::to_wstring(stamp) + L".ps2";
        // Never deliberately reuse a name already in the local card directory.
        if (std::filesystem::exists(Ps2LocalRoot()/L"memcards"/name)) return false;
        return create(name.c_str(), static_cast<int>(kind)) != 0;
    } catch (...) { return false; }
}
inline bool BackupNativePs2Card(const std::string& source) {
    if (!SafePs2Filename(source)) return false;
    try {
        const std::filesystem::path root{
            winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path().c_str()};
        if (!std::filesystem::is_regular_file(root / L"PS2-Native-Dependencies.json") ||
            !std::filesystem::is_regular_file(root / L"uaibrain_ps2_embedded.dll")) return false;
        static HMODULE module = LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll", 0);
        if (!module) return false;
        using BackupCard = int (*)(const wchar_t*, const wchar_t*);
        const auto backup = reinterpret_cast<BackupCard>(GetProcAddress(module, "uaibrain_ps2_core_backup_card_v2"));
        if (!backup) return false;
        const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
        const std::wstring name = L"Arara-Backup-" + std::to_wstring(stamp) + L".ps2";
        if (std::filesystem::exists(Ps2LocalRoot()/L"memcards"/name)) return false;
        return backup(winrt::to_hstring(source).c_str(),name.c_str()) != 0;
    } catch (...) { return false; }
}
} // namespace Jadyx
