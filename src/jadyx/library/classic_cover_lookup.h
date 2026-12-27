// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Box art for the classic consoles, as RetroBat and RetroArch show it: libretro's thumbnail
// collection (github.com/libretro-thumbnails), one repository a console, each picture named for the
// game as the No-Intro and Redump sets name it ("Super Mario World (USA).png"). The library lists a
// console's box art once (GitHub's tree of the Named_Boxarts folder, kept for a week) and picks the
// name nearest the player's file: the same title with its tags, articles and punctuation set aside,
// then the region the file names, then the USA, World and European releases. Nothing here touches the
// network or the disk; uwp_library_metadata.cpp does.

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "jadyx/classic/classic_systems.h"

namespace Jadyx::ClassicCover {

/// The thumbnail repository of a console; a GameCube / Wii disc names which of the two.
inline std::string_view Repository(Classic::System system, bool wii = false) {
    using Classic::System;
    switch (system) {
    case System::Nes: return "Nintendo_-_Nintendo_Entertainment_System";
    case System::Snes: return "Nintendo_-_Super_Nintendo_Entertainment_System";
    case System::MegaDrive: return "Sega_-_Mega_Drive_-_Genesis";
    case System::MasterSystem: return "Sega_-_Master_System_-_Mark_III";
    case System::GameGear: return "Sega_-_Game_Gear";
    case System::GameBoy: return "Nintendo_-_Game_Boy";
    case System::GameBoyColor: return "Nintendo_-_Game_Boy_Color";
    case System::GameBoyAdvance: return "Nintendo_-_Game_Boy_Advance";
    case System::PlayStation: return "Sony_-_PlayStation";
    case System::Dreamcast: return "Sega_-_Dreamcast";
    case System::Psp: return "Sony_-_PlayStation_Portable";
    case System::GameCube: return wii ? "Nintendo_-_Wii" : "Nintendo_-_GameCube";
    case System::PcEngine: return "NEC_-_PC_Engine_-_TurboGrafx_16";
    case System::PcEngineCd: return "NEC_-_PC_Engine_CD_-_TurboGrafx-CD";
    case System::Saturn: return "Sega_-_Saturn";
    case System::NintendoDs: return "Nintendo_-_Nintendo_DS";
    case System::Nintendo64: return "Nintendo_-_Nintendo_64";
    }
    return {};
}

inline constexpr std::string_view Folder = "Named_Boxarts";

/// The repository's top folder, where Named_Boxarts' tree is named.
inline std::string RootTreeUrl(std::string_view repository) {
    return "https://api.github.com/repos/libretro-thumbnails/" + std::string{repository} + "/git/trees/master";
}
inline std::string TreeUrl(std::string_view repository, std::string_view sha) {
    return "https://api.github.com/repos/libretro-thumbnails/" + std::string{repository} + "/git/trees/" + std::string{sha};
}

/// One picture's address, its name percent-encoded (spaces, commas, the rest but letters and digits).
inline std::string PictureUrl(std::string_view repository, std::string_view name) {
    std::string out = "https://raw.githubusercontent.com/libretro-thumbnails/" + std::string{repository} + "/master/" +
                      std::string{Folder} + "/";
    constexpr char hex[] = "0123456789ABCDEF";
    for (const unsigned char c : name) {
        if (std::isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~' || c == '(' || c == ')') {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back('%');
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 15]);
        }
    }
    return out;
}

/// The sha of a folder in a tree answer; empty when the answer is not one or has no such folder.
inline std::string FolderSha(std::string_view tree, std::string_view folder = Folder) {
    const auto json = nlohmann::json::parse(tree.begin(), tree.end(), nullptr, false);
    if (!json.is_object() || !json.contains("tree") || !json["tree"].is_array()) return {};
    for (const auto& item : json["tree"])
        if (item.is_object() && item.value("type", "") == "tree" && item.value("path", "") == folder)
            return item.value("sha", "");
    return {};
}

/// The pictures a tree answer lists (PNG files, by name).
inline std::vector<std::string> PictureNames(std::string_view tree) {
    std::vector<std::string> names;
    const auto json = nlohmann::json::parse(tree.begin(), tree.end(), nullptr, false);
    if (!json.is_object() || !json.contains("tree") || !json["tree"].is_array()) return names;
    for (const auto& item : json["tree"]) {
        if (!item.is_object() || item.value("type", "") != "blob") continue;
        auto path = item.value("path", "");
        if (path.size() > 4 && path.ends_with(".png")) names.push_back(std::move(path));
    }
    return names;
}

/// A title with its tags ("(USA)", "[!]"), the extension, articles and punctuation set aside, in lower
/// case: "Legend of Zelda, The - The Wind Waker (USA).png" and "The Legend of Zelda - Wind Waker" meet.
/// An ampersand, or the underscore that stands for one in a picture's name, reads as "and".
inline std::string TitleKey(std::string_view name) {
    if (name.ends_with(".png")) name.remove_suffix(4);
    std::string flat;
    int depth = 0;
    for (const unsigned char c : name) {
        if (c == '(' || c == '[') { ++depth; continue; }
        if (c == ')' || c == ']') { depth = std::max(0, depth - 1); flat.push_back(' '); continue; }
        if (depth) continue;
        if (c == '&' || c == '_' || c == '+') flat += " and ";
        else if (std::isalnum(c)) flat.push_back(static_cast<char>(std::tolower(c)));
        else if (c == '\'') continue; // "Yoshi's" and "Yoshis"
        else flat.push_back(' ');
    }
    std::string key;
    std::size_t start = 0;
    while (start < flat.size()) {
        const auto end = std::min(flat.find(' ', start), flat.size());
        const std::string_view word{flat.data() + start, end - start};
        if (!word.empty() && word != "the" && word != "a") {
            if (!key.empty()) key.push_back(' ');
            key += word;
        }
        start = end + 1;
    }
    return key;
}

/// The tags of a name, each in lower case ("usa", "rev 1", "en,fr,de"), in brackets or not.
inline std::vector<std::string> Tags(std::string_view name) {
    std::vector<std::string> tags;
    std::string tag;
    int depth = 0;
    for (const unsigned char c : name) {
        if (c == '(' || c == '[') { if (depth++ == 0) tag.clear(); continue; }
        if (c == ')' || c == ']') { if (depth > 0 && --depth == 0) tags.push_back(tag); continue; }
        if (depth) tag.push_back(static_cast<char>(std::tolower(c)));
    }
    return tags;
}

/// How well a picture suits the player's file, the higher the better; a picture of another title is
/// never asked for. The file's own region first, then the USA, World and European releases; a plain
/// release before a revision, a hack, a demo or a second disc.
inline int Score(std::string_view picture, const std::vector<std::string>& wanted) {
    int score = 0;
    const auto tags = Tags(picture);
    const auto has = [&](std::string_view word) {
        return std::any_of(tags.begin(), tags.end(), [&](const std::string& t) { return t.find(word) != std::string::npos; });
    };
    for (const auto& want : wanted)
        if (std::find(tags.begin(), tags.end(), want) != tags.end()) score += 40;
    // The best region the picture names, once: "(USA, Europe)" is no better than "(USA)".
    score += has("usa") ? 12 : has("world") ? 10 : has("europe") ? 8 : has("brazil") ? 6 : has("japan") ? 2 : 0;
    for (const auto bad : {"beta", "proto", "demo", "sample", "hack", "t-", "pirate", "unl", "virtual console",
                           "switch online", "classic mini", "aftermarket", "kiosk", "disc 2", "disc 3", "disc 4", "rev "})
        if (has(bad)) score -= 15;
    if (picture.find('[') != std::string_view::npos) score -= 10;
    score -= static_cast<int>(tags.size()); // the plainest name of the same release
    return score;
}

/// The picture for a game file named `stem` (no extension), or empty when the list has none of its title.
inline std::string BestPicture(const std::vector<std::string>& names, std::string_view stem) {
    // A file named exactly as the set names the game: that picture.
    std::string exact{stem};
    for (auto& c : exact)
        if (std::string_view{"&*/:`<>?\\|\""}.find(c) != std::string_view::npos) c = '_';
    exact += ".png";
    if (std::find(names.begin(), names.end(), exact) != names.end()) return exact;
    const auto key = TitleKey(stem);
    if (key.empty()) return {};
    auto squeezed = key;
    std::erase(squeezed, ' ');
    const auto wanted = Tags(stem);
    const std::string* best = nullptr;
    int best_score = 0;
    for (const auto& name : names) {
        auto other = TitleKey(name);
        if (other != key) {
            std::erase(other, ' ');
            if (other != squeezed) continue;
        }
        const int score = Score(name, wanted);
        if (!best || score > best_score || (score == best_score && name < *best)) {
            best = &name;
            best_score = score;
        }
    }
    return best ? *best : std::string{};
}

/// The pictures a player can choose from for `query` (any part of a name): those whose title has every
/// word of it, the best releases first, at most `limit`.
inline std::vector<std::string> Candidates(const std::vector<std::string>& names, std::string_view query, std::size_t limit = 12) {
    const auto key = TitleKey(query);
    std::vector<std::string> words;
    for (std::size_t start = 0; start < key.size();) {
        const auto end = std::min(key.find(' ', start), key.size());
        if (end > start) words.emplace_back(key.substr(start, end - start));
        start = end + 1;
    }
    std::vector<std::pair<int, const std::string*>> found;
    if (words.empty()) return {};
    for (const auto& name : names) {
        const auto title = " " + TitleKey(name) + " ";
        if (std::all_of(words.begin(), words.end(), [&](const std::string& w) { return title.find(" " + w) != std::string::npos; }))
            found.emplace_back(Score(name, {}) - static_cast<int>(title.size()) / 8, &name);
    }
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first > b.first : *a.second < *b.second; });
    std::vector<std::string> out;
    for (std::size_t i = 0; i < found.size() && out.size() < limit; ++i) out.push_back(*found[i].second);
    return out;
}

inline bool IsPng(std::string_view bytes) {
    return bytes.size() > 8 && bytes.substr(0, 8) == std::string_view{"\x89PNG\r\n\x1a\n", 8};
}

} // namespace Jadyx::ClassicCover
