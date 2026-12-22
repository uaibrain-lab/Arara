// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// RetroAchievements for the classic consoles, through RetroAchievements' own library (rcheevos,
// externals/rcheevos): the player's account, the game recognized by its file, its achievements
// followed in the console's memory as the game plays, and each unlock told to the player and sent to
// the player's profile. Softcore only: the game keeps its save states, rewind and cheats.
//
// The account is the player's own: they sign in once (on the console or in the Portal), and only the
// name and the token RetroAchievements answers with are kept, never the password. Without an account
// nothing here runs.

#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <stop_token>
#include <string>
#include <utility>
#include <thread>
#include <vector>

#include "jadyx/classic/classic_systems.h"

namespace Jadyx::Classic {

class Core;

/// RetroAchievements' number for the console; 0 where it has none.
unsigned RaConsole(System system, bool wii = false);

/// The player's account as kept: their name and the token RetroAchievements gave for it.
struct RaAccount {
    std::string user, token;
    /// Hardcore: what RetroAchievements counts on its own and puts on leaderboards, with no save
    /// states loaded, no rewind and no cheats while the game plays.
    bool hardcore{};
    [[nodiscard]] bool Valid() const { return !user.empty() && !token.empty(); }
    bool operator==(const RaAccount&) const = default;
};
/// "classic/retroachievements.txt", two lines; empty when there is none.
RaAccount ReadRaAccount(const std::filesystem::path& classic_root);
bool WriteRaAccount(const std::filesystem::path& classic_root, const RaAccount& account);
bool ForgetRaAccount(const std::filesystem::path& classic_root);
std::string SerializeRaAccount(const RaAccount& account);
RaAccount ParseRaAccount(std::string_view text);

/// One HTTP answer. `status` 0: no connection.
struct RaResponse {
    int status{};
    std::string body;
};
/// Posts `body` (form-encoded when `content_type` says so; GET when empty) to `url`, with `agent` as
/// its User-Agent. Runs on a worker; `stop` ends it.
using RaSender = std::function<RaResponse(const std::string& url, const std::string& body, const std::string& content_type,
                                          const std::string& agent, std::stop_token stop)>;

/// Signs in with a name and password once, for the token kept afterwards. Blocks; any thread.
/// Empty token and the server's words on failure.
struct RaSignIn {
    RaAccount account;
    std::string error;
};
RaSignIn SignInToRetroAchievements(const std::string& user, const std::string& password, const RaSender& send,
                                   std::stop_token stop = {});


class Achievements {
public:
    /// What the player is told, briefly, over the game.
    struct Notice {
        enum class Kind { Unlock, Mastered, Game, Unknown, SignInFailed, Offline, Online,
                          LeaderboardStarted, LeaderboardFailed, LeaderboardSubmitted, Reset };
        Kind kind{};
        std::string title;  ///< The achievement's, the leaderboard's or the game's.
        std::string detail; ///< The achievement's description; for Game "5/30"; a leaderboard's score; the server's words on failure.
        unsigned points{};
        std::string picture; ///< The achievement's badge (PNG), when it could be fetched. Reset: reset the game now.
    };
    enum class State { Off, Waiting, Ready, Unknown, Failed };
    /// One of the game's achievements, as the menu lists them.
    struct Row {
        std::string title, description;
        unsigned points{};
        bool unlocked{};
        std::string progress; ///< "3/10", when the achievement measures one.
        bool operator==(const Row&) const = default;
    };

    Achievements(Core& core, unsigned console, RaAccount account, RaSender send);
    ~Achievements();
    Achievements(const Achievements&) = delete;
    Achievements& operator=(const Achievements&) = delete;

    /// After the game loaded: recognizes it by its file (or its bytes, for a cartridge).
    void BeginGame(const std::string& path_utf8, std::span<const std::uint8_t> data);
    /// After each frame the game ran; while it waits (the menu), Idle instead.
    void Frame();
    void Idle();
    /// After a reset of the game.
    void Reset();

    std::optional<Notice> TakeNotice();
    /// The game's achievements; empty while it is not recognized or has none.
    std::vector<Row> List();
    /// The game's title and how many of its achievements the player has, once Ready.
    std::string Title();
    std::pair<unsigned, unsigned> Count();
    [[nodiscard]] State Now() const;
    /// Hardcore is on for this game (the account's choice, kept by RetroAchievements while it plays).
    [[nodiscard]] bool Hardcore() const;

    /// The game's achievements as last seen while it played, kept beside its states for the Portal
    /// ("achievements.txt"): the title on the first line, then one achievement a line.
    static std::string SerializeList(const std::string& title, const std::vector<Row>& rows);
    static std::pair<std::string, std::vector<Row>> ParseList(std::string_view text);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace Jadyx::Classic
