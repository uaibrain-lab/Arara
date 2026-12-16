// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <optional>
#include "jadyx/storage/atomic_file.h"

namespace Jadyx::Detroit {
namespace fs = std::filesystem;
inline constexpr std::string_view Revision = "15a9b07c0ac02fa0451af4c69fdda216717898d6";
inline constexpr std::string_view BootHash = "23e1b2e1ceb22da730c23f7757872a01f7b8913f68aa386352fa7b7710346419";
inline constexpr std::string_view RequestPrefix = "arara-detroit-v1\n";
inline fs::path GameRoot(const fs::path& local) { return local / "games" / "CUSA08344"; }
inline fs::path Boot(const fs::path& game) { return game / "GameBoot" / "boot-linked.bin"; }
inline fs::path Request(const fs::path& local) { return local / "ps4" / "launch.request"; }
inline fs::path SaveRoot(const fs::path& local, std::string_view profile) {
    return local / "ps4" / "profiles" / std::string(profile) / "CUSA08344";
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
inline bool Prepared(const fs::path& game) {
    return game.filename() == "CUSA08344" && Directory(game) && Directory(game / "GameBoot") &&
        File(Boot(game)) && File(game / "GameBoot" / "content.bin") && Directory(game / "GameData");
}
inline bool Staged(const fs::path& root) {
    const auto engine = root / "Engines" / "CUSA08344";
    return File(root / "Detroit-Native-Dependencies.json") && File(engine / "tlou-uwp-runtime.dll") &&
        File(engine / "vulkan_dzn.dll");
}
inline bool Candidate(std::string_view path) {
    // Both Windows and portable scan tests: accept only the exact suffix.
    std::string normalized(path);
    for (auto& c : normalized) if (c == '\\') c = '/';
    return normalized.ends_with("/CUSA08344/GameBoot/boot-linked.bin") ||
        normalized == "CUSA08344/GameBoot/boot-linked.bin";
}
inline bool Queue(const fs::path& local, std::string_view profile) {
    if (!ValidProfile(profile)) return false;
    std::error_code ec;
    // Refuse to overwrite a pending launch. An ordinary cold start consumes at most one.
    if (fs::exists(Request(local), ec) || ec) return false;
    return WriteFileAtomically(Request(local), std::string(RequestPrefix) + std::string(profile) + "\n");
}
inline bool Cancel(const fs::path& local) {
    std::error_code ec;
    fs::remove(Request(local), ec);
    return !ec;
}
inline std::optional<std::string> Consume(const fs::path& local) {
    const auto request = Request(local);
    if (!File(request)) { Cancel(local); return {}; }
    std::error_code ec;
    const auto size = fs::file_size(request, ec);
    if (ec || size > RequestPrefix.size() + 81) { Cancel(local); return {}; }
    auto bytes = ReadWholeFile(request);
    // Delete BEFORE boot, including malformed records. Never automatically replay a crash.
    if (!Cancel(local) || !bytes || !bytes->starts_with(RequestPrefix) || !bytes->ends_with('\n')) return {};
    const auto profile = bytes->substr(RequestPrefix.size(), bytes->size() - RequestPrefix.size() - 1);
    return ValidProfile(profile) ? std::optional<std::string>{profile} : std::nullopt;
}
} // namespace Jadyx::Detroit
