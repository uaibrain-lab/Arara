// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Xbox 360 packages as the console made them (LIVE, PIRS and CON files): what they are, and the folder
// Xenia looks for installed content in. A title update or DLC is installed by putting its package there
// whole, so no game has to run for it:
//   <content>/0000000000000000/<title>/000B0000/<package>   the title update; Xenia applies the first one
//   <content>/0000000000000000/<title>/00000002/<package>   each DLC, with "<package>.data/" when it is split
//   <content>/<player>/<title>/...                          saves, which nothing here removes
// Plain C++ and tested without a console. Workers only: files are read and copied here.

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>

namespace Jadyx::X360 {

enum class Kind { Update, Dlc, Game, Other };

/// What an executable or package says of the game it belongs to.
struct Title {
    std::uint32_t id{}, media{}, version{}, base_version{};
    bool operator==(const Title&) const = default;
};
/// "4D5307E6": as folders, achievements and the play history name a title.
std::string TitleHex(std::uint32_t id);
std::optional<std::uint32_t> ParseTitleHex(std::string_view text);

struct Package {
    Kind kind{};
    std::uint32_t type{};      ///< The package's own content type.
    Title title;
    std::string name;          ///< Its display name, in the language asked for or else in English.
    std::string game;          ///< The game's name, when the package says it.
    std::string content_id;    ///< 40 hex digits, the same for the same package under any file name.
    std::uint64_t bytes{};     ///< Of the file, and of its data files.
    bool split{};              ///< The data is in "<file>.data" beside it.
    std::uint32_t data_files{};
    bool complete{};           ///< Everything the header declares is there.
    std::string icon;          ///< PNG, may be empty.
};
/// nullopt when the file is not a package. `language` is the console's number: 1 English, 5 Spanish,
/// 9 Portuguese.
std::optional<Package> ReadPackage(const std::filesystem::path& file, unsigned language = 1);
/// The title of a .xex, of the default.xex in a disc image, or of a package.
std::optional<Title> ReadTitle(const std::filesystem::path& file);

/// A title update's number within its version, as players call them: "TU 5".
unsigned UpdateNumber(const Title& title);

/// One installed package. `id` is only ever compared with the list.
struct Installed {
    std::string id; ///< 64 hex digits.
    std::filesystem::path file;
    Package package;
};

using Progress = std::function<void(std::uint64_t done, std::uint64_t total)>;

/// Why a file cannot be installed for `game`; empty when it can. Error words:
/// "x360_package" (not a package), "x360_is_game", "x360_kind" (a save, a theme...),
/// "x360_other:<name>" (another game's), "x360_incomplete", "x360_split" (its .data folder is not beside it whole).
std::string CheckContent(const std::optional<Package>& package, const Title& game);

/// The update applies to this very edition of the disc, as far as both say. Xenia decides by the
/// executable's signature and skips one that does not fit, so this only warns.
bool SameEdition(const Package& package, const Title& game);

class ContentStore {
public:
    /// `content` is Xenia's folder; `staging` is on the same volume, outside it.
    ContentStore(std::filesystem::path content, std::filesystem::path staging);

    std::vector<Installed> List(std::uint32_t title, unsigned language = 1) const;
    /// Copies the package in, reads it back and only then publishes it. A new title update takes the
    /// place of the previous one. Returns an error word: CheckContent's, "space", "disk" or "interrupted".
    std::string Install(const std::filesystem::path& file, const std::string& name, const Title& game,
                        std::stop_token stop = {}, const Progress& progress = {});
    /// "missing" or "disk" when it was not removed. Never touches a save.
    std::string Remove(std::uint32_t title, const std::string& id);

    /// Where a player's saves of a title are: "<content>/<player>/<title>".
    std::filesystem::path SaveFolder(std::uint64_t player, std::uint32_t title) const;

private:
    std::filesystem::path content, staging;
};

/// An offline account of this console for one local profile: always the same for the same profile.
std::uint64_t PlayerFor(std::string_view profile);
std::string PlayerHex(std::uint64_t player);
/// Saves name the account that made them, and Xenia looks for each one under that account. After a save
/// folder arrives from elsewhere its headers must name `player`. False when one could not be written.
bool OwnSaves(const std::filesystem::path& folder, std::uint64_t player);
/// Puts a save folder that was just unpacked in `incoming` in the place of `target`, as `player`'s;
/// the one it replaces is moved under `backups`. Error words: "x360_save" (not a save folder),
/// "x360_save_other" (another game's) or "disk"; `target` is then unchanged.
std::string AdoptSaves(const std::filesystem::path& incoming, const std::filesystem::path& target, std::uint32_t title,
                       std::uint64_t player, const std::filesystem::path& backups);

/// Deletes one game under the games folder: a disc image, a package with its data, or a .xex that is
/// alone in its folder. Installed content and saves are elsewhere and stay. Returns an error word.
std::string RemoveGameFile(const std::filesystem::path& root, const std::filesystem::path& relative);
/// Whether RemoveGameFile would take the whole game.
bool WholeGameFile(const std::filesystem::path& file);

} // namespace Jadyx::X360
