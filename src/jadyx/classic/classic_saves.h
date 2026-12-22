// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A classic game's saves, as the Portal's pencil shows them: the battery save or memory cards the
// core writes beside the game's name in the console's save folder, and the states Arara keeps in the
// game's own folder (classic_states.h). The PSP, the GameCube, the Wii and the Dreamcast keep one
// memory for every game: their saves are the console's whole folder, and nothing there is deleted
// for one game.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "jadyx/classic/classic_systems.h"

namespace Jadyx::Classic {

/// The emulator keeps one memory card or one save folder for all of the console's games.
inline bool SharedSaves(System system) {
    return system == System::Psp || system == System::GameCube || system == System::Dreamcast;
}

/// The name a game's saves start with: its file's name without the last extension, as the core
/// and the states folder use it ("Crash.ps1.bin" -> "Crash.ps1").
inline std::string SaveStem(std::string_view launch_path) {
    const auto slash = launch_path.find_last_of("/\\");
    auto name = launch_path.substr(slash == std::string_view::npos ? 0 : slash + 1);
    const auto dot = name.find_last_of('.');
    return std::string{dot == std::string_view::npos || dot == 0 ? name : name.substr(0, dot)};
}

inline std::string PathText(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {reinterpret_cast<const char*>(text.data()), text.size()};
}

struct SaveFile {
    std::filesystem::path path;
    std::string name;      ///< As shown and zipped.
    std::uint64_t bytes{};
    std::int64_t modified{}; ///< Seconds since 1970, 0 when unknown.
};
struct GameSaves {
    bool shared{};
    std::vector<SaveFile> battery; ///< The core's: battery save, memory cards (the whole folder when shared).
    std::vector<SaveFile> states;  ///< Arara's state files, with their pictures.
};

inline std::int64_t ModifiedSeconds(const std::filesystem::path& path) {
    std::error_code ec;
    const auto time = std::filesystem::last_write_time(path, ec);
    if (ec) return 0;
    const auto system = std::chrono::clock_cast<std::chrono::system_clock>(time);
    return std::chrono::duration_cast<std::chrono::seconds>(system.time_since_epoch()).count();
}

/// `root` is the classic consoles' folder (LocalState/classic); `game_folder` the states' one.
inline GameSaves FindSaves(const std::filesystem::path& root, const SystemInfo& info, std::string_view launch_path,
                           const std::filesystem::path& game_folder) {
    namespace fs = std::filesystem;
    GameSaves found;
    found.shared = SharedSaves(info.system);
    const auto stem = SaveStem(launch_path);
    const auto folder = root / "saves" / fs::path{std::u8string{info.id.begin(), info.id.end()}};
    std::error_code ec;
    const auto add = [](std::vector<SaveFile>& list, const fs::path& path, std::string name) {
        std::error_code size_ec;
        const auto bytes = fs::file_size(path, size_ec);
        list.push_back({path, std::move(name), size_ec ? 0 : bytes, ModifiedSeconds(path)});
    };
    if (found.shared) {
        for (fs::recursive_directory_iterator it{folder, ec}, end; !ec && it != end; it.increment(ec)) {
            std::error_code type_ec;
            if (it->is_regular_file(type_ec)) add(found.battery, it->path(), PathText(it->path().lexically_relative(folder)));
        }
    } else {
        for (fs::directory_iterator it{folder, ec}, end; !ec && it != end; it.increment(ec)) {
            std::error_code type_ec;
            if (!it->is_regular_file(type_ec)) continue;
            const auto name = PathText(it->path().filename());
            // "Game.srm", "Game_1.mcd": the game's name and then its own part.
            if (name.size() > stem.size() && name.starts_with(stem) && (name[stem.size()] == '.' || name[stem.size()] == '_'))
                add(found.battery, it->path(), name);
        }
    }
    ec.clear();
    for (fs::directory_iterator it{game_folder, ec}, end; !ec && it != end; it.increment(ec)) {
        std::error_code type_ec;
        const auto name = PathText(it->path().filename());
        if (it->is_regular_file(type_ec) && name.starts_with("state-")) add(found.states, it->path(), name);
    }
    const auto by_name = [](const SaveFile& a, const SaveFile& b) { return a.name < b.name; };
    std::sort(found.battery.begin(), found.battery.end(), by_name);
    std::sort(found.states.begin(), found.states.end(), by_name);
    return found;
}

/// Where a save sent from the Portal goes: the game's name, then the file's own part. "Crash.srm"
/// and "anything.srm" both become "<game>.srm"; "Card_1.mcd" becomes "<game>_1.mcd". Empty for a
/// name that is no save.
inline std::string IncomingSaveName(std::string_view stem, std::string_view uploaded) {
    const auto slash = uploaded.find_last_of("/\\");
    uploaded = uploaded.substr(slash == std::string_view::npos ? 0 : slash + 1);
    const auto dot = uploaded.find_last_of('.');
    if (stem.empty() || dot == std::string_view::npos || dot == 0 || dot + 1 == uploaded.size()) return {};
    std::string extension{uploaded.substr(dot)};
    for (auto& c : extension) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    if (extension.size() > 6 || extension.find_first_not_of(".abcdefghijklmnopqrstuvwxyz0123456789") != std::string::npos) return {};
    // A card number, as the cores write them, stays.
    const auto base = uploaded.substr(0, dot);
    std::string part;
    if (base.size() >= 2 && base[base.size() - 2] == '_' && base.back() >= '0' && base.back() <= '9')
        part = std::string{base.substr(base.size() - 2)};
    return std::string{stem} + part + extension;
}

} // namespace Jadyx::Classic
