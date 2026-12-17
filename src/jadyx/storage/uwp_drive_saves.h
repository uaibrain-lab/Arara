// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// drive_saves.h on the console: which save a game uses, the authorized folder it runs from, and the
// copies still owed. A game's copy is owed from its launch, so one closed from the dashboard (which
// ends the process) is copied the next time the library opens with the drive plugged in.
// MTA workers only; one at a time.

#include <cstdint>
#include <string>
#include "jadyx/storage/drive_saves.h"

namespace Jadyx::DriveSaves {

struct Launch {
    std::string path; ///< The library's launch path; only those on an authorized drive are copied.
    std::uint64_t program{};
    std::string title;
};

/// What the player is asked before the game opens.
struct Question {
    bool open{};
    std::wstring title;
    bool pulse{};  ///< A Pulse session of this console belongs to the save it would replace.
    bool shared{}; ///< PS2: the memory cards hold every game's saves.
    Comparison comparison;
    unsigned choice{}; ///< 0: the drive's, 1: the console's.
};

/// Waits for a copy under way, then compares. True when the player has to choose. A drive that does not
/// answer asks nothing: the game's own check speaks of it. Otherwise the copy is owed from now on.
bool BeforeLaunch(const Launch& launch, Question& question);
/// Carries the choice out, and owes the copy. False when the drive's save could not be brought over.
bool Choose(const Launch& launch, const Question& question);
/// The game opens without asking (the player chose to play without its missing content).
void Owe(const Launch& launch);

struct Report {
    unsigned copied{}, failed{}, missing{}; ///< `missing`: its drive is not plugged in; still owed.
};
/// Copies what is owed.
Report CopyOwed();
/// How many games have a save on an authorized folder, for the player who has just chosen it.
unsigned CountOn(const std::string& token);
/// Cheap, any thread: whether there is something to copy.
bool AnythingOwed();

} // namespace Jadyx::DriveSaves
