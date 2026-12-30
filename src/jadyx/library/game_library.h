// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <stop_token>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include "jadyx/classic/classic_systems.h"
#include "jadyx/library/disc_list.h"
#include "jadyx/library/gow3_dump.h"

namespace Jadyx {
/// Launch path the library returns to run the firmware's Mii editor instead of a game.
inline constexpr std::string_view MiiEditorLaunch = "jadyx:mii-editor";

// Stable platform tags for catalog and storage routing, independent of guest title IDs.
enum class GamePlatform : std::uint8_t { Switch = 0, PS2 = 1, Xbox360 = 2, NativePort = 3, Classic = 4 };

enum class MediaKind : std::uint8_t { Unknown, SwitchPackage, PS2Disc, Xbox360Executable, AmbiguousDisc, Xbox360Disc, NativePortExecutable, Xbox360Package, ClassicRom };

// Extension-only recognition is a candidate, never a claim that a file is valid or playable.
constexpr MediaKind ClassifyMediaExtension(std::string_view ext) {
    if (ext == ".nsp" || ext == ".xci" || ext == ".nro" || ext == ".nsz" ||
        ext == ".xcz" || ext == ".nca") return MediaKind::SwitchPackage;
    if (ext == ".chd") return MediaKind::PS2Disc;
    if (ext == ".xex") return MediaKind::Xbox360Executable;
    if (ext == ".x360") return MediaKind::Xbox360Package; // One package, named by the player or the portal.
    if (ext == ".iso") return MediaKind::AmbiguousDisc;
    if (Classic::ForExtension(ext)) return MediaKind::ClassicRom; // NES, SNES, Game Boy... (classic_systems.h)
    return MediaKind::Unknown;
}

/// "<title>/<type>/<package>": where a console keeps its games (on demand, installed, Arcade, demos).
/// The package itself has no extension, so its folders are what tell it from any other file.
inline bool InGamePackageFolder(std::string_view path) {
    const auto step = [&path] {
        const auto at = path.find_last_of("/\\");
        const auto name = path.substr(at == std::string_view::npos ? 0 : at + 1);
        path = at == std::string_view::npos ? std::string_view{} : path.substr(0, at);
        return name;
    };
    const auto name = step(), type = step(), title = step();
    return !name.empty() && name.find('.') == std::string_view::npos &&
           (type == "00007000" || type == "00004000" || type == "000D0000" || type == "000d0000" || type == "00080000") &&
           title.size() == 8 && std::all_of(title.begin(), title.end(), [](unsigned char c) { return std::isxdigit(c) != 0; });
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
        (separator != std::string_view::npos && dot < separator))
        return InGamePackageFolder(path) ? MediaKind::Xbox360Package : MediaKind::Unknown;
    std::string ext{path.substr(dot)};
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    const auto kind = ClassifyMediaExtension(ext);
    if (kind == MediaKind::PS2Disc && ext == ".chd" && (Classic::IsPlayStationChd(path) || Classic::IsDreamcastChd(path) ||
                                                           Classic::IsSaturnPath(path) || Classic::IsPcEngineCdPath(path)))
        return MediaKind::ClassicRom;
    if (Classic::IsPspPath(path) || Classic::IsDolphinPath(path) || Classic::IsPlayStationBin(path)) return MediaKind::ClassicRom;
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

/// The consoles a bare .iso can be for, in the order the library asks, with the tag its name then
/// carries ("Game.ps2.iso"): ClassifyMediaPath and classic_systems.h read the same tags.
struct DiscConsole { std::string_view tag; std::wstring_view name; };
inline constexpr std::array<DiscConsole, 5> DiscConsoles{{{"ps2", L"PlayStation 2"}, {"x360", L"Xbox 360"},
                                                          {"psp", L"PSP"}, {"gc", L"GameCube"}, {"wii", L"Wii"}}};
/// The file's name with the console's tag before its extension; empty for a name without one.
inline std::string TaggedDiscName(std::string_view name, std::string_view tag) {
    const auto dot = name.find_last_of('.');
    if (dot == std::string_view::npos || dot == 0 || tag.empty()) return {};
    return std::string{name.substr(0, dot)} + "." + std::string{tag} + std::string{name.substr(dot)};
}

inline GamePlatform PlatformForMedia(MediaKind kind) {
    switch (kind) {
    case MediaKind::NativePortExecutable: return GamePlatform::NativePort;
    case MediaKind::PS2Disc: return GamePlatform::PS2;
    case MediaKind::Xbox360Disc:
    case MediaKind::Xbox360Package:
    case MediaKind::Xbox360Executable: return GamePlatform::Xbox360;
    case MediaKind::ClassicRom: return GamePlatform::Classic;
    default: return GamePlatform::Switch;
    }
}

inline bool IsForeignMedia(MediaKind kind) {
    return kind == MediaKind::PS2Disc || kind == MediaKind::Xbox360Executable ||
           kind == MediaKind::Xbox360Disc || kind == MediaKind::AmbiguousDisc ||
           kind == MediaKind::NativePortExecutable || kind == MediaKind::Xbox360Package ||
           kind == MediaKind::ClassicRom;
}

inline bool IsXbox360Media(MediaKind kind) { return PlatformForMedia(kind) == GamePlatform::Xbox360; }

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
    std::string disc_serial;      ///< PS2: the disc's serial; Xbox 360: the title id. Once read.
    std::wstring pulse_saved; ///< When the kept Pulse session was saved; empty without one.
    bool pulse_current{};     ///< That session is of a Pulse version this build reads.
    std::uint64_t play_seconds{}; ///< Time played (play_history.h); counted only with play time on.
    std::int64_t last_played{};   ///< Unix seconds of the last launch; 0 = never played.
    std::int64_t added{};         ///< Unix seconds the file arrived (its creation); 0 = unknown.
    bool pinned{};                ///< Pinned by the player (favorites.h).
    GamePlatform platform{GamePlatform::Switch}; ///< Existing catalog entries remain Switch.
};
// Presentation only: never use this label as a storage, save, cover or launch key.
inline std::wstring LibraryDisplayTitle(const LibraryEntry& entry) {
    std::wstring title = entry.name;
    if (entry.platform != GamePlatform::PS2 && entry.platform != GamePlatform::Xbox360 &&
        entry.platform != GamePlatform::Classic)
        return title;
    const auto trim = [](std::wstring& s) {
        while (!s.empty() && (s.back() == L' ' || s.back() == L'\t')) s.pop_back();
    };
    const auto lower = [](std::wstring s) {
        for (auto& c : s) if (c >= L'A' && c <= L'Z') c += L'a' - L'A';
        return s;
    };
    trim(title);
    // The scanner removes only the final extension, leaving the explicit ISO routing suffix.
    const auto strip_suffix = [&](std::wstring_view suffix) {
        if (lower(title).ends_with(suffix)) {
            title.resize(title.size() - suffix.size());
            trim(title);
            return true;
        }
        return false;
    };
    if (entry.platform == GamePlatform::PS2) {
        if (!strip_suffix(L".ps2.iso")) {
            strip_suffix(L".iso"); strip_suffix(L".ps2"); strip_suffix(L".chd");
        }
    } else if (entry.platform == GamePlatform::Classic) {
        // The stem of "<game>.ps1.chd", "<game>.saturn.cue"...
        strip_suffix(L".ps1"); strip_suffix(L".psx"); strip_suffix(L".saturn"); strip_suffix(L".pcecd");
    } else if (entry.platform == GamePlatform::Xbox360) {
        if (!strip_suffix(L".x360.iso")) {
            strip_suffix(L".iso"); strip_suffix(L".x360"); strip_suffix(L".xex");
        }
    }
    // Strip only recognized trailing release annotations, not arbitrary parenthetical subtitles.
    constexpr std::wstring_view tags[] = {
        L"usa", L"europe", L"japan", L"world", L"asia", L"australia", L"korea",
        L"brazil", L"uk", L"germany", L"france", L"spain", L"italy",
        L"greatest hits", L"platinum", L"essentials", L"ntsc-u", L"ntsc-j", L"pal"
    };
    while (!title.empty() && (title.back() == L')' || title.back() == L']')) {
        const auto open = title.find_last_of(title.back() == L')' ? L'(' : L'[');
        if (open == std::wstring::npos || open == 0 || title[open-1] != L' ') break;
        const auto tag = lower(title.substr(open+1, title.size()-open-2));
        if (std::find(std::begin(tags), std::end(tags), std::wstring_view{tag}) == std::end(tags)) break;
        title.resize(open);
        trim(title);
    }
    return title.empty() ? entry.name : title;
}

inline constexpr std::wstring_view LibraryPlatformLabel(GamePlatform platform) {
    switch (platform) {
    case GamePlatform::PS2: return L"PlayStation 2";
    case GamePlatform::Xbox360: return L"Xbox 360";
    case GamePlatform::NativePort: return L"God of War III"; // Its own port, by name: Arara emulates no PS4.
    case GamePlatform::Switch: return L"Nintendo Switch";
    case GamePlatform::Classic: return L"Clássicos";
    }
    return {};
}

/// The platform under a game's cover: a classic game's own console ("SNES", "Game Boy").
inline std::wstring_view LibraryPlatformLabel(const LibraryEntry& entry) {
    if (entry.platform == GamePlatform::Classic)
        if (const auto* info = Classic::ForMediaPath(entry.launch_path.empty() ? entry.relative_path.generic_string() : entry.launch_path))
            return info->short_name;
    return LibraryPlatformLabel(entry.platform);
}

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
           kind == MediaKind::Xbox360Executable || kind == MediaKind::ClassicRom;
}

inline bool IsCatalogMedia(MediaKind kind) {
    return kind == MediaKind::SwitchPackage || kind == MediaKind::PS2Disc ||
           IsXbox360Media(kind) || kind == MediaKind::ClassicRom;
}

inline void SetCatalogPlatform(LibraryEntry& entry, MediaKind kind) {
    entry.platform = PlatformForMedia(kind);
    if (kind == MediaKind::NativePortExecutable) {
        entry.name = L"God of War III Remastered";
        entry.developer = L"Santa Monica Studio";
        entry.title_loaded = true;
        return;
    }
    if (kind == MediaKind::ClassicRom) {
        // The file's name is the game's: these cartridges have no title of their own to read.
        const auto encoded = entry.relative_path.generic_u8string();
        if (const auto* info = Classic::ForMediaPath(std::string{encoded.begin(), encoded.end()}))
            entry.developer = std::wstring{info->name};
        entry.title_loaded = true;
        return;
    }
    if (kind == MediaKind::PS2Disc || IsXbox360Media(kind)) {
        entry.developer = kind == MediaKind::PS2Disc ? L"PlayStation 2" : L"Xbox 360";
        // The file's name until its own is read: an Xbox 360 game has an identity to read first.
        entry.title_loaded = kind == MediaKind::PS2Disc;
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

/// A game on several discs listed by an .m3u is that one entry: the discs it names, beside it, are not
/// listed as games of their own (`read` gives a list's text, from wherever the entries are).
template <typename Entry, typename Read>
void DropPlaylistDiscs(std::vector<Entry>& entries, const Read& read, std::size_t first = 0) {
    std::set<std::pair<std::filesystem::path, std::string>> discs;
    for (auto i = first; i < entries.size(); ++i) {
        const auto name = entries[i].relative_path.filename().u8string();
        const std::string text{name.begin(), name.end()};
        if (DiscExtension(DiscLower(text)) != ".m3u") continue;
        for (const auto& disc : DiscListNames(text, read(entries[i])))
            if (disc != text && disc.find_first_of("/\\") == std::string::npos)
                discs.insert({entries[i].relative_path.parent_path(), DiscLower(disc)});
    }
    if (discs.empty()) return;
    entries.erase(std::remove_if(entries.begin() + static_cast<std::ptrdiff_t>(first), entries.end(), [&](const Entry& e) {
        const auto name = e.relative_path.filename().u8string();
        return discs.contains({e.relative_path.parent_path(), DiscLower(std::string{name.begin(), name.end()})});
    }), entries.end());
}

struct LibraryScan {
    std::vector<LibraryEntry> entries;
    std::string error;
    bool limited{};
    bool missing_root{}; ///< The internal games folder does not exist.
    /// A folder the player has just chosen: what it brought. Nothing was chosen when empty.
    struct Added { unsigned games{}, saves{}; };
    std::optional<Added> added;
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
        // The data of an Xbox 360 package is its file's, which is listed beside it.
        if (std::filesystem::is_directory(status) && it->path().extension() == L".data") {
            it.disable_recursion_pending();
            continue;
        }
        // A folder that is a whole game is one entry: its thousands of files are not looked at, or
        // they would use up the traversal and hide the games that come after it.
        if (std::filesystem::is_directory(status)) {
            const auto eboot = it->path() / L"eboot.bin";
            std::error_code none;
            if (std::filesystem::is_regular_file(eboot, none) && IsGow3Dump(eboot)) {
                it.disable_recursion_pending();
                LibraryEntry entry{eboot.lexically_relative(root), eboot.stem().wstring()};
                SetCatalogPlatform(entry, MediaKind::NativePortExecutable);
                result.entries.push_back(std::move(entry));
            }
            continue;
        }
        if (!std::filesystem::is_regular_file(status)) continue;
        const auto encoded = it->path().lexically_relative(root).generic_u8string();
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
    DropPlaylistDiscs(result.entries, [&](const LibraryEntry& entry) {
        std::ifstream in{root / entry.relative_path, std::ios::binary};
        std::string text(64 * 1024, '\0'); // A list of discs is a few lines.
        in.read(text.data(), static_cast<std::streamsize>(text.size()));
        text.resize(static_cast<std::size_t>(in.gcount()));
        return text;
    });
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
        entry.disc_serial = found->disc_serial;
        entry.program_id = found->program_id;
        entry.build_id = found->build_id;
        entry.title_loaded = true;
    }
}
} // namespace Jadyx
