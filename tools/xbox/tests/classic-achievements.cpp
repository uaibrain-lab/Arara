// SPDX-License-Identifier: GPL-3.0-or-later
// RetroAchievements for the classic consoles (classic_achievements.*) against classic-fake-core.cpp
// and a pretend server: the account kept, a sign-in, and a game the server does not know.
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <thread>
#include "jadyx/classic/classic_achievements.h"
#include "jadyx/classic/classic_core.h"

using namespace Jadyx::Classic;
namespace fs = std::filesystem;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static std::atomic<int> calls{};

static RaResponse Server(const std::string& url, const std::string& body, const std::string&, const std::string& agent, std::stop_token) {
    ++calls;
    if (url.find("retroachievements.org") == std::string::npos || agent.empty()) return {};
    if (body.find("r=login2") != std::string::npos) {
        if (body.find("p=wrong") != std::string::npos) return {200, R"({"Success":false,"Error":"Invalid User/Password combination. Please try again"})"};
        return {200, R"({"Success":true,"User":"Gustavo","Token":"t0k3n","Score":10,"SoftcoreScore":5,"Messages":0})"};
    }
    if (body.find("r=gameid") != std::string::npos) return {200, R"({"Success":true,"GameID":0})"};
    return {200, R"({"Success":true})"};
}

int main(int argc, char** argv) {
    CHECK(RaConsole(System::PlayStation) == 12 && RaConsole(System::Snes) == 3 && RaConsole(System::GameCube, true) == 19);
    const RaAccount kept{"Gustavo", "t0k3n"};
    CHECK(ParseRaAccount(SerializeRaAccount(kept)) == kept && ParseRaAccount("user=a\r\ntoken=b\r\n") == (RaAccount{"a", "b"}));
    const auto root = fs::temp_directory_path() / "arara-ra-test";
    fs::remove_all(root);
    fs::create_directories(root);
    CHECK(!ReadRaAccount(root).Valid() && WriteRaAccount(root, kept) && ReadRaAccount(root) == kept);
    CHECK(ForgetRaAccount(root) && !ReadRaAccount(root).Valid());
    RaAccount hard{"Gustavo", "t0k3n", true};
    CHECK(ParseRaAccount(SerializeRaAccount(hard)) == hard && !ParseRaAccount(SerializeRaAccount(kept)).hardcore);
    // The list kept for the Portal: tabs and new lines in the server's words never break a row.
    const std::vector<Achievements::Row> rows{{"First\tsteps", "Clear 1-1\nfast", 5, true, ""}, {"Collector", "100 coins", 10, false, "40/100"}};
    const auto list = Achievements::ParseList(Achievements::SerializeList("Super Game", rows));
    CHECK(list.first == "Super Game" && list.second.size() == 2 && list.second[0].title == "First steps" &&
          list.second[0].description == "Clear 1-1 fast" && list.second[0].unlocked && list.second[1] == rows[1]);
    CHECK(Achievements::ParseList("").second.empty() && Achievements::ParseList("T\nbroken line\n").second.empty());

    auto signed_in = SignInToRetroAchievements("Gustavo", "right", Server);
    CHECK(signed_in.error.empty() && signed_in.account == kept);
    auto refused = SignInToRetroAchievements("Gustavo", "wrong", Server);
    CHECK(!refused.account.Valid() && refused.error.find("Invalid") != std::string::npos);

    if (argc < 2) { std::puts("classic-achievements ok (no fake core given)"); return 0; }
    std::string error;
    auto library = OpenLibrary(argv[1], error);
    CHECK(library);
    CoreSetup setup;
    setup.system_dir = root / "system";
    setup.save_dir = root / "saves";
    auto core = Core::Open(std::move(library), std::move(setup), error);
    CHECK(core);
    const std::vector<std::uint8_t> rom(64 * 1024, 0x5a);
    {
        Achievements off{*core, RaConsole(System::Snes), {}, Server};
        off.BeginGame("game.sfc", rom);
        off.Frame();
        off.Idle();
        CHECK(off.Now() == Achievements::State::Off && !off.TakeNotice() && calls == 2);
    }
    Achievements on{*core, RaConsole(System::Snes), kept, Server};
    on.BeginGame("game.sfc", rom);
    for (int i = 0; i < 200 && on.Now() == Achievements::State::Waiting; ++i) {
        on.Idle();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    CHECK(on.Now() == Achievements::State::Unknown);
    auto notice = on.TakeNotice();
    CHECK(notice && notice->kind == Achievements::Notice::Kind::Unknown);
    CHECK(on.List().empty() && on.Title().empty());
    std::puts("classic-achievements ok");
    return 0;
}
