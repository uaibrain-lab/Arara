// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The files a classic disc's list names: a .cue's FILE lines, a .gdi's tracks, an .m3u's discs, and the
// image and subchannel a .ccd shares its name with. Standard library only, so it is tested anywhere.
// The Portal's upload of a disc in several files checks them (dump_upload.cpp), and its deletion of
// one asks them which files in the folder are the game's (foreign_game_files.h).

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace Jadyx {

inline std::string DiscLower(std::string_view text) {
    std::string out{text};
    for (auto& c : out) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}
inline std::string_view DiscExtension(std::string_view lower) {
    const auto dot = lower.rfind('.');
    return dot == std::string_view::npos ? std::string_view{} : lower.substr(dot);
}
/// A list of a disc's files (lower-case name).
inline bool IsDiscListName(std::string_view lower) {
    const auto ext = DiscExtension(lower);
    return ext == ".cue" || ext == ".gdi" || ext == ".m3u" || ext == ".ccd";
}
/// A file such a list names (lower-case name): a track, an image, a subchannel, or a whole disc (.chd)
/// that an .m3u lists.
inline bool IsDiscTrackName(std::string_view lower) {
    const auto ext = DiscExtension(lower);
    return ext == ".bin" || ext == ".img" || ext == ".sub" || ext == ".iso" || ext == ".raw" || ext == ".wav" || ext == ".chd";
}
/// A file no list names that goes with a disc by sharing its name: a PlayStation disc's LibCrypt
/// subchannel (.sbi), which SwanStation reads beside the .cue, .bin or .chd of the same name.
inline bool IsDiscCompanionName(std::string_view lower) { return DiscExtension(lower) == ".sbi"; }
inline std::string DiscStem(std::string_view name) {
    const auto dot = name.rfind('.');
    return DiscLower(dot == std::string_view::npos ? name : name.substr(0, dot));
}

/// The names `text`, the list called `list_name`, gives, as written. A list that names nothing gives
/// its own name back, so that it is never taken for a whole disc. A .ccd gives "<its name>.img".
inline std::vector<std::string> DiscListNames(std::string_view list_name, std::string_view text) {
    std::vector<std::string> wanted;
    const auto lower_name = DiscLower(list_name);
    const auto ext = DiscExtension(lower_name);
    const auto trim = [](std::string_view line) {
        while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) line.remove_prefix(1);
        while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) line.remove_suffix(1);
        return line;
    };
    // A name in quotes, or the first word of what is left.
    const auto take = [](std::string_view rest) {
        if (!rest.empty() && rest.front() == '"') {
            const auto end = rest.find('"', 1);
            return std::string{end == std::string_view::npos ? rest.substr(1) : rest.substr(1, end - 1)};
        }
        return std::string{rest.substr(0, rest.find_first_of(" \t"))};
    };
    if (ext == ".ccd") {
        wanted.push_back(std::string{list_name.substr(0, list_name.rfind('.'))} + ".img");
        return wanted;
    }
    std::size_t line_number = 0;
    for (std::size_t start = 0; start <= text.size();) {
        const auto end = text.find('\n', start);
        auto line = trim(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
        start = end == std::string_view::npos ? text.size() + 1 : end + 1;
        if (line.empty()) continue;
        ++line_number;
        if (ext == ".m3u") {
            if (line.front() != '#') wanted.push_back(std::string{line});
        } else if (ext == ".cue") {
            if (line.size() > 5 && DiscLower(line.substr(0, 5)) == "file ") wanted.push_back(take(trim(line.substr(5))));
        } else if (ext == ".gdi" && line_number > 1) {
            // "<track> <lba> <type> <sector size> <file> <offset>": the file is the fifth field.
            for (int field = 0; field < 4 && !line.empty(); ++field)
                line = trim(line.substr(std::min(line.size(), line.find_first_of(" \t"))));
            if (!line.empty()) wanted.push_back(take(line));
        }
    }
    if (wanted.empty()) wanted.push_back(std::string{list_name});
    return wanted;
}

} // namespace Jadyx
