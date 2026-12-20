// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Save states of a classic game, each with the picture of the moment it was saved: one folder a
// game, `state-<n>.bin` beside `state-<n>.pic`. Slot 0 is the state saved on leaving the game, which
// the next opening goes back to; 1 to 10 are the player's. A state is written whole or not at all.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <system_error>
#include <vector>

#include "jadyx/classic/classic_core.h"
#include "jadyx/storage/atomic_file.h"

namespace Jadyx::Classic {

inline constexpr unsigned ExitSlot = 0;
inline constexpr unsigned SlotCount = 11; ///< The exit slot and ten of the player's.

/// RGBA, top row first.
struct StatePicture {
    std::uint32_t width{}, height{};
    std::vector<std::uint8_t> rgba;
    [[nodiscard]] bool Valid() const { return width && height && rgba.size() == std::size_t{width} * height * 4; }
};

/// The frame made small for a list: at most `max_width` wide, its shape kept, RGBA.
inline StatePicture Thumbnail(const Frame& frame, float aspect, std::uint32_t max_width = 320) {
    StatePicture out;
    if (!frame.width || !frame.height || frame.pixels.size() < std::size_t{frame.width} * frame.height) return out;
    if (!(aspect > 0.1f && aspect < 10.0f)) aspect = static_cast<float>(frame.width) / static_cast<float>(frame.height);
    out.width = std::min(max_width, std::max(frame.width, 2u));
    out.height = std::max(1u, static_cast<std::uint32_t>(static_cast<float>(out.width) / aspect + 0.5f));
    out.rgba.resize(std::size_t{out.width} * out.height * 4);
    for (std::uint32_t y = 0; y < out.height; ++y) {
        const auto sy = std::min(frame.height - 1, static_cast<std::uint32_t>(std::uint64_t{y} * frame.height / out.height));
        for (std::uint32_t x = 0; x < out.width; ++x) {
            const auto sx = std::min(frame.width - 1, static_cast<std::uint32_t>(std::uint64_t{x} * frame.width / out.width));
            const std::uint32_t p = frame.pixels[std::size_t{sy} * frame.width + sx];
            auto* o = &out.rgba[(std::size_t{y} * out.width + x) * 4];
            o[0] = static_cast<std::uint8_t>(p >> 16);
            o[1] = static_cast<std::uint8_t>(p >> 8);
            o[2] = static_cast<std::uint8_t>(p);
            o[3] = 0xFF;
        }
    }
    return out;
}

inline std::filesystem::path StateFile(const std::filesystem::path& folder, unsigned slot) {
    return folder / ("state-" + std::to_string(slot) + ".bin");
}
inline std::filesystem::path PictureFile(const std::filesystem::path& folder, unsigned slot) {
    return folder / ("state-" + std::to_string(slot) + ".pic");
}

/// The picture first, then the state: a state on disk always has the picture taken with it, or
/// none (an older picture is removed before a new state replaces the old one).
inline bool WriteState(const std::filesystem::path& folder, unsigned slot, std::span<const std::uint8_t> state,
                       const StatePicture& picture) {
    if (slot >= SlotCount || state.empty()) return false;
    std::error_code ec;
    std::filesystem::remove(PictureFile(folder, slot), ec);
    if (picture.Valid()) {
        std::string bytes = "ARPC";
        const std::uint32_t size[2] = {picture.width, picture.height};
        bytes.append(reinterpret_cast<const char*>(size), sizeof size);
        bytes.append(reinterpret_cast<const char*>(picture.rgba.data()), picture.rgba.size());
        if (!WriteFileAtomically(PictureFile(folder, slot), bytes)) return false;
    }
    return WriteFileAtomically(StateFile(folder, slot), {reinterpret_cast<const char*>(state.data()), state.size()});
}

inline std::optional<std::vector<std::uint8_t>> ReadState(const std::filesystem::path& folder, unsigned slot) {
    auto bytes = ReadWholeFile(StateFile(folder, slot));
    if (!bytes || bytes->empty()) return std::nullopt;
    return std::vector<std::uint8_t>{bytes->begin(), bytes->end()};
}

inline StatePicture ReadPicture(const std::filesystem::path& folder, unsigned slot) {
    StatePicture out;
    const auto bytes = ReadWholeFile(PictureFile(folder, slot));
    if (!bytes || bytes->size() < 12 || bytes->compare(0, 4, "ARPC") != 0) return out;
    std::uint32_t size[2]{};
    std::memcpy(size, bytes->data() + 4, sizeof size);
    if (!size[0] || !size[1] || size[0] > 1024 || size[1] > 1024) return out;
    const std::size_t length = std::size_t{size[0]} * size[1] * 4;
    if (bytes->size() != 12 + length) return out;
    out.width = size[0];
    out.height = size[1];
    out.rgba.assign(bytes->begin() + 12, bytes->end());
    return out;
}

/// The picture as the library's cover: its middle square, `side` pixels a side, as a BMP file (32-bit,
/// bottom row first), which the library decodes like any other cover. Empty for no picture.
inline std::string CoverBitmap(const StatePicture& picture, std::uint32_t side = 192) {
    if (!picture.Valid() || !side) return {};
    const std::uint32_t square = std::min(picture.width, picture.height);
    const std::uint32_t left = (picture.width - square) / 2, top = (picture.height - square) / 2;
    const std::uint32_t pixels = side * side * 4;
    std::string out(54 + std::size_t{pixels}, '\0');
    const auto put = [&](std::size_t at, std::uint32_t value, unsigned bytes) {
        for (unsigned i = 0; i < bytes; ++i) out[at + i] = static_cast<char>((value >> (8 * i)) & 0xFF);
    };
    out[0] = 'B';
    out[1] = 'M';
    put(2, 54 + pixels, 4);
    put(10, 54, 4);
    put(14, 40, 4);
    put(18, side, 4);
    put(22, side, 4);
    put(26, 1, 2);
    put(28, 32, 2);
    put(34, pixels, 4);
    for (std::uint32_t y = 0; y < side; ++y) {
        const auto sy = top + static_cast<std::uint32_t>(std::uint64_t{y} * square / side);
        auto* row = &out[54 + std::size_t{side - 1 - y} * side * 4];
        for (std::uint32_t x = 0; x < side; ++x) {
            const auto sx = left + static_cast<std::uint32_t>(std::uint64_t{x} * square / side);
            const auto* p = &picture.rgba[(std::size_t{sy} * picture.width + sx) * 4];
            row[x * 4 + 0] = static_cast<char>(p[2]);
            row[x * 4 + 1] = static_cast<char>(p[1]);
            row[x * 4 + 2] = static_cast<char>(p[0]);
            row[x * 4 + 3] = static_cast<char>(0xFF);
        }
    }
    return out;
}

/// Unix seconds the slot was written; nothing for an empty slot.
inline std::optional<std::int64_t> StateTime(const std::filesystem::path& folder, unsigned slot) {
    std::error_code ec;
    const auto when = std::filesystem::last_write_time(StateFile(folder, slot), ec);
    if (ec) return std::nullopt;
    const auto system = std::chrono::clock_cast<std::chrono::system_clock>(when);
    return std::chrono::duration_cast<std::chrono::seconds>(system.time_since_epoch()).count();
}

inline bool RemoveState(const std::filesystem::path& folder, unsigned slot) {
    std::error_code ec;
    std::filesystem::remove(PictureFile(folder, slot), ec);
    return std::filesystem::remove(StateFile(folder, slot), ec) || !ec;
}

/// The folder a game's states and settings live in, under the app's classic folder: one per
/// console and file name, so two copies of a game in different folders share their states.
inline std::filesystem::path GameFolder(const std::filesystem::path& root, std::string_view system, const std::string& game) {
    std::string safe;
    for (const unsigned char c : game)
        safe.push_back(c < 32 || std::string_view{"/\\:<>\"|?*"}.find(static_cast<char>(c)) != std::string_view::npos ? '_' : static_cast<char>(c));
    while (!safe.empty() && (safe.back() == '.' || safe.back() == ' ')) safe.pop_back();
    if (safe.empty()) safe = "game";
    return root / "games" / std::filesystem::path{std::u8string{system.begin(), system.end()}} /
           std::filesystem::path{std::u8string{safe.begin(), safe.end()}};
}

} // namespace Jadyx::Classic
