// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <set>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include "jadyx/library/gow3_dump.h"

namespace Jadyx {
/// Launch path the library returns to run the firmware's Mii editor instead of a game.
inline constexpr std::string_view MiiEditorLaunch = "jadyx:mii-editor";

// Stable platform tags for catalog and storage routing, independent of guest title IDs.
enum class GamePlatform : std::uint8_t { Switch = 0, PS2 = 1, Xbox360 = 2, NativePort = 3 };

enum class MediaKind : std::uint8_t { Unknown, SwitchPackage, PS2Disc, Xbox360Executable, AmbiguousDisc, Xbox360Disc, NativePortExecutable };

// Extension-only recognition is a candidate, never a claim that a file is valid or playable.
constexpr MediaKind ClassifyMediaExtension(std::string_view ext) {
    if (ext == ".nsp" || ext == ".xci" || ext == ".nro" || ext == ".nsz" ||
        ext == ".xcz" || ext == ".nca") return MediaKind::SwitchPackage;
    if (ext == ".chd") return MediaKind::PS2Disc;
    if (ext == ".xex") return MediaKind::Xbox360Executable;
    if (ext == ".iso") return MediaKind::AmbiguousDisc;
    return MediaKind::Unknown;
}

// Classify the filename only, including token-scoped USB paths. Do not guess ISO platform.
inline MediaKind ClassifyMediaPath(std::string_view path) {
    const auto separator = path.find_last_of("/\\");
    std::string filename{path.substr(separator == std::string_view::npos ? 0 : separator + 1)};
    std::transform(filename.begin(), filename.end(), filename.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    // eboot.bin is only a native-port candidate; the local scanner validates its SFO.
    if (filename == "eboot.bin") return MediaKind::NativePortExecutable;
    const auto dot = path.find_last_of('.');
    if (dot == std::string_view::npos ||
        (separator != std::string_view::npos && dot < separator)) return MediaKind::Unknown;
    std::string ext{path.substr(dot)};
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    const auto kind = ClassifyMediaExtension(ext);
    if (kind != MediaKind::AmbiguousDisc) return kind;
    // An explicit filename suffix persists the user's platform choice across
    // internal/USB scans. Bare .iso is never guessed from the file extension.
    std::string name{path.substr(separator == std::string_view::npos ? 0 : separator + 1)};
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if (name.size() > 8 && name.ends_with(".ps2.iso")) return MediaKind::PS2Disc;
    if (name.size() > 9 && name.ends_with(".x360.iso")) return MediaKind::Xbox360Disc;
    return kind;
}

inline GamePlatform PlatformForMedia(MediaKind kind) {
    switch (kind) {
    case MediaKind::NativePortExecutable: return GamePlatform::NativePort;
    case MediaKind::PS2Disc: return GamePlatform::PS2;
    case MediaKind::Xbox360Disc:
    case MediaKind::Xbox360Executable: return GamePlatform::Xbox360;
    default: return GamePlatform::Switch;
    }
}

inline bool IsForeignMedia(MediaKind kind) {
    return kind == MediaKind::PS2Disc || kind == MediaKind::Xbox360Executable ||
           kind == MediaKind::Xbox360Disc || kind == MediaKind::AmbiguousDisc ||
           kind == MediaKind::NativePortExecutable;
}

struct LibraryEntry {
    std::filesystem::path relative_path;
    std::wstring name;
    std::wstring developer;
    std::vector<unsigned char> icon;
    bool metadata_loaded{}; ///< Title and icon requested for the visible window.
    bool title_loaded{};    ///< Title and developer known (from the game or the cache).
    std::string launch_path; // Absolute internal path or token-scoped external identity.
    std::wstring source_name;
    std::uint64_t program_id{};              ///< Known with the title; 0 for homebrew.
    std::array<std::uint8_t, 8> build_id{}; ///< The main module's, as cheat files are named.
    std::wstring display_version; ///< Effective NACP version, e.g. 2.0.0.
    std::wstring pulse_saved; ///< When the kept Pulse session was saved; empty without one.
    bool pulse_current{};     ///< That session is of a Pulse version this build reads.
    std::uint64_t play_seconds{}; ///< Time played (play_history.h); counted only with play time on.
    std::int64_t last_played{};   ///< Unix seconds of the last launch; 0 = never played.
    std::int64_t added{};         ///< Unix seconds the file arrived (its creation); 0 = unknown.
    bool pinned{};                ///< Pinned by the player (favorites.h).
    GamePlatform platform{GamePlatform::Switch}; ///< Existing catalog entries remain Switch.
};
/// The extensions the library lists, lower case with the dot: packages (also compressed),
/// homebrew, and a loose program NCA.
inline bool IsGameExtension(std::string_view ext) {
    // Keep the native Switch scanner unchanged until non-Switch import and dispatch are wired.
    return ClassifyMediaExtension(ext) == MediaKind::SwitchPackage;
}

// Catalog candidates are wider than Switch-specific upload/import formats.
inline bool IsCatalogExtension(std::string_view ext) {
    const auto kind = ClassifyMediaExtension(ext);
    return kind == MediaKind::SwitchPackage || kind == MediaKind::PS2Disc ||
           kind == MediaKind::Xbox360Executable;
}

inline bool IsCatalogMedia(MediaKind kind) {
    return kind == MediaKind::SwitchPackage || kind == MediaKind::PS2Disc ||
           kind == MediaKind::Xbox360Executable || kind == MediaKind::Xbox360Disc;
}

inline void SetCatalogPlatform(LibraryEntry& entry, MediaKind kind) {
    entry.platform = PlatformForMedia(kind);
    if (kind == MediaKind::NativePortExecutable) {
        entry.name = L"God of War III Remastered";
        entry.developer = L"Santa Monica Studio";
        entry.title_loaded = true;
        return;
    }
    if (kind == MediaKind::PS2Disc || kind == MediaKind::Xbox360Executable ||
        kind == MediaKind::Xbox360Disc) {
        entry.developer = kind == MediaKind::PS2Disc ? L"PlayStation 2" : L"Xbox 360";
        entry.title_loaded = true; // Filename fallback until a real metadata reader is linked.
    }
}

/// Drops the NCAs of an extracted package or firmware from entries[first..]: their folder carries
/// a .cnmt.nca, and its parts are not games one by one. Scans only see names, never contents.
template <typename Entry> void DropPackageParts(std::vector<Entry>& entries, std::size_t first = 0) {
    const auto lower = [](std::string text) {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    };
    std::set<std::filesystem::path> packages;
    for (auto i = first; i < entries.size(); ++i)
        if (lower(entries[i].relative_path.filename().string()).ends_with(".cnmt.nca"))
            packages.insert(entries[i].relative_path.parent_path());
    if (packages.empty()) return;
    entries.erase(std::remove_if(entries.begin() + static_cast<std::ptrdiff_t>(first), entries.end(), [&](const Entry& e) {
        return lower(e.relative_path.extension().string()) == ".nca" && packages.contains(e.relative_path.parent_path());
    }), entries.end());
}

struct LibraryScan {
    std::vector<LibraryEntry> entries;
    std::string error;
    bool limited{};
    bool missing_root{}; ///< The internal games folder does not exist.
};

// Only enumerate names: never open multi-gigabyte containers during a scan.
// Skip links, cap traversal, and tolerate inaccessible entries in the sandbox.
inline LibraryScan ScanGameLibrary(const std::filesystem::path& root,
                                   std::stop_token stop = {}) {
    LibraryScan result;
    std::error_code ec;
    if (!std::filesystem::is_directory(root, ec)) {
        // Not an error by itself: games can all live in external folders.
        result.missing_root = true;
        if (ec) result.error = ec.message();
        return result;
    }
    auto it = std::filesystem::recursive_directory_iterator{
        root, std::filesystem::directory_options::skip_permission_denied, ec};
    const auto end = std::filesystem::recursive_directory_iterator{};
    unsigned visited = 0;
    for (; !ec && it != end && !stop.stop_requested(); it.increment(ec)) {
        if (++visited > 10000) {
            result.limited = true;
            break;
        }
        const auto status = it->symlink_status(ec);
        if (ec) break;
        if (std::filesystem::is_symlink(status)) {
            it.disable_recursion_pending();
            continue;
        }
        if (it.depth() >= 4) it.disable_recursion_pending();
        if (!std::filesystem::is_regular_file(status)) continue;
        const auto encoded = it->path().filename().u8string();
        const auto kind = ClassifyMediaPath(std::string{encoded.begin(), encoded.end()});
        // USB/token paths need a separate broker-backed validator; do not list generic eboot.bin there.
        if (kind == MediaKind::NativePortExecutable) {
            if (!IsGow3Dump(it->path())) continue;
        } else if (!IsCatalogMedia(kind)) continue;
        LibraryEntry entry{it->path().lexically_relative(root), it->path().stem().wstring()};
        SetCatalogPlatform(entry, kind);
        result.entries.push_back(std::move(entry));
    }
    DropPackageParts(result.entries);
    if (ec) result.error = ec.message();
    std::sort(result.entries.begin(), result.entries.end(), [](const auto& a, const auto& b) {
        return a.relative_path < b.relative_path;
    });
    return result;
}

// A rescan after a storage job finds mostly the same dumps: give them back the titles already
// read, so neither the grid nor the portal goes blank while one game's metadata is read again.
// Icons are not kept: the visible window reloads them from the cache.
inline void KeepKnownTitles(const std::vector<LibraryEntry>& known, std::vector<LibraryEntry>& entries) {
    for (auto& entry : entries) {
        const auto found = std::find_if(known.begin(), known.end(),
            [&](const auto& k) { return k.title_loaded && k.launch_path == entry.launch_path; });
        if (found == known.end()) continue;
        entry.name = found->name;
        entry.developer = found->developer;
        entry.display_version = found->display_version;
        entry.program_id = found->program_id;
        entry.build_id = found->build_id;
        entry.title_loaded = true;
    }
}
} // namespace Jadyx
