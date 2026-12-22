// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What the player changed of a game from the Portal's pencil: the name it shows and its cover.
// One small file each, named after the game's launch path, so a rescan, a move to another tab or
// a new cache keeps them, and nothing of the game's own files is touched.

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include "jadyx/storage/atomic_file.h"

namespace Jadyx::Overrides {

inline constexpr std::size_t NameLimit = 120;          ///< Bytes of UTF-8.
inline constexpr std::size_t CoverLimit = 8u << 20;    ///< A phone's photo, not a poster.

/// Counts the changes made from the Portal, so the console reads its games' names and covers again.
inline std::atomic<std::uint32_t> Changes{};

/// The folder, under the app's own data folder (EdenDir).
inline std::filesystem::path Folder(const std::filesystem::path& data) { return data / L"arara-overrides"; }

/// A game's files there: a hash of its launch path, which can hold any character.
inline std::string Key(std::string_view launch_path) {
    std::uint64_t hash = 0xcbf29ce484222325ull;
    for (const unsigned char c : launch_path) { hash ^= c; hash *= 0x100000001b3ull; }
    static constexpr char digits[] = "0123456789abcdef";
    std::string key(16, '0');
    for (int i = 15; i >= 0; --i, hash >>= 4) key[static_cast<std::size_t>(i)] = digits[hash & 15];
    return key;
}

/// A name the library can show: trimmed, one line, not too long; empty for one it cannot.
inline std::string CleanName(std::string_view name) {
    std::string clean;
    for (const char c : name) clean += (c == '\n' || c == '\r' || c == '\t') ? ' ' : c;
    const auto first = clean.find_first_not_of(' ');
    if (first == std::string::npos) return {};
    clean = clean.substr(first, clean.find_last_not_of(' ') - first + 1);
    if (clean.size() > NameLimit) return {};
    for (const unsigned char c : clean) if (c < 0x20) return {};
    return clean;
}

/// A picture the library can draw: PNG or JPEG.
inline bool IsCoverPicture(std::string_view bytes) {
    return bytes.size() > 8 && bytes.size() <= CoverLimit &&
           (bytes.starts_with("\x89PNG\r\n\x1a\n") || bytes.starts_with("\xff\xd8\xff"));
}

inline std::optional<std::string> Name(const std::filesystem::path& folder, std::string_view launch_path) {
    auto name = ReadWholeFile(folder / (Key(launch_path) + ".name"));
    if (!name || CleanName(*name).empty()) return std::nullopt;
    return CleanName(*name);
}
inline std::optional<std::string> Cover(const std::filesystem::path& folder, std::string_view launch_path) {
    auto bytes = ReadWholeFile(folder / (Key(launch_path) + ".cover"));
    if (!bytes || !IsCoverPicture(*bytes)) return std::nullopt;
    return bytes;
}

/// An empty name or cover takes the player's away; the game's own comes back.
inline bool SetName(const std::filesystem::path& folder, std::string_view launch_path, std::string_view name) {
    const auto path = folder / (Key(launch_path) + ".name");
    if (name.empty()) { std::error_code ec; std::filesystem::remove(path, ec); return !ec; }
    const auto clean = CleanName(name);
    return !clean.empty() && WriteFileAtomically(path, clean);
}
inline bool SetCover(const std::filesystem::path& folder, std::string_view launch_path, std::string_view bytes) {
    const auto path = folder / (Key(launch_path) + ".cover");
    if (bytes.empty()) { std::error_code ec; std::filesystem::remove(path, ec); return !ec; }
    return IsCoverPicture(bytes) && WriteFileAtomically(path, bytes);
}

} // namespace Jadyx::Overrides
