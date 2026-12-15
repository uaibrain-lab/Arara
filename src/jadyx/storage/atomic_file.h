// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Small files the frontend keeps (cache records, cheat toggles): read whole, and replaced through
// a temporary file so a crash or a full disk never leaves half a file behind.

#include <filesystem>
#include <fstream>
#include <array>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace Jadyx {

inline std::optional<std::string> ReadWholeFile(const std::filesystem::path& path) {
    std::ifstream in{path, std::ios::binary};
    if (!in) return std::nullopt;
    // A partial read is not a valid configuration: never let callers overwrite
    // an unreadable file with defaults or a truncated prefix.
    std::string result;
    std::array<char, 4096> chunk{};
    while (true) {
        in.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        if (in.bad() || (in.fail() && !in.eof())) return std::nullopt;
        result.append(chunk.data(), static_cast<std::size_t>(in.gcount()));
        if (in.eof()) return result;
    }
}

/// Replaces `path` with `bytes`, creating its folder. False when it could not be written.
inline bool WriteFileAtomically(const std::filesystem::path& path, std::string_view bytes) {
    std::error_code ec;
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) return false;
    }
    if (bytes.size() > static_cast<std::size_t>((std::numeric_limits<std::streamsize>::max)()))
        return false;
    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream out{temporary, std::ios::binary | std::ios::trunc};
        if (!out) return false;
        if (!bytes.empty()) out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        out.flush();
        out.close();
        // close() can report a delayed write failure. Never publish that file.
        if (!out) {
            std::filesystem::remove(temporary, ec);
            return false;
        }
    }
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        std::error_code cleanup;
        std::filesystem::remove(temporary, cleanup);
        return false;
    }
    return true;
}

} // namespace Jadyx
