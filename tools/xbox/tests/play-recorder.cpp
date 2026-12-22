// SPDX-License-Identifier: GPL-3.0-or-later
// Runs against the real achievement store. Build (Linux), with CORE = the achievementstest checkout:
//   g++ -std=c++20 -fsanitize=address,undefined -Isrc -I$CORE/include tools/xbox/tests/play-recorder.cpp \
//     $CORE/src/{store,catalog,profile,session}.cpp -lsqlite3 -lpthread
#undef NDEBUG
#include "jadyx/achievements/play_library.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <memory>
using namespace Jadyx::AchievementView;
namespace A=arara::achievements;
using namespace std::chrono_literals;
static PlayRecorder::Launch Make(A::Game game,std::string id,std::string source={},EarlierPlay earlier={}){
    return {std::move(game),earlier,std::move(id),1'800'000'000,std::move(source)};
}
int main(){
    // Identity: base title id for any update or program of it; serials; a file name as last resort.
    const auto zelda=PlayedGame(PlayPlatform::Switch,0x0100F2C0115B6001,"","x","Zelda");
    assert(zelda.id=="switch:0100f2c0115b6000"&&zelda.platform=="switch"&&zelda.title=="Zelda");
    const auto gow=PlayedGame(PlayPlatform::Gow3,0,"","eboot","God of War III Remastered");
    assert(gow.id=="ps4:gow3"&&gow.platform=="ps4");
    assert(PlayedGame(PlayPlatform::Ps2,0,"SLUS-20946","a","").id=="ps2:SLUS-20946");
    assert(PlayedGame(PlayPlatform::Ps2,0,"","Okami","").id=="ps2:file:Okami");
    std::string wide(399,'a');wide+="\xC3\xA9";
    assert(PlayedGame(PlayPlatform::Ps2,0,"",wide,"").id.size()==9+399);
    // A classic game: its console in the id, "classic" as its platform, as the library registers it.
    const auto hercules=PlayedGame(PlayPlatform::Classic,0,"psx","Hercules (USA)","");
    assert(hercules.id=="psx:file:Hercules (USA)"&&hercules.platform=="classic");

    const auto path=std::filesystem::temp_directory_path()/"play-recorder.sqlite3";
    for(const char* tail:{"","-wal","-shm"})std::filesystem::remove(path.string()+tail);
    {
        A::Store store(path.string());A::SessionService sessions(store);
        store.create_and_select_profile("me","Gustavo");
        // The old history comes in once, however often the library registers the game.
        assert(RegisterPlayedGame(store,zelda,{7200,4,1'700'000'000}));
        assert(!RegisterPlayedGame(store,zelda,{7300,5,1'700'000'100}));
        assert(store.recap("me").seconds==7200&&store.recap("me").sessions==4);
        // The library's registration first, then a session of the same classic game: one game, no refusal.
        {
            auto listed=hercules;listed.platform="classic";
            store.upsert_game(listed);
            assert(!RegisterPlayedGame(store,hercules));
        }

        {
            PlayRecorder recorder(store,sessions,[&]{return Make(zelda,"s1",{},{9000,6,1'700'000'200});},{},5ms);
            recorder.Played(90);recorder.Played(40);
            std::this_thread::sleep_for(60ms);
            recorder.Played(125);
            assert(!recorder.Earned(1,-1,1'800'000'001)); // counts time only
        }
        auto recap=store.recap("me");
        assert(recap.seconds==7325&&recap.sessions==5&&recap.longest_session==125);

        // GoW III: awards reach the profile with the platinum that came along, exactly once.
        A::Definition d{"ps4:gow3","0","ps4-native","Platina","","","platinum",0,false,true};
        store.upsert_game(gow);store.upsert_definition(d);
        for(const char* id:{"1","2"}){d.id=id;d.tier="bronze";d.title=std::string{"Trofeu "}+id;store.upsert_definition(d);}
        {
            PlayRecorder recorder(store,sessions,[&]{return Make(gow,"s2","ps4-native");},{},5ms);
            assert(recorder.Earned(1,-1,1'800'000'010));
            assert(recorder.Earned(2,0,1'800'000'020));
            assert(recorder.Earned(2,0,1'800'000'030));
            recorder.Played(10);
        }
        recap=store.recap("me");
        assert(recap.earned==3&&recap.platinum==1&&recap.seconds==7335);
        assert(store.history("me").size()==3);

        // A second recorder while one is live is refused without touching the first.
        {
            std::string said;std::mutex m;
            PlayRecorder one(store,sessions,[&]{return Make(gow,"s3","ps4-native");},{},5ms);
            one.Played(7);std::this_thread::sleep_for(60ms);
            {
                PlayRecorder two(store,sessions,[&]{return Make(zelda,"s4");},[&](std::string s){std::lock_guard l(m);said=s;},5ms);
                two.Played(1000);std::this_thread::sleep_for(60ms);
                assert(!two.Earned(1,-1,1'800'000'040));
            }
            std::lock_guard l(m);assert(said.find("finish active session")!=std::string::npos);
        }
        assert(store.recap("me").seconds==7342);
        // A launch whose preparation fails never reaches the game as an error.
        {PlayRecorder bad(store,sessions,[]()->PlayRecorder::Launch{throw std::runtime_error("x");},{},5ms);bad.Played(5);}
        // Removing the game from the console keeps every number.
        store.set_installed(zelda.id,false);
        assert(store.recap("me").seconds==7342&&store.recap("me").top_games.front().id==zelda.id);
        {   // The library names what is there, and only what it has read can be called missing.
            int decoded=0;
            const auto okami=PlayedGame(PlayPlatform::Ps2,0,"SLUS-21115","x","Okami");
            const auto cover=[&]{++decoded;return std::optional<A::Image>{A::Image{1,1,{1,2,3,255}}};};
            std::vector<LibraryGame> games{{zelda,{},true,{}},{okami,{600,2,1'700'000'050},true,cover}};
            SyncPlayedLibrary(store,games);SyncPlayedLibrary(store,games);
            auto rows=store.games("me");
            const auto row=[&](const std::string& id){return *std::find_if(rows.begin(),rows.end(),[&](const auto& r){return r.game_id==id;});};
            assert(decoded==1&&row(okami.id).installed&&!row(okami.id).artwork.empty()&&row(okami.id).played_seconds==600);
            games[1].identified=false;SyncPlayedLibrary(store,games);rows=store.games("me");
            assert(row(okami.id).installed);
            games.pop_back();SyncPlayedLibrary(store,games);rows=store.games("me");
            assert(!row(okami.id).installed&&row(okami.id).played_seconds==600&&row(zelda.id).installed);
            assert(store.recap("me").seconds==7942);
        }
        // With a second profile nobody can tell whose older hours they were.
        store.create_profile("you","Iago");
        assert(!RegisterPlayedGame(store,PlayedGame(PlayPlatform::Ps2,0,"SLUS-20946","a","Okami"),{60,1,1'700'000'000}));
        assert(store.recap("you").seconds==0);
    }
    {   // After a restart the same numbers are there.
        A::Store store(path.string());A::SessionService sessions(store);
        assert(store.recap("me").seconds==7942&&store.recap("me").earned==3);
    }
    std::puts("PASS play recorder");
}
