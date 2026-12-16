// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A native engine that breaks inside this process (a corrupted guest stack, a fault in its renderer,
// a teardown that never ends) leaves locks, frames and threads nobody can vouch for. The library is
// never drawn over that. Instead the whole process starts again, back in the library, with the reason
// on screen: the failing thread signals and stays where it is, and a thread made beforehand asks the
// system for the restart. No thread is ended, unwound or resumed. If the system refuses, the app
// closes, and the next opening says why.

#include <filesystem>
#include <optional>
#include <string>

namespace Jadyx::EngineRecovery {

/// Asks the system to start the app again. Returns only if that did not happen.
using Restart = void (*)();

/// Once, before any engine: the folder of the session's small marker file.
void Install(const std::filesystem::path& folder, Restart restart);

/// An engine that runs `path` now. Only one at a time.
class Session {
public:
    explicit Session(const std::string& path);
    ~Session(); ///< The engine ended and released everything; a failure already reported stays.
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
};

/// From any thread in any state: only wakes the recovery. False without a session: nothing will happen.
bool Fail(unsigned code) noexcept;
/// Keeps the calling, failed thread out of the way while the process restarts. Returns if it does not.
void Hold() noexcept;

/// The game whose engine stopped the previous process, once.
std::optional<std::string> TakeStopped();

} // namespace Jadyx::EngineRecovery
