// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <optional>
#include "jadyx/storage/atomic_file.h"

// The name of this header is retained for the first experimental integration.
namespace Jadyx::PS4 {
namespace fs = std::filesystem;
inline constexpr std::string_view Revision = "15a9b07c0ac02fa0451af4c69fdda216717898d6";
struct Title {
    std::string_view id;
    std::wstring_view name, developer, version;
    std::string_view boot_folder, data_folder, runtime, boot_hash;
    unsigned abi;
};
// These are the exact prepared-image recipes in the pinned XStation host,
// not a general PS4 emulator compatibility list.
inline constexpr Title Titles[] = {
    {"CUSA08344", L"Detroit: Become Human", L"Quantic Dream", L"1.00", "GameBoot", "GameData",
        "tlou-uwp-runtime.dll", "23e1b2e1ceb22da730c23f7757872a01f7b8913f68aa386352fa7b7710346419", 1},
    {"CUSA00552", L"The Last of Us Remastered", L"Naughty Dog", L"1.00", "GameBoot", "GameData",
        "tlou-uwp-runtime.dll", "783f6955f13831ae0f04f350dbed99d782239e91309efcb3a577c05737cdc439", 1},
    {"CUSA07408", L"God of War (2018)", L"Santa Monica Studio", L"1.35", "GameBoot", "GameData",
        "tlou-uwp-runtime.dll", "5b5622f78e551a88c48b2367e81a98edbc0de7478c0ac959c1ba97160dccd625", 1},
    {"CUSA02343", L"Uncharted: The Nathan Drake Collection", L"Naughty Dog / Bluepoint Games", L"1.00",
        "GameBoot", "GameData", "tlou-uwp-runtime.dll", "f05237186c2b4d25ca23bc1cc1ab7301d19efcba3a4e35b2664331479f20107c", 1},
    {"CUSA00900", L"Bloodborne", L"FromSoftware", L"1.09", "GameBoot109", "GameData109",
        "bb-uwp-runtime.dll", "b5cb1da3a15bb853c2adbc9ef03d7d8058f729b247a0646370cf61f056398e1d", 2},
};
inline constexpr std::string_view BloodborneMemoryHash = "606d17d1a82cab5a07cff3c3e89d81b588229b4ebf069a9d07720b5445834352";
inline constexpr std::string_view BloodbornePatchHash = "3bcde5d4485ba7b129550243740d3c377572669c6c7e8a6aa9d7d9ca2db7cd6f";
inline constexpr std::string_view RequestPrefix = "arara-ps4-v2\n";
inline constexpr const Title* FindTitle(std::string_view id) {
    for (const auto& title : Titles) if (title.id == id) return &title;
    return nullptr;
}
inline fs::path GameRoot(const fs::path& local, const Title& title) { return local / "games" / std::string(title.id); }
inline fs::path BootFolder(const fs::path& game, const Title& title) { return game / std::string(title.boot_folder); }
inline fs::path Boot(const fs::path& game, const Title& title) { return BootFolder(game, title) / "boot-linked.bin"; }
inline fs::path Request(const fs::path& local) { return local / "ps4" / "launch.request"; }
inline fs::path SaveRoot(const fs::path& local, std::string_view profile, const Title& title) {
    return local / "ps4" / "profiles" / std::string(profile) / std::string(title.id);
}
inline bool ValidProfile(std::string_view s) {
    if (s.empty() || s.size() > 80) return false;
    for (const char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || c == '{' || c == '}')) return false;
    return true;
}
inline bool Directory(const fs::path& path) {
    std::error_code ec;
    return fs::is_directory(fs::symlink_status(path, ec)) && !ec;
}
inline bool File(const fs::path& path) {
    std::error_code ec;
    return fs::is_regular_file(fs::symlink_status(path, ec)) && !ec && fs::file_size(path, ec) > 0 && !ec;
}
inline bool Prepared(const fs::path& game, const Title& title) {
    const auto boot = BootFolder(game, title);
    if (game.filename() != std::string(title.id) || !Directory(game) || !Directory(boot) ||
        !File(Boot(game, title)) || !File(boot / "content.bin") || !Directory(game / std::string(title.data_folder)))
        return false;
    // Bloodborne 1.09's guarded-memory image and both locally prepared patch
    // inputs are mandatory. Do not substitute base-game data or bundle them.
    return title.abi != 2 || (File(boot / "boot-memory.bin") && File(boot / "patches.bin") &&
        File(boot / "patches-540p.bin"));
}
inline bool Staged(const fs::path& root, const Title& title) {
    const auto engine = root / "Engines" / std::string(title.id);
    return Directory(engine) && File(root / "PS4-Native-Dependencies.json") &&
        File(engine / "Arara-Native-Dependencies.json") &&
        File(engine / std::string(title.runtime)) && File(engine / "vulkan_dzn.dll");
}
inline const Title* CandidateTitle(std::string_view path) {
    std::string normalized(path);
    for (auto& c : normalized) if (c == '\\') c = '/';
    for (const auto& title : Titles) {
        const auto suffix = std::string(title.id) + "/" + std::string(title.boot_folder) + "/boot-linked.bin";
        if (normalized == suffix || normalized.ends_with("/" + suffix)) return &title;
    }
    return nullptr;
}
inline bool Candidate(std::string_view path) { return CandidateTitle(path) != nullptr; }
struct Launch { std::string profile; const Title* title; };
inline bool Queue(const fs::path& local, std::string_view profile, const Title& title) {
    if (!ValidProfile(profile) || FindTitle(title.id) != &title) return false;
    std::error_code ec;
    if (fs::exists(Request(local), ec) || ec) return false;
    return WriteFileAtomically(Request(local), std::string(RequestPrefix) + std::string(title.id) + "\n" +
        std::string(profile) + "\n");
}
inline bool Cancel(const fs::path& local) {
    std::error_code ec;
    fs::remove(Request(local), ec);
    return !ec;
}
inline std::optional<Launch> Consume(const fs::path& local) {
    const auto request = Request(local);
    if (!File(request)) { Cancel(local); return {}; }
    std::error_code ec;
    const auto size = fs::file_size(request, ec);
    if (ec || size > RequestPrefix.size() + 10 + 81) { Cancel(local); return {}; }
    auto bytes = ReadWholeFile(request);
    // Delete before boot, including malformed records. Never replay a crash.
    if (!Cancel(local) || !bytes || !bytes->starts_with(RequestPrefix) || !bytes->ends_with('\n')) return {};
    const auto start = RequestPrefix.size();
    const auto separator = bytes->find('\n', start);
    if (separator == std::string::npos || separator >= bytes->size() - 1) return {};
    const auto* title = FindTitle(std::string_view(*bytes).substr(start, separator - start));
    const auto profile = bytes->substr(separator + 1, bytes->size() - separator - 2);
    if (!title || !ValidProfile(profile)) return {};
    return Launch{profile, title};
}
} // namespace Jadyx::PS4
