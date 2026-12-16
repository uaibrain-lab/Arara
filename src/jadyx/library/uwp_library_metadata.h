// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "common/settings_enums.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/library_cache.h"
namespace Jadyx {
struct MetadataOptions {
    Settings::Language language{Settings::Language::EnglishAmerican}; ///< Title language.
    bool icons{};      ///< Keep icons in the entries (visible window); records store them anyway.
    bool cache_only{}; ///< Never open a game: only what the cache already has.
};
/// The serial of a PS2 disc, from the disc itself or else its file name; empty when neither tells.
/// Starts no emulation, but must not run while one is: the engine reads one disc at a time.
std::string ReadPs2DiscSerial(const std::filesystem::path& disc);
/// The cover of a PS2 disc or of God of War III, from the cache or else from its source, and stored.
/// Empty when there is none. The portal asks for covers the console's own screen never showed.
std::vector<unsigned char> ReadForeignCover(const std::filesystem::path& root, LibraryEntry entry,
                                            const LibraryCache& cache, bool cache_only, std::stop_token stop);
// The cache first; on a miss, the same loaders as qt_common/game_list/worker.cpp, and the result
// is stored. A Core::System (filesystem services only, no guest Initialize/Load/Run) is created
// only for the first miss, so a fully cached page costs a few file reads.
void ReadLibraryMetadata(const std::filesystem::path& root, std::vector<LibraryEntry>& entries,
                         const LibraryCache& cache, MetadataOptions options, std::stop_token stop);
}
