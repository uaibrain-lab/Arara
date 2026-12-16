// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What Jadyx Portal shows of the library: the scanned games, their covers from the library
// cache and the updates/DLC registered for each, plus the storage jobs the browser asks for
// (installing an update/DLC, moving one between internal storage and D:, deleting content or a game). The coordinator publishes the scan
// from the UI thread and runs the jobs on its storage worker; portal workers only read copies,
// so no browser request touches the library state.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>
#include "jadyx/content/content_inspector.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/game_removal.h"
#include "jadyx/library/library_cache.h"
#include "jadyx/library/x360_content.h"
#include "jadyx/storage/network_portal.h"

namespace Jadyx {

/// The application of a content upload's "<kind>:<application hex>" tag (kind "update", "dlc"
/// "save", "x360" or "x360save"); 0 when malformed.
std::uint64_t ContentTagApplication(const std::string& tag);

/// The current user's save folder for `application`, the one the game opens; empty when there
/// is no user profile.
std::filesystem::path GameSavePath(std::uint64_t application);

class PortalLibrarySource {
public:
    PortalLibrarySource(std::filesystem::path root, std::filesystem::path cache_directory);
    PortalLibrarySource(const PortalLibrarySource&) = delete;
    PortalLibrarySource& operator=(const PortalLibrarySource&) = delete;

    /// Games with a known title and program id, one per application; a dump whose metadata is being
    /// read again keeps its previous card. Cheap when nothing changed.
    void Publish(const std::vector<LibraryEntry>& entries, std::uint32_t language);
    /// Callbacks for NetworkPortal::SetLibrary; this object must outlive the portal.
    PortalLibrary View();
    /// Bytes installed by the running portal import; reported to the browser in MiB.
    void Progress(std::uint64_t done, std::uint64_t total) { installed = done; install_total = total; }
    /// Installs a portal update/DLC upload, or loads a save archive ("save:" tag); `tag` is its
    /// "<kind>:<application hex>". `developer` keeps an update/DLC copy on D: (saves ignore it).
    /// `progress` also hears the bytes copied. Returns a portal error word.
    std::string Install(const std::filesystem::path& package, const std::string& tag, bool developer,
                        std::stop_token stop, const Content::Progress& progress = {});
    /// Carries out a deletion or an update/DLC move asked from the portal; a move reports its
    /// copy like an install. Returns a portal error word.
    std::string Remove(const PortalRemoval& removal, std::stop_token stop = {},
                       const Content::Progress& progress = {});

private:
    struct Game {
        PortalGame info;
        std::string launch_path; ///< The first dump: the base for its updates/DLC and its cover.
        std::filesystem::path relative_path;
        GameFiles files;
        std::uint32_t x360_title{}; ///< 0 until the library has read it.
        bool ps2_cover_ready{};
        bool operator==(const Game&) const = default;
    };
    std::optional<Game> Find(std::uint64_t application) const;
    std::optional<std::string> Cover(std::uint64_t application);
    /// The title of an Xbox 360 game, read from its file when the library has not yet.
    std::optional<X360::Title> Xbox360Title(const Game& game) const;

    std::filesystem::path root;
    const LibraryCache cache;
    std::mutex cover_mutex; ///< Guards the retry times and the start of the worker.
    std::map<std::string, std::chrono::steady_clock::time_point> cover_retry;
    std::atomic_bool cover_busy{};
    std::atomic<std::uint64_t> installed{}, install_total{};
    mutable std::mutex mutex;
    std::vector<Game> games;
    std::uint32_t language{};
    std::uint64_t revision{};
    std::jthread cover_worker; ///< Last: it stops before what it reads goes away.
};

} // namespace Jadyx
