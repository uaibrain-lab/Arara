// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A copy of the saves on the drive a game runs from, so they survive a reset console and follow the
// drive to another one. The save the game uses is always the console's; the drive gets whole
// generations, under Arara/saves/<place>/:
//   save-000012.zip    the save folder, stored; written as .part, read back and only then named
//   save-000012.info   published last: a generation without it does not exist
// Content decides, never dates: the console remembers the generations it has agreed with or turned
// down, and a newest one it does not know is the player's to choose (Check). Nothing is merged, and
// what a choice replaces is kept. Plain C++ over two small interfaces, so it is tested without a drive.

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Jadyx::DriveSaves {

/// Thrown by a Drive when it stops answering (pulled out, read-only, full).
struct DriveError {
    std::string reason;
};

/// Files of the place's folder on the drive. A missing file or folder is an answer, not an error.
class Drive {
public:
    virtual ~Drive() = default;
    virtual std::vector<std::string> List() = 0;
    virtual std::optional<std::string> Read(const std::string& name, std::uint64_t limit) = 0;
    /// Creates the folder as needed, replaces the file, and returns once it was handed to the drive.
    virtual void Write(const std::string& name, std::string_view bytes) = 0;
    virtual void Rename(const std::string& from, const std::string& to) = 0;
    virtual void Remove(const std::string& name) = 0;
};

/// A save this module copies.
struct Unit {
    std::string place;             ///< "switch/0100F2C0115B6000", "ps2/memory-cards", "gow3".
    std::filesystem::path folder;  ///< The console's, which the game uses.
    std::string title;             ///< For the player, in the generation's info.
    std::string skip{};            ///< A name right under `folder` that is not the save's (backups).
};

struct Generation {
    unsigned number{};
    std::string content; ///< SHA-256 of the .zip, the same for the same files.
    std::uint64_t bytes{};
    std::int64_t saved{}; ///< Unix seconds, shown to the player and never compared.
    std::string title;
    bool operator==(const Generation&) const = default;
};

inline constexpr std::uint64_t MaxBytes = 512ull << 20;
/// Older generations kept besides the newest.
inline constexpr std::size_t KeptGenerations = 5;

/// What the console remembers (a small text file of its own).
class Memory {
public:
    explicit Memory(std::filesystem::path file);
    enum class State { Unknown, Agreed, Declined };
    State Find(std::string_view place, std::string_view content) const;
    /// False when it could not be written.
    bool Remember(const std::string& place, const std::string& content, State state);

private:
    struct Line {
        std::string place, content;
        State state;
    };
    std::filesystem::path file;
    std::vector<Line> lines; ///< The newest last.
};

/// The drive's newest whole generation; nullopt when there is none.
std::optional<Generation> Newest(Drive& drive);

struct Comparison {
    bool ask{};            ///< The drive's newest is not this console's: the player chooses.
    Generation drive;      ///< Valid when `ask`.
    bool console_save{};   ///< The console has a save of this.
    std::int64_t console_saved{}; ///< Its newest file, Unix seconds.
};
/// Before a game opens. Throws DriveError when the drive does not answer.
Comparison Check(const Unit& unit, Drive& drive, Memory& memory);

enum class Copied { NoSave, Same, Written, TooLarge, Failed };
/// After a game closed: the console's save becomes the drive's next generation. `why` hears a failure.
Copied Publish(const Unit& unit, Drive& drive, Memory& memory, std::int64_t now, std::string* why = nullptr);

/// The player goes on from the drive: its generation takes the console's place, the console's is moved
/// under `backups`. Empty on success, else a reason for the log; the console's save is then unchanged.
std::string Adopt(const Unit& unit, const Generation& generation, Drive& drive, Memory& memory,
                  const std::filesystem::path& backups, std::int64_t now);
/// The player goes on from the console: this generation is not asked about again, and is never erased.
bool Decline(const Unit& unit, const Generation& generation, Memory& memory);

/// Puts back a save an interrupted Adopt left aside. Call before the save is used.
void Recover(const Unit& unit, const std::filesystem::path& backups);

} // namespace Jadyx::DriveSaves
