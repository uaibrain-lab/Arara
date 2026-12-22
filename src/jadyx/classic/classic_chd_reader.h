// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The disc reader RetroAchievements hashes a classic game's disc with: rcheevos' own for .cue,
// .gdi and .iso, and libchdr's for a compressed disc (.chd).

#include <cstdint>
#include <string>
#include <vector>

namespace Jadyx::Classic {

/// One track of a .chd as the console sees it.
struct ChdTrack {
    std::uint32_t number{};
    bool audio{};
    std::uint32_t first_sector{}; ///< Where the console reads its first sector (a GD-ROM's track 3: 45000).
    std::uint32_t frames{};       ///< Its sectors.
    std::uint32_t chd_frame{};    ///< Its first sector's frame in the file.
    std::uint32_t header{};       ///< Bytes before a sector's data (16 MODE1_RAW, 24 MODE2_RAW).
    std::uint32_t data{2048};     ///< Bytes of data a sector holds.
};
/// The tracks from the file's metadata lines (CHT2/CHTR, or CHGD on a GD-ROM).
std::vector<ChdTrack> ChdTracks(const std::vector<std::string>& metadata, bool gdrom);
/// The track rcheevos asks for: a number, or one of RC_HASH_CDTRACK_*.
const ChdTrack* PickTrack(const std::vector<ChdTrack>& tracks, std::uint32_t track, bool gdrom);

/// Registers the reader with rcheevos, once.
void UseClassicDiscReader();

} // namespace Jadyx::Classic
