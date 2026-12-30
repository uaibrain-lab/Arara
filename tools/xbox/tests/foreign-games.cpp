// SPDX-License-Identifier: GPL-3.0-or-later
// The GoW III folder upload, the deletion of PS2 and GoW III games and the engine's saves.
// g++ -std=c++20 -Isrc tools/xbox/tests/foreign-games.cpp src/jadyx/storage/dump_upload.cpp src/jadyx/library/x360_content.cpp -lcrypto
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include "jadyx/library/foreign_game_files.h"
#include "jadyx/storage/dump_upload.h"
using namespace Jadyx;
namespace fs = std::filesystem;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static std::string Sfo(const std::string& title) {
    std::string s(20, '\0');
    const auto put = [&](std::size_t at, std::uint32_t v) { std::memcpy(s.data() + at, &v, 4); };
    s[1] = 'P'; s[2] = 'S'; s[3] = 'F';
    s.resize(36);
    put(8, 36); put(12, 48); put(16, 1);
    const std::uint32_t entry[4]{0x02040000, 10, 12, 0};
    std::memcpy(s.data() + 20, entry, 16);
    s += std::string{"TITLE_ID\0\0\0\0", 12} + title + std::string(3, '\0');
    return s;
}
static void Write(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream{path, std::ios::binary} << text;
}
static std::string Read(const fs::path& path) {
    std::ifstream in{path, std::ios::binary};
    return {std::istreambuf_iterator<char>{in}, {}};
}
using Content = std::vector<std::pair<std::string, std::string>>;
static Content Dump(const std::string& title = "CUSA01623") {
    return {{"data/big.psarc", std::string(300000, 'x')}, {"data/empty.bin", ""}, {"eboot.bin", std::string{"\x7f" "ELF"} + std::string(60, 'e')},
            {"sce_module/libSceFios2.prx", "fios"}, {"sce_module/libc.prx", "libc"}, {"sce_sys/param.sfo", Sfo(title)}, {"zero", ""}};
}
static std::vector<DumpFile> List(const Content& content) {
    std::vector<DumpFile> files;
    for (const auto& [path, data] : content) files.push_back({path, data.size()});
    return files;
}
static const std::string& Data(const Content& content, const std::string& path) {
    for (const auto& [name, data] : content) if (name == path) return data;
    std::abort();
}
/// Sends what the console asks for next, at most `chunk` bytes.
static UploadResult Step(DumpUpload& upload, const Content& content, std::size_t chunk, bool drop = false) {
    const auto s = upload.Snapshot();
    const auto& data = Data(content, s.path);
    const auto length = std::min<std::size_t>(chunk, data.size() - s.offset);
    return upload.Append(s.id, s.index, s.offset, length, [&](const UploadSink& sink) {
        if (drop) { sink(data.data() + s.offset, length / 2); return false; }
        return sink(data.data() + s.offset, length);
    });
}
static void SendAll(DumpUpload& upload, const Content& content, std::size_t chunk) {
    while (upload.Snapshot().phase == "receiving") CHECK(Step(upload, content, chunk).error.empty());
}

static void Plans() {
    const auto plan = [](const std::vector<std::string>& extra, std::function<void(std::vector<DumpFile>&)> edit = {}) {
        auto files = List(Dump());
        for (const auto& path : extra) files.push_back({path, 1});
        if (edit) edit(files);
        return PlanDump(files);
    };
    CHECK(plan({}).empty());
    for (const auto* bad : {"../x", "a/../x", "/x", "a//b", "a\\b", "c:x", "con", "a/NUL.txt", "x.", "x ", "EBOOT.BIN", "data", "eboot.bin/x", "a\x01", "a/"})
        CHECK(plan({bad}) == "dump_path");
    CHECK(plan({std::string(111, 'a')}) == "dump_path");
    for (const auto* missing : {"eboot.bin", "sce_module/libc.prx", "sce_sys/param.sfo"})
        CHECK(plan({}, [&](auto& f) { std::erase_if(f, [&](const auto& x) { return x.path == missing; }); }) == "dump_files");
    CHECK(plan({}, [](auto& f) { f[0].length = ~0ull; }) == "dump_limit");
    CHECK(plan({}, [](auto& f) { for (std::size_t i = 0; i < DumpUpload::MaxFiles; ++i) f.push_back({"f" + std::to_string(i), 1}); }) == "dump_limit");
    auto files = List(Dump());
    CHECK(PlanDump(files).empty() && files[0].path == "sce_sys/param.sfo" && files[1].path == "eboot.bin");
}

static void Uploads(const fs::path& root) {
    const auto games = root / "games";
    fs::create_directories(games);
    const auto content = Dump();
    const auto target = games / DumpUpload::FolderName;
    std::string id;
    {
        DumpUpload upload{games};
        CHECK(upload.Create(List(content), false).error == "busy"); // Not until the coordinator allows it.
        upload.SetAvailable(true);
        CHECK(upload.Create(List(content), false).status == 201);
        id = upload.Snapshot().id;
        CHECK(!upload.BlockForLocalOperation());
        CHECK(Step(upload, content, 1 << 20).error.empty() && Step(upload, content, 1 << 20).error.empty());
        while (upload.Snapshot().path != "data/big.psarc") CHECK(Step(upload, content, 1 << 20).error.empty());
        CHECK(Step(upload, content, 100000).error.empty());
        CHECK(Step(upload, content, 100000, true).error == "interrupted"); // The connection drops halfway.
        const auto s = upload.Snapshot();
        CHECK(s.phase == "receiving" && s.offset == 100000 && s.received < s.length);
        CHECK(upload.Append(id, s.index, 0, 10, [](const UploadSink&) { return true; }).error == "offset");
        CHECK(upload.Append("0", s.index, s.offset, 10, [](const UploadSink&) { return true; }).status == 404);
        CHECK(upload.Append(id, s.index, s.offset, 200001, [](const UploadSink&) { return true; }).error == "length");
        CHECK(ScanGameLibrary(games).entries.empty()); // Half a game is never listed.
    }
    // The app was closed; bytes past the checkpoint must not count.
    Write(root / "jadyx/transfers/dump/data/data/big.psarc", std::string(150000, 'x') + "garbage");
    {
        DumpUpload upload{games};
        upload.SetAvailable(true);
        auto s = upload.Snapshot();
        CHECK(s.id == id && s.phase == "paused" && s.path == "data/big.psarc" && s.offset == 100000);
        auto other = Dump();
        other[0].second += "y";
        CHECK(upload.Create(List(other), false).error == "dump_other");
        CHECK(upload.Create(List(content), false).status == 200);
        CHECK(upload.Pause(id).error.empty() && Step(upload, content, 10).error == "paused");
        CHECK(upload.BlockForLocalOperation());
        CHECK(upload.Create(List(content), false).error == "busy");
        upload.SetAvailable(true);
        CHECK(upload.Create(List(content), false).status == 200);
        CHECK(upload.Finalize() == "interrupted");
        SendAll(upload, content, 70000);
        s = upload.Snapshot();
        CHECK(s.phase == "ready" && s.received == s.length && s.busy);
        CHECK(upload.Discard(id).error == "busy");
        CHECK(upload.Finalize().empty() && upload.Snapshot().phase == "complete");
    }
    for (const auto& [path, data] : content) CHECK(Read(target / path) == data);
    CHECK(!fs::exists(root / "jadyx/transfers/dump/manifest.json") && !fs::exists(root / "jadyx/transfers/dump/data"));
    const auto scan = ScanGameLibrary(games);
    CHECK(scan.entries.size() == 1 && scan.entries[0].platform == GamePlatform::NativePort);

    DumpUpload upload{games};
    upload.SetAvailable(true);
    CHECK(upload.Snapshot().phase == "idle" && upload.Create(List(content), false).error == "exists");
    fs::remove_all(target);
    // Another game is refused at its first file, an encrypted one at its second.
    const auto wrong = Dump("CUSA00001");
    CHECK(upload.Create(List(wrong), false).status == 201 && Step(upload, wrong, 1 << 20).error == "dump_title");
    CHECK(upload.Create(List(wrong), false).error == "dump_title" && upload.Discard(upload.Snapshot().id).error.empty());
    auto locked = Dump();
    const auto self = [](unsigned flags) {
        std::string s(128, '\0');
        std::memcpy(s.data(), "O\x15=\x1d", 4); s[24] = 1; s[32] = static_cast<char>(flags); s[33] = static_cast<char>(flags >> 8);
        return s;
    };
    locked[2].second = self(0x802);
    CHECK(upload.Create(List(locked), false).status == 201 && Step(upload, locked, 1 << 20).error.empty());
    CHECK(Step(upload, locked, 1 << 20).error == "dump_encrypted" && upload.Discard(upload.Snapshot().id).error.empty());
    locked[2].second = self(0x800);
    CHECK(upload.Create(List(locked), false).status == 201);
    SendAll(upload, locked, 1 << 20);
    // A file the disk lost is noticed before the game is published.
    fs::resize_file(root / "jadyx/transfers/dump/data/data/big.psarc", 5);
    CHECK(upload.Finalize() == "dump_damaged" && !fs::exists(target));
    CHECK(upload.Discard(upload.Snapshot().id).error.empty() && upload.Snapshot().phase == "idle");
}

/// A complete dump: about 1200 voice files for each of eleven languages. It must fit, survive a
/// restart half way, and not push the other games out of the library.
/// A made-up Xbox 360 game on demand: the header names the title and how many data files it has.
static void PackageGame(const fs::path& root) {
    const auto games = root / "package" / "games";
    std::string header(0xB000, '\0');
    header.replace(0, 4, "LIVE");
    const auto be = [&](std::size_t at, std::uint32_t v) { for (int i = 0; i < 4; ++i) header[at + static_cast<std::size_t>(i)] = static_cast<char>(v >> (24 - 8 * i)); };
    be(0x340, 0xAD0E); be(0x344, 0x7000); be(0x360, 0x4D5307E6); be(0x39D, 2); be(0x3A9, 1);
    const Content content{{"AB12", header}, {"AB12.data/Data0000", "first part"}, {"AB12.data/Data0001", "second"}};
    auto files = List(content);
    CHECK(IsPackageDump(files) && PlanDump(files).empty() && files[0].path == "AB12");
    auto odd = files;
    odd.push_back({"readme.txt", 3});
    CHECK(!IsPackageDump(odd) && PlanDump(odd) == "dump_files");
    const auto place = games / "4D5307E6" / "00007000";
    {
        DumpUpload upload{games};
        upload.SetAvailable(true);
        CHECK(upload.Create(files, false).status == 201);
        SendAll(upload, content, 4096);
        CHECK(upload.Snapshot().phase == "ready" && !fs::exists(place / "AB12"));
        CHECK(upload.Finalize().empty() && Read(place / "AB12") == header && Read(place / "AB12.data" / "Data0001") == "second");
    }
    DumpUpload upload{games};
    upload.SetAvailable(true);
    files = List(content);
    CHECK(upload.Create(files, false).status == 201);
    CHECK(Step(upload, content, 1 << 20).error == "dump_exists"); // Told before its data is sent.
    CHECK(upload.Discard(upload.Snapshot().id).status == 204);
    be(0x344, 2); // A DLC is not a game.
    const Content wrong{{"AB12", header}, {"AB12.data/Data0000", "a"}, {"AB12.data/Data0001", "b"}};
    files = List(wrong);
    CHECK(upload.Create(files, false).status == 201 && Step(upload, wrong, 1 << 20).error == "dump_package");
}
static void WholeDump(const fs::path& root) {
    const auto games = root / "whole/games";
    auto content = Dump();
    for (int language = 0; language < 11; ++language)
        for (int i = 0; i < 1200; ++i)
            content.push_back({"LANG" + std::to_string(language) + "/SOUNDS/STREAMS_PS4/VOICE_" + std::to_string(i) + ".XVAG", "v" + std::to_string(i)});
    std::map<std::string, std::string> by_path{content.begin(), content.end()};
    Write(games / "z/after.nsp", "x"); Write(games / "a/before.nsp", "x");
    const auto send = [&](DumpUpload& upload, std::size_t stop) {
        auto s = upload.Snapshot();
        while (s.phase == "receiving" && s.index < stop) {
            const auto& data = by_path.at(s.path);
            const auto length = std::min<std::size_t>(1 << 20, data.size() - s.offset);
            CHECK(upload.Append(s.id, s.index, s.offset, length, [&](const UploadSink& sink) { return sink(data.data() + s.offset, length); }).error.empty());
            s = upload.Snapshot();
        }
        return s;
    };
    std::uint64_t reached{};
    {
        DumpUpload upload{games};
        upload.SetAvailable(true);
        CHECK(upload.Create(List(content), false).status == 201);
        reached = send(upload, 6000).index;
    } // As a crash: nobody paused it.
    DumpUpload upload{games};
    upload.SetAvailable(true);
    const auto back = upload.Snapshot();
    CHECK(back.phase == "paused" && back.index > 0 && back.index <= reached);
    CHECK(upload.Create(List(content), false).status == 200);
    send(upload, 9000);
    CHECK(upload.Pause(back.id).error.empty());
    const auto paused = upload.Snapshot().index;
    { DumpUpload again{games}; CHECK(again.Snapshot().index == paused); } // A pause keeps everything.
    CHECK(upload.Create(List(content), false).status == 200);
    CHECK(send(upload, content.size()).phase == "ready" && upload.Finalize().empty());
    for (const auto& [path, data] : content) CHECK(Read(games / DumpUpload::FolderName / path) == data);
    const auto scan = ScanGameLibrary(games);
    CHECK(!scan.limited && scan.entries.size() == 3);
    CHECK(std::count_if(scan.entries.begin(), scan.entries.end(), [](const auto& e) { return e.platform == GamePlatform::NativePort; }) == 1);
    std::vector<DumpFile> many(DumpUpload::MaxFiles + 1);
    CHECK(PlanDump(many) == "dump_limit");
}

/// A classic console's disc in several files: a .cue, .gdi or .m3u with its tracks, under "<console>/<game>".
static void DiscGames(const fs::path& root) {
    const auto games = root / "discs" / "games";
    const std::string cue = "FILE \"Game (Track 1).bin\" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\nFILE \"Game (Track 2).bin\" BINARY\r\n  TRACK 02 AUDIO\r\n";
    const Content content{{"ps1/Game/Game (Track 2).bin", std::string(5000, 'b')}, {"ps1/Game/Game.cue", cue},
                          {"ps1/Game/Game (Track 1).bin", std::string(9000, 'a')}};
    auto files = List(content);
    CHECK(IsDiscSet(files) && PlanDump(files).empty() && files[0].path == "ps1/Game/Game.cue"); // The list first.
    // Not a disc of a known console, two games, a stray file, a folder deeper, a .gdi off the Dreamcast.
    const auto refused = [&](std::vector<DumpFile> edit) { return !IsDiscSet(edit); };
    CHECK(refused({{"nes/Game/Game.cue", 10}, {"nes/Game/a.bin", 10}}));
    CHECK(refused({{"ps1/Game/Game.cue", 10}, {"ps1/Other/a.bin", 10}}));
    CHECK(refused({{"ps1/Game/Game.cue", 10}, {"ps1/Game/readme.txt", 10}}));
    CHECK(refused({{"ps1/Game/x/Game.cue", 10}, {"ps1/Game/x/a.bin", 10}}));
    CHECK(refused({{"ps1/Game/Game.gdi", 10}, {"ps1/Game/track01.bin", 10}}));
    CHECK(refused({{"ps1/Game/a.bin", 10}})); // No list: the console cannot tell the tracks' order.
    CHECK(!refused({{"dreamcast/Game/disc.gdi", 10}, {"dreamcast/Game/track01.bin", 10}, {"dreamcast/Game/track02.raw", 10}}));
    // What each list names.
    const std::set<std::string> names{"game (track 1).bin", "game (track 2).bin", "track01.bin", "track03.bin", "disc 1.cue"};
    CHECK(DiscListMissing("Game.cue", cue, names).empty());
    CHECK(DiscListMissing("Game.cue", "FILE \"Lost.bin\" BINARY\n", names) == std::vector<std::string>{"Lost.bin"});
    CHECK(DiscListMissing("Game.cue", "FILE track01.bin BINARY\n", names).empty());
    CHECK(DiscListMissing("Game.cue", "FILE \"../track01.bin\" BINARY\n", names).size() == 1); // Only beside the list.
    CHECK(DiscListMissing("Game.cue", "REM nothing\n", names).size() == 1); // A list that names nothing.
    CHECK(DiscListMissing("disc.gdi", "3\n1 0 4 2352 track01.bin 0\n2 600 0 2352 \"track02.raw\" 0\n3 45000 4 2352 track03.bin 0\n", names) ==
          std::vector<std::string>{"track02.raw"});
    CHECK(DiscListMissing("Game.m3u", "#EXTM3U\nDisc 1.cue\n\nDisc 2.cue\n", names) == std::vector<std::string>{"Disc 2.cue"});
    CHECK(DiscListMissing("game.ccd", "[CloneCD]\n", std::set<std::string>{"game.img"}).empty());
    {
        DumpUpload upload{games};
        upload.SetAvailable(true);
        files = List(content);
        CHECK(upload.Create(files, false).status == 201);
        SendAll(upload, content, 4096);
        CHECK(upload.Snapshot().phase == "ready" && upload.Finalize().empty());
        for (const auto& [path, data] : content) CHECK(Read(games / path) == data);
        CHECK(!fs::exists(root / "discs" / "jadyx" / "transfers" / "dump" / "manifest.json"));
        const auto scan = ScanGameLibrary(games);
        CHECK(scan.entries.size() == 1 && scan.entries[0].platform == GamePlatform::Classic &&
              scan.entries[0].relative_path.filename() == "Game.cue");
        CHECK(ClassicDiscFolder(games, "ps1/Game/Game.cue")); // What the Portal sends, it can delete.
    }
    {
        // Two discs sent without an .m3u: one is made, in the order of the discs, and the game is one entry.
        CHECK(MakeDiscPlaylist({"G (Disc 10).cue", "G (Disc 2).cue", "G (Disc 2).bin", "G (Disc 1).cue"}) ==
              "G (Disc 1).cue\nG (Disc 2).cue\nG (Disc 10).cue\n");
        CHECK(MakeDiscPlaylist({"G.cue", "G.bin"}).empty() && MakeDiscPlaylist({"a.cue", "b.cue", "G.m3u"}).empty());
        const Content two{{"ps1/Duo/Duo (Disc 1).cue", "FILE \"Duo (Disc 1).bin\" BINARY\n"}, {"ps1/Duo/Duo (Disc 1).bin", "one"},
                          {"ps1/Duo/Duo (Disc 2).cue", "FILE \"Duo (Disc 2).bin\" BINARY\n"}, {"ps1/Duo/Duo (Disc 2).bin", "two"}};
        DumpUpload upload{games};
        upload.SetAvailable(true);
        files = List(two);
        CHECK(upload.Create(files, false).status == 201);
        SendAll(upload, two, 4096);
        CHECK(upload.Finalize().empty());
        CHECK(Read(games / "ps1/Duo/Duo.m3u") == "Duo (Disc 1).cue\nDuo (Disc 2).cue\n");
        const auto scan = ScanGameLibrary(games);
        CHECK(std::count_if(scan.entries.begin(), scan.entries.end(), [](const auto& e) {
                  return e.relative_path.parent_path() == "ps1/Duo"; }) == 1);
        CHECK(ClassicDiscFolder(games, "ps1/Duo/Duo.m3u") && RemoveClassicRom(games, "ps1/Duo/Duo.m3u").empty() &&
              !fs::exists(games / "ps1/Duo"));
    }
    {
        // Two discs as CHDs in an .m3u, with a LibCrypt subchannel: one game in the library, deleted whole.
        const Content chds{{"ps1/Epic/Epic.m3u", "Epic (Disc 1).chd\nEpic (Disc 2).chd\n"}, {"ps1/Epic/Epic (Disc 1).chd", "one"},
                           {"ps1/Epic/Epic (Disc 2).chd", "two"}, {"ps1/Epic/Epic (Disc 1).sbi", "sbi"}};
        DumpUpload upload{games};
        upload.SetAvailable(true);
        files = List(chds);
        CHECK(IsDiscSet(files) && upload.Create(files, false).status == 201);
        SendAll(upload, chds, 4096);
        CHECK(upload.Finalize().empty());
        const auto scan = ScanGameLibrary(games);
        CHECK(std::count_if(scan.entries.begin(), scan.entries.end(), [](const auto& e) {
                  return e.relative_path.parent_path() == "ps1/Epic"; }) == 1);
        CHECK(std::any_of(scan.entries.begin(), scan.entries.end(), [](const auto& e) { return e.relative_path == "ps1/Epic/Epic.m3u"; }));
        CHECK(ClassicDiscFolder(games, "ps1/Epic/Epic.m3u") && RemoveClassicRom(games, "ps1/Epic/Epic.m3u").empty() &&
              !fs::exists(games / "ps1/Epic"));
    }
    DumpUpload upload{games};
    upload.SetAvailable(true);
    files = List(content);
    CHECK(upload.Create(files, false).error == "dump_exists"); // Sent before: told at once.
    // A list that names a file not sent is told as soon as the list is whole.
    const Content short_disc{{"saturn/Short/Short.cue", "FILE \"Short (Track 1).bin\" BINARY\nFILE \"Short (Track 2).bin\" BINARY\n"},
                             {"saturn/Short/Short (Track 1).bin", "track"}};
    files = List(short_disc);
    CHECK(upload.Create(files, false).status == 201 && Step(upload, short_disc, 1 << 20).error == "dump_disc");
    CHECK(upload.Discard(upload.Snapshot().id).status == 204 && !fs::exists(games / "saturn" / "Short"));
}

static void Removals(const fs::path& root) {
    const auto games = root / "removal", trash = root / "trash";
    const auto dump = [&](const fs::path& folder) { for (const auto& [path, data] : Dump()) Write(folder / path, data); };
    Write(games / "ps2/a.ps2.iso", "x"); Write(games / "ps2/b.chd", "x"); Write(games / "c.nsp", "x");
    CHECK(RemoveDiscImage(games, "ps2/a.ps2.iso").empty() && fs::exists(games / "ps2/b.chd"));
    CHECK(RemoveDiscImage(games, "ps2/b.chd").empty() && !fs::exists(games / "ps2") && fs::exists(games));
    CHECK(RemoveDiscImage(games, "c.nsp") == "game" && RemoveDiscImage(games, "../removal/c.nsp") == "game" && fs::exists(games / "c.nsp"));
    // Classic games: one file goes, a CUE with its tracks stays, another kind of file is refused.
    Write(games / "nes/mario.nes", "x"); Write(games / "ps1/game.cue", "x"); Write(games / "ps1/game.bin", "x");
    Write(games / "ps1/other.chd", "x");
    CHECK(ClassicSingleFile("nes/mario.nes") && !ClassicSingleFile("ps1/game.cue") && ClassicSingleFile("ps1/other.chd"));
    CHECK(RemoveClassicRom(games, "nes/mario.nes").empty() && !fs::exists(games / "nes"));
    CHECK(RemoveClassicRom(games, "ps1/game.cue") == "game" && fs::exists(games / "ps1/game.bin"));
    CHECK(RemoveClassicRom(games, "c.nsp") == "game" && RemoveClassicRom(games, "../removal/ps1/other.chd") == "game");
    CHECK(RemoveClassicRom(games, "ps1/other.chd").empty() && fs::exists(games / "ps1/game.cue"));
    // A disc in several files with a folder to itself goes whole; one that shares its folder stays.
    const std::string two = "FILE \"Disc (Track 1).bin\" BINARY\nFILE \"Disc (Track 2).bin\" BINARY\n";
    Write(games / "ps1/Disc/Disc.cue", two); Write(games / "ps1/Disc/Disc (Track 1).bin", "a"); Write(games / "ps1/Disc/Disc (Track 2).bin", "b");
    CHECK(ClassicDiscFolder(games, "ps1/Disc/Disc.cue") && !ClassicDiscFolder(games, "ps1/game.cue"));
    Write(games / "ps1/Disc/readme.txt", "hi");
    CHECK(!ClassicDiscFolder(games, "ps1/Disc/Disc.cue") && RemoveClassicRom(games, "ps1/Disc/Disc.cue", trash) == "game");
    fs::remove(games / "ps1/Disc/readme.txt");
    CHECK(RemoveClassicRom(games, "ps1/Disc/Disc.cue", trash).empty() && !fs::exists(games / "ps1/Disc") && fs::exists(games / "ps1/game.cue"));
    // Two discs in one folder: the .m3u is the game, a disc's own .cue is not.
    Write(games / "ps1/Two/Two.m3u", "Two (Disc 1).cue\nTwo (Disc 2).cue\n");
    Write(games / "ps1/Two/Two (Disc 1).cue", "FILE \"Two (Disc 1).bin\" BINARY\n"); Write(games / "ps1/Two/Two (Disc 1).bin", "1");
    Write(games / "ps1/Two/Two (Disc 2).cue", "FILE \"Two (Disc 2).bin\" BINARY\n"); Write(games / "ps1/Two/Two (Disc 2).bin", "2");
    CHECK(!ClassicDiscFolder(games, "ps1/Two/Two (Disc 1).cue") && ClassicDiscFolder(games, "ps1/Two/Two.m3u"));
    CHECK(RemoveClassicRom(games, "ps1/Two/Two.m3u").empty() && !fs::exists(games / "ps1/Two"));
    // A track the list does not name, or a folder inside, keeps the folder.
    Write(games / "saturn/Sat/Sat.cue", "FILE Sat.bin BINARY\n"); Write(games / "saturn/Sat/Sat.bin", "s"); Write(games / "saturn/Sat/Other.bin", "o");
    CHECK(!ClassicDiscFolder(games, "saturn/Sat/Sat.cue"));
    fs::remove(games / "saturn/Sat/Other.bin"); Write(games / "saturn/Sat/extra/x.bin", "x");
    CHECK(!ClassicDiscFolder(games, "saturn/Sat/Sat.cue"));
    fs::remove_all(games / "saturn/Sat/extra");
    CHECK(ClassicDiscFolder(games, "saturn/Sat/Sat.cue") && RemoveClassicRom(games, "saturn/Sat/Sat.cue").empty() && !fs::exists(games / "saturn"));
    dump(games / "gow"); dump(games / "mixed"); dump(games);
    Write(games / "mixed/other.chd", "x");
    CHECK(RemoveDumpFolder(games, "gow/eboot.bin", trash).empty() && !fs::exists(games / "gow") && !fs::exists(trash / "removed-0"));
    CHECK(RemoveDumpFolder(games, "mixed/eboot.bin", trash) == "dump_shared" && fs::exists(games / "mixed/eboot.bin"));
    CHECK(RemoveDumpFolder(games, "eboot.bin", trash) == "dump_root" && fs::exists(games / "eboot.bin"));
    CHECK(RemoveDumpFolder(games, "gow/eboot.bin", trash) == "game");
    CHECK(RemoveDumpFolder(games / "x", "../mixed/eboot.bin", trash) == "game");
}

static void Saves(const fs::path& root) {
    const auto title = root / "user/savedata/1/CUSA01623";
    std::string param(1328, '\0');
    param.replace(0, 14, "God of War III"); param.replace(128, 5, "Ol\xc3\xadmp"); param.replace(256, 2, "\xff\xfe");
    const auto slot = title / ".arara-save/SLOT00";
    const std::string now = "g-00000002-0000abcd", old = "g-00000001-0000abcd";
    Write(slot / now / "data/save.bin", "12345"); Write(slot / now / "meta/param.bin", param); Write(slot / "current", now);
    Write(slot / old / "data/save.bin", "older");
    Write(title / "SLOT00/legacy.bin", "legacy"); // Replaced by the generation above.
    Write(title / "SLOT01/plain.bin", "plain"); Write(title / "SLOT01.sce_sys/param.bin", param);
    Write(title / ".arara-save/SLOT02/current", "deleted"); Write(title / "SLOT02/x", "x");
    Write(title / ".arara-save/SLOT03" / now / "data/x", "unfinished");
    Write(title / ".arara-save/SLOT04/current", "../../evil");
    Write(root / "user/savedata/1/CUSA01623.memory/memory.dat", "m");
    const auto saves = ListGow3Saves(root / "user");
    CHECK(saves.size() == 2);
    for (const auto& save : saves) {
        CHECK(save.title == "God of War III" && save.subtitle == "Ol\xc3\xadmp" && save.detail.empty() && save.bytes == 5 && save.modified > 1600000000);
        CHECK(save.id == "1/CUSA01623/SLOT00" ? save.folder == slot / now : save.id == "1/CUSA01623/SLOT01" && save.folder == title / "SLOT01");
    }
    CHECK(ListGow3Saves(root / "absent").empty());
}

int main() {
    const auto root = fs::temp_directory_path() / "arara-foreign-games";
    fs::remove_all(root);
    Plans();
    Uploads(root);
    WholeDump(root);
    PackageGame(root);
    DiscGames(root);
    Removals(root);
    Saves(root);
    fs::remove_all(root);
    std::puts("PASS: GoW III folder upload (resume, refusals, publication), classic discs in several files, PS2 and GoW III deletion, engine saves");
}
