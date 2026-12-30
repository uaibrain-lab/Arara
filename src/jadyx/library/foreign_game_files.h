// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Files of the games Eden does not own: deleting a PS2 disc image or the God of War III folder,
// and reading the saves the GoW III engine keeps. Standard library only, so it is tested on any
// system. Callers run it from the library's storage worker, with no game running.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#include "jadyx/library/disc_list.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/gow3_dump.h"

namespace Jadyx {

/// `relative` stays inside the folder it is joined to, and names something in it.
inline bool InsideGames(const std::filesystem::path& relative) {
    const auto normal = relative.lexically_normal();
    return !normal.empty() && normal.is_relative() && !normal.has_root_name() && *normal.begin() != ".." && normal != ".";
}

/// Removes the folders a deletion left empty, up to (not including) `root`.
inline void RemoveEmptyParents(const std::filesystem::path& root, std::filesystem::path folder) {
    std::error_code ec;
    for (; folder != root && InsideGames(folder.lexically_relative(root)); folder = folder.parent_path())
        if (!std::filesystem::remove(folder, ec)) break;
}

/// Deletes one disc image. Memory cards are elsewhere and stay. Returns an error word.
inline std::string RemoveDiscImage(const std::filesystem::path& root, const std::filesystem::path& relative) {
    namespace fs = std::filesystem;
    if (!InsideGames(relative)) return "game";
    const auto file = root / relative;
    const auto name = file.filename().u8string();
    if (ClassifyMediaPath(std::string{name.begin(), name.end()}) != MediaKind::PS2Disc) return "game";
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(file, ec)) || ec || !fs::remove(file, ec)) return "game";
    RemoveEmptyParents(root, file.parent_path());
    return {};
}

/// A classic game that is one file: a cartridge, a PBP, a CDI or a CHD. A CUE, CCD, GDI or M3U names
/// other files (its tracks, its discs), so the portal does not delete those.
inline bool ClassicSingleFile(std::string_view path) {
    const auto ext = Classic::Lower(Classic::ExtensionOf(path));
    return Classic::ForMediaPath(path) && ext != ".cue" && ext != ".ccd" && ext != ".m3u" && ext != ".gdi";
}

/// A classic disc in several files that has a folder to itself, as the Portal sends one: `relative`
/// (from the games folder) is its list, at least two folders deep ("ps1/<game>/<game>.cue"), and the
/// folder holds nothing but its lists and the files they name, with no folder inside. Its list is the
/// .m3u, or the folder's only list. Such a folder is the game, and is deleted whole.
inline bool ClassicDiscFolder(const std::filesystem::path& root, const std::filesystem::path& relative) {
    namespace fs = std::filesystem;
    if (!InsideGames(relative)) return false;
    const auto normal = relative.lexically_normal();
    if (std::distance(normal.begin(), normal.end()) < 3) return false;
    const auto own = normal.filename().u8string();
    const auto own_lower = DiscLower(std::string_view{reinterpret_cast<const char*>(own.data()), own.size()});
    if (!IsDiscListName(own_lower)) return false;
    const auto folder = root / normal.parent_path();
    std::error_code ec;
    std::vector<std::string> files, lists;
    std::vector<std::string> named;
    for (fs::directory_iterator it{folder, ec}, end; !ec && it != end; it.increment(ec)) {
        if (it->is_symlink(ec) || !it->is_regular_file(ec)) return false;
        const auto name = it->path().filename().u8string();
        const std::string text{name.begin(), name.end()};
        const auto lower = DiscLower(text);
        files.push_back(lower);
        if (!IsDiscListName(lower)) continue;
        lists.push_back(lower);
        std::ifstream in{it->path(), std::ios::binary};
        std::string body(64 * 1024, '\0');
        in.read(body.data(), static_cast<std::streamsize>(body.size()));
        body.resize(static_cast<std::size_t>(in.gcount()));
        for (auto& wanted : DiscListNames(text, body)) named.push_back(DiscLower(wanted));
        if (DiscExtension(lower) == ".ccd") named.push_back(lower.substr(0, lower.size() - 4) + ".sub");
    }
    if (ec || files.empty()) return false;
    if (DiscExtension(own_lower) != ".m3u" && lists.size() != 1) return false;
    // A LibCrypt subchannel goes with the list or the disc of its name.
    const auto companion_of = [&](const std::string& file) {
        const auto stem = DiscStem(file);
        return std::any_of(files.begin(), files.end(), [&](const std::string& other) {
            return &other != &file && !IsDiscCompanionName(other) && DiscStem(other) == stem;
        });
    };
    for (const auto& file : files)
        if (!IsDiscListName(file) && std::find(named.begin(), named.end(), file) == named.end() &&
            !(IsDiscCompanionName(file) && companion_of(file))) return false;
    return true;
}

/// Deletes one classic game's file (ClassicSingleFile), or the folder of a disc in several files
/// (ClassicDiscFolder), renamed into `trash` first where one is given; its saves and states stay.
/// Returns an error word.
inline std::string RemoveClassicRom(const std::filesystem::path& root, const std::filesystem::path& relative,
                                    const std::filesystem::path& trash = {}) {
    namespace fs = std::filesystem;
    if (!InsideGames(relative)) return "game";
    const auto file = root / relative;
    // A PlayStation CHD is told by its folder, so ask with the whole path.
    const auto whole = relative.generic_u8string();
    const std::string path{whole.begin(), whole.end()};
    std::error_code ec;
    if (!ClassicSingleFile(path) && Classic::ForMediaPath(path) && ClassicDiscFolder(root, relative)) {
        const auto folder = root / relative.lexically_normal().parent_path();
        auto doomed = folder;
        if (!trash.empty()) {
            fs::create_directories(trash, ec);
            doomed = trash / "removed-0";
            for (unsigned i = 1; fs::exists(doomed, ec) && i < 100; ++i) doomed = trash / ("removed-" + std::to_string(i));
            fs::rename(folder, doomed, ec); // A locked file stops it here, before anything is lost.
            if (ec) return "game";
        }
        fs::remove_all(doomed, ec);
        if (ec && doomed == folder) return "game";
        RemoveEmptyParents(root, folder.parent_path());
        return {};
    }
    if (!ClassicSingleFile(path) || !Classic::ForMediaPath(path)) return "game";
    if (!fs::is_regular_file(fs::symlink_status(file, ec)) || ec || !fs::remove(file, ec)) return "game";
    RemoveEmptyParents(root, file.parent_path());
    return {};
}

/// Deletes the dump folder that holds `eboot` (relative to `root`). Refuses the games folder itself
/// ("dump_root") and a folder that also holds another game ("dump_shared"). The folder is renamed
/// into `trash` first: a locked file stops the deletion before anything is lost, and the library
/// never sees half a dump. Returns an error word.
inline std::string RemoveDumpFolder(const std::filesystem::path& root, const std::filesystem::path& eboot,
                                    const std::filesystem::path& trash) {
    namespace fs = std::filesystem;
    if (!InsideGames(eboot) || !IsGow3Dump(root / eboot)) return "game";
    const auto relative = eboot.lexically_normal().parent_path();
    if (!InsideGames(relative)) return "dump_root";
    const auto folder = root / relative;
    std::error_code ec;
    for (fs::recursive_directory_iterator it{folder, ec}, end; !ec && it != end; it.increment(ec)) {
        if (it->is_symlink(ec)) { it.disable_recursion_pending(); continue; }
        if (!it->is_regular_file(ec)) continue;
        const auto name = it->path().filename().u8string();
        const auto kind = ClassifyMediaPath(std::string{name.begin(), name.end()});
        const bool other_dump = kind == MediaKind::NativePortExecutable && it->path().parent_path() != folder && IsGow3Dump(it->path());
        if (IsCatalogMedia(kind) || other_dump) return "dump_shared";
    }
    if (ec) return "game";
    fs::create_directories(trash, ec);
    auto doomed = trash / "removed-0";
    for (unsigned i = 1; fs::exists(doomed, ec) && i < 100; ++i) doomed = trash / ("removed-" + std::to_string(i));
    fs::rename(folder, doomed, ec);
    if (ec) return "game";
    fs::remove_all(doomed, ec); // Out of the library already; what is left goes with the next one.
    RemoveEmptyParents(root, folder.parent_path());
    return {};
}
/// Space an interrupted deletion still holds.
inline void EmptyDumpTrash(const std::filesystem::path& trash) {
    std::error_code ec;
    std::filesystem::remove_all(trash, ec);
}

struct Gow3Save {
    std::string id;                ///< "<user>/<title>/<slot>": never turned into a path, only compared.
    std::string title, subtitle, detail;
    std::int64_t modified{};       ///< Unix seconds, 0 when unknown.
    std::uint64_t bytes{};
    std::filesystem::path folder;  ///< What a backup holds: the committed save.
};

namespace Gow3SaveDetail {
/// Text the game wrote in a fixed field; nothing when it is not valid UTF-8.
inline std::string Text(const char* bytes, std::size_t capacity) {
    const std::string text{bytes, strnlen(bytes, capacity)};
    for (std::size_t i = 0; i < text.size();) {
        const auto c = static_cast<unsigned char>(text[i]);
        const std::size_t more = c < 0x80 ? 0 : c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xf0 && c < 0xf5 ? 3 : 9;
        if (more == 9 || i + more >= text.size()) return {};
        for (std::size_t n = 1; n <= more; ++n)
            if ((static_cast<unsigned char>(text[i + n]) & 0xc0) != 0x80) return {};
        const auto next = more ? static_cast<unsigned char>(text[i + 1]) : 0;
        if ((c == 0xe0 && next < 0xa0) || (c == 0xed && next > 0x9f) || (c == 0xf0 && next < 0x90) || (c == 0xf4 && next > 0x8f)) return {};
        i += more + 1;
    }
    return text;
}
inline bool Generation(std::string_view id) {
    return id.size() == 19 && id.starts_with("g-") && id[10] == '-' &&
           id.substr(2, 8).find_first_not_of("0123456789abcdef") == std::string_view::npos &&
           id.substr(11).find_first_not_of("0123456789abcdef") == std::string_view::npos;
}
inline std::string Utf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
inline void Describe(Gow3Save& save, const std::filesystem::path& meta, const std::filesystem::path& data) {
    namespace fs = std::filesystem;
    std::error_code ec;
    // OrbisSaveDataParam: title[128], subtitle[128], detail[1024].
    std::array<char, 1280> param{};
    std::ifstream in{meta / "param.bin", std::ios::binary};
    if (in.read(param.data(), param.size())) {
        save.title = Text(param.data(), 128);
        save.subtitle = Text(param.data() + 128, 128);
        save.detail = Text(param.data() + 256, 1024);
    }
    fs::file_time_type newest{fs::file_time_type::min()};
    for (fs::recursive_directory_iterator it{data, ec}, end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        save.bytes += it->file_size(ec);
        newest = (std::max)(newest, it->last_write_time(ec));
    }
    if (newest == fs::file_time_type::min()) return;
#ifdef _WIN32
    // 100 ns ticks since 1601. MSVC's own conversion wants the system's leap second table.
    save.modified = newest.time_since_epoch().count() / 10'000'000 - 11'644'473'600;
#else
    save.modified = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::file_clock::to_sys(newest).time_since_epoch()).count();
#endif
}
} // namespace Gow3SaveDetail

/// Every committed save under the engine's user folder, the newest first. Follows the engine's own
/// rule (runtime_save_generation.inc): the `current` marker is the only authority; without one, the
/// plain folder of an older version counts. Unfinished stages are never listed.
inline std::vector<Gow3Save> ListGow3Saves(const std::filesystem::path& user) {
    namespace fs = std::filesystem;
    using namespace Gow3SaveDetail;
    std::vector<Gow3Save> result;
    std::error_code ec;
    const auto folders = [](const fs::path& parent) {
        std::vector<fs::path> found;
        std::error_code error;
        for (fs::directory_iterator it{parent, error}, end; !error && it != end; it.increment(error))
            if (!it->is_symlink(error) && it->is_directory(error)) found.push_back(it->path());
        return found;
    };
    for (const auto& account : folders(user / "savedata")) for (const auto& title : folders(account)) {
        const auto prefix = Utf8(account.filename()) + "/" + Utf8(title.filename()) + "/";
        std::vector<std::string> marked;
        for (const auto& slot : folders(title / ".arara-save")) {
            std::ifstream in{slot / "current", std::ios::binary};
            if (!in) continue; // Never committed: the plain folder, if any, still counts.
            std::array<char, 32> text{};
            in.read(text.data(), text.size());
            const std::string generation{text.data(), static_cast<std::size_t>(in.gcount())};
            marked.push_back(Utf8(slot.filename()));
            if (!Generation(generation) || !fs::is_directory(slot / generation / "data", ec)) continue;
            Gow3Save save{.id = prefix + marked.back(), .folder = slot / generation};
            Describe(save, slot / generation / "meta", slot / generation / "data");
            result.push_back(std::move(save));
        }
        for (const auto& slot : folders(title)) {
            const auto name = Utf8(slot.filename());
            if (name == ".arara-save" || name.ends_with(".sce_sys") || std::find(marked.begin(), marked.end(), name) != marked.end()) continue;
            Gow3Save save{.id = prefix + name, .folder = slot};
            auto meta = slot;
            meta += ".sce_sys";
            Describe(save, meta, slot);
            result.push_back(std::move(save));
        }
    }
    // SaveDataMemory ("<title>.memory") has no slot of its own.
    std::erase_if(result, [](const auto& save) { return save.id.find(".memory/") != std::string::npos; });
    std::stable_sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.modified > b.modified; });
    return result;
}

} // namespace Jadyx
