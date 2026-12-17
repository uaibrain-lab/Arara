// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// Made-up packages, executables and discs: nothing here comes from a game.
// g++ -std=c++20 -fsanitize=address,undefined -Isrc tools/xbox/tests/x360-content.cpp src/jadyx/library/x360_content.cpp
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include "jadyx/library/game_library.h"
#include "jadyx/library/x360_content.h"
using namespace Jadyx;
namespace fs = std::filesystem;
static void Be(std::string& s, std::size_t at, std::uint64_t v, int n) {
    for (int i = 0; i < n; ++i) s[at + static_cast<std::size_t>(i)] = static_cast<char>(v >> (8 * (n - 1 - i)));
}
static void Le(std::string& s, std::size_t at, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) s[at + static_cast<std::size_t>(i)] = static_cast<char>(v >> (8 * i));
}
static void Wide(std::string& s, std::size_t at, std::u16string_view t) {
    for (const auto c : t) { Be(s, at, c, 2); at += 2; }
}
static std::string Make(std::uint32_t type, std::uint32_t title, std::u16string_view name, char id, std::uint32_t media = 7,
                        std::uint32_t version = 0x00000005, unsigned blocks = 3) {
    std::string s(0xB000 + std::size_t{blocks} * 0x1000, '\0');
    s.replace(0, 4, "LIVE");
    for (int i = 0; i < 20; ++i) s[0x32C + static_cast<std::size_t>(i)] = id;
    Be(s, 0x340, 0xAD0E, 4); Be(s, 0x344, type, 4); Be(s, 0x348, 2, 4);
    Be(s, 0x354, media, 4); Be(s, 0x358, version, 4); Be(s, 0x35C, 0, 4); Be(s, 0x360, title, 4);
    Be(s, 0x379 + 0x1C, blocks, 4);
    Wide(s, 0x411, name); Wide(s, 0x411 + 8 * 256, u"Em português"); Wide(s, 0x1691, u"Jogo É");
    Be(s, 0x1716, 12, 4); s.replace(0x571A, 12, std::string{"\x89PNG\r\n\x1a\n1234", 12});
    return s;
}
static void Write(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream{p, std::ios::binary}.write(s.data(), static_cast<std::streamsize>(s.size()));
}
static std::string Read(const fs::path& p) {
    std::ifstream in{p, std::ios::binary};
    return {std::istreambuf_iterator<char>{in}, {}};
}
static std::string Xex(std::uint32_t title, std::uint32_t media) {
    std::string s(0x400, '\0');
    s.replace(0, 4, "XEX2");
    Be(s, 20, 2, 4); Be(s, 24, 0x00010100, 4); Be(s, 32, 0x00040006, 4); Be(s, 36, 0x200, 4);
    Be(s, 0x200, media, 4); Be(s, 0x20C, title, 4);
    return s;
}
int main() {
    const auto root = fs::temp_directory_path() / "x360-content-test";
    fs::remove_all(root);
    const auto in = root / "in";
    constexpr std::uint32_t Game = 0x4D5307E6, Other = 0x415607D1;
    const X360::Title game{Game, 7, 0, 0};

    Write(in / "tu5", Make(0xB0000, Game, u"Title Update", 'a'));
    Write(in / "tu6", Make(0xB0000, Game, u"Title Update", 'b', 7, 6));
    Write(in / "tu-other-disc", Make(0xB0000, Game, u"Title Update", 'c', 99));
    Write(in / "map", Make(2, Game, u"Map Pack", 'd'));
    Write(in / "map two", Make(2, Game, u"Map Pack 2", 'e'));
    Write(in / "foreign", Make(2, Other, u"Skin", 'f'));
    Write(in / "arcade", Make(0xD0000, Game, u"Arcade", 'g'));
    Write(in / "save", Make(1, Game, u"Save", 'h'));
    Write(in / "noise", "not a package");
    auto cut = Make(2, Game, u"Cut", 'i');
    cut.resize(cut.size() - 1);
    Write(in / "cut", cut);

    // Reading.
    auto p = X360::ReadPackage(in / "tu5");
    assert(p && p->kind == X360::Kind::Update && p->title == (X360::Title{Game, 7, 5, 0}) && p->complete);
    assert(X360::UpdateNumber(p->title) == 5 && p->game == "Jogo \xC3\x89" && p->icon.size() == 12);
    assert(p->content_id == "6161616161616161616161616161616161616161");
    assert(X360::ReadPackage(in / "map", 9)->name == "Em portugu\xC3\xAAs" && X360::ReadPackage(in / "map", 5)->name == "Map Pack");
    assert(!X360::ReadPackage(in / "noise") && !X360::ReadPackage(in / "absent"));
    assert(X360::SameEdition(*p, game) && !X360::SameEdition(*X360::ReadPackage(in / "tu-other-disc"), game));

    // What a file is for.
    const auto check = [&](const char* f) { return X360::CheckContent(X360::ReadPackage(in / f), game); };
    assert(check("tu5").empty() && check("map").empty());
    assert(check("noise") == "x360_package" && check("arcade") == "x360_is_game" && check("save") == "x360_kind");
    assert(check("foreign") == "x360_other:Jogo \xC3\x89" && check("cut") == "x360_incomplete");

    // Titles of executables and discs.
    Write(in / "game.xex", Xex(Game, 7));
    assert(X360::ReadTitle(in / "game.xex") == (X360::Title{Game, 7, 0, 0}));
    for (const std::size_t base : {std::size_t{0}, std::size_t{0xFB20}}) {
        std::string disc(base + 64 * 2048, '\0');
        disc.replace(base + 32 * 2048, 20, "MICROSOFT*XBOX*MEDIA");
        Le(disc, base + 32 * 2048 + 20, 40); Le(disc, base + 32 * 2048 + 24, 2048);
        const auto dir = base + 40 * 2048;
        const auto entry = [&](std::size_t at, int left, int right, std::uint32_t sector, std::uint32_t size, std::string_view name) {
            disc[dir + at] = static_cast<char>(left); disc[dir + at + 2] = static_cast<char>(right);
            Le(disc, dir + at + 4, sector); Le(disc, dir + at + 8, size);
            disc[dir + at + 13] = static_cast<char>(name.size());
            disc.replace(dir + at + 14, name.size(), name);
        };
        entry(0, 0, 8, 1, 1, "aaa"); entry(32, 0, 0, 50, 0x400, "Default.xex");
        disc.replace(base + 50 * 2048, 0x400, Xex(Other, 3));
        Write(in / "disc.iso", disc);
        assert(X360::ReadTitle(in / "disc.iso") == (X360::Title{Other, 3, 0, 0}));
        disc[dir + 2] = 0; // Nothing points at it any more: a loop or a hole never hangs.
        Write(in / "disc.iso", disc);
        assert(!X360::ReadTitle(in / "disc.iso"));
    }
    assert(!X360::ReadTitle(in / "noise") && X360::ReadTitle(in / "arcade")->id == Game);

    // Installing, next to a save that must never change.
    const auto content = root / "xenia" / "content";
    X360::ContentStore store{content, root / "xenia" / "staging"};
    const auto me = X360::PlayerFor("me");
    const auto save = store.SaveFolder(me, Game) / "00000001" / "slot" / "data";
    Write(save, "progress");
    assert(store.List(Game).empty());
    std::uint64_t last{};
    assert(store.Install(in / "tu5", "tu5", game, {}, [&](auto d, auto t) { assert(d <= t); last = d; }).empty() && last == 0xE000);
    assert(store.Install(in / "map", "map", game).empty() && store.Install(in / "map two", "map two", game).empty());
    auto list = store.List(Game);
    assert(list.size() == 3 && list[0].package.kind == X360::Kind::Update && list[0].id.size() == 64);
    assert(list[0].file == content / "0000000000000000" / "4D5307E6" / "000B0000" / "tu5");
    assert(list[2].file.filename() == std::string(40, '6').replace(0, 40, [] { std::string s; for (int i = 0; i < 20; ++i) s += "65"; return s; }()));
    // A newer update replaces it; the same DLC again, under any name, stays one.
    assert(store.Install(in / "tu6", "tu6", game).empty() && store.Install(in / "map", "renamed", game).empty());
    list = store.List(Game);
    assert(list.size() == 3 && X360::UpdateNumber(list[0].package.title) == 6);
    // Refusals change nothing.
    for (const char* bad : {"foreign", "arcade", "cut", "noise"}) assert(!store.Install(in / bad, bad, game).empty());
    std::stop_source stop; stop.request_stop();
    assert(store.Install(in / "tu5", "tu5", game, stop.get_token()) == "interrupted");
    assert(store.List(Game).size() == 3 && fs::is_empty(root / "xenia" / "staging") && store.List(Other).empty());
    // Removing, one by one and down to nothing.
    assert(store.Remove(Game, std::string(64, '0')) == "missing");
    for (const auto& item : store.List(Game)) assert(store.Remove(Game, item.id).empty());
    assert(store.List(Game).empty() && !fs::exists(content / "0000000000000000" / "4D5307E6") && Read(save) == "progress");

    // Players and the saves of another console.
    assert(me == X360::PlayerFor("me") && me != X360::PlayerFor("you") && me >> 52 == 0xE03 && X360::PlayerHex(me).size() == 16);
    auto header = Make(1, Game, u"Save", 'h');
    header.resize(0x971A + 42);
    Be(header, 0x371, X360::PlayerFor("you"), 8);
    const auto folder = store.SaveFolder(me, Game);
    Write(folder / "Headers" / "00000001" / "slot.header", header);
    assert(X360::OwnSaves(folder, me));
    Be(header, 0x371, me, 8);
    assert(Read(folder / "Headers" / "00000001" / "slot.header") == header && Read(save) == "progress");

    // A whole save from elsewhere takes the place of this one, which is kept aside.
    const auto backups = root / "backups", incoming = root / "incoming";
    assert(X360::AdoptSaves(incoming, folder, Game, me, backups) == "x360_save");
    Write(incoming / "00000001" / "other" / "data", "older");
    Be(header, 0x360, Other, 4); Be(header, 0x371, X360::PlayerFor("you"), 8);
    Write(incoming / "Headers" / "00000001" / "other.header", header);
    assert(X360::AdoptSaves(incoming, folder, Game, me, backups) == "x360_save_other" && Read(save) == "progress");
    Be(header, 0x360, Game, 4);
    Write(incoming / "Headers" / "00000001" / "other.header", header);
    assert(X360::AdoptSaves(incoming, folder, Game, me, backups).empty() && !fs::exists(incoming) && !fs::exists(save));
    Be(header, 0x371, me, 8);
    assert(Read(folder / "Headers" / "00000001" / "other.header") == header && Read(folder / "00000001" / "other" / "data") == "older");
    assert(Read(backups / "4D5307E6-1" / "00000001" / "slot" / "data") == "progress");

    // A game in packages: one file, or a file with its data beside it.
    auto god = Make(0x7000, Game, u"Disc Game", 'j');
    Be(god, 0x3A9, 1, 4); Be(god, 0x39D, 2, 4);
    god.resize(0xB000);
    const auto path = in / "4D5307E6" / "00007000" / "ABCD";
    Write(path, god); Write(in / "4D5307E6" / "00007000" / "ABCD.data" / "Data0000", "12345");
    p = X360::ReadPackage(path);
    assert(p->split && p->kind == X360::Kind::Game && !p->complete && p->data_files == 2);
    Write(in / "4D5307E6" / "00007000" / "ABCD.data" / "Data0001", "12345");
    p = X360::ReadPackage(path);
    assert(p->complete && p->bytes == 0xB000 + 10);
    // DLC in two parts: both are installed, replaced and removed together.
    auto wide = Make(2, Game, u"Wide Pack", 'k');
    Be(wide, 0x3A9, 1, 4); Be(wide, 0x39D, 2, 4);
    wide.resize(0xB000);
    Write(in / "wide", wide); Write(in / "wide.data" / "Data0000", "first");
    const auto items = store.List(Game).size();
    assert(check("wide") == "x360_split" && store.Install(in / "wide", "wide", game) == "x360_split");
    Write(in / "wide.data" / "Data0001", std::string(3 << 20, 'z'));
    for (const char* once : {"wide", "wide"}) {
        last = 0;
        assert(store.Install(in / once, "wide", game, {}, [&](auto d, auto t) { assert(d <= t); last = d; }).empty());
        assert(last == 0xB000 + 5 + (3 << 20));
        const auto there = content / "0000000000000000" / "4D5307E6" / "00000002";
        assert(Read(there / "wide") == wide && Read(there / "wide.data" / "Data0000") == "first" && Read(there / "wide.data" / "Data0001").size() == 3 << 20);
        assert(store.List(Game).size() == items + 1 && fs::is_empty(root / "xenia" / "staging"));
    }
    assert(store.Install(in / "wide", "wide2", game).empty() && store.List(Game).size() == items + 1);
    for (const auto& item : store.List(Game))
        if (item.package.split) assert(item.package.complete && store.Remove(Game, item.id).empty());
    assert(store.List(Game).size() == items && !fs::exists(content / "0000000000000000" / "4D5307E6" / "00000002" / "wide.data") &&
           !fs::exists(content / "0000000000000000" / "4D5307E6" / "00000002" / "wide2.data"));
    for (const auto& [text, kind] : {std::pair{"4D5307E6/00007000/ABCD", MediaKind::Xbox360Package},
                                     {"jadyx-usb:/x/Content/0000000000000000/4D5307E6/000D0000/ABCD", MediaKind::Xbox360Package},
                                     {"a/Some Game.x360", MediaKind::Xbox360Package}, {"4D5307E6/00007000/ABCD.data/Data0000", MediaKind::Unknown},
                                     {"4D5307E6/00000002/ABCD", MediaKind::Unknown}, {"4D5307E6/000B0000/tu", MediaKind::Unknown},
                                     {"00007000/ABCD", MediaKind::Unknown}, {"ABCD", MediaKind::Unknown}, {"a/b.x360.iso", MediaKind::Xbox360Disc}})
        assert(ClassifyMediaPath(text) == kind);
    const auto scan = ScanGameLibrary(in);
    assert(std::count_if(scan.entries.begin(), scan.entries.end(), [](const auto& e) { return e.platform == GamePlatform::Xbox360; }) == 2);
    // Deleting a game: its data goes with it, and a .xex among other files is not a whole game.
    assert(X360::RemoveGameFile(in, "4D5307E6/00007000/ABCD").empty() && !fs::exists(in / "4D5307E6") && fs::exists(in));
    assert(X360::RemoveGameFile(in, "../xenia/content").size() && X360::RemoveGameFile(in, "game.xex") == "game" && fs::exists(in / "game.xex"));
    Write(in / "alone" / "default.xex", "x");
    assert(X360::RemoveGameFile(in, "alone/default.xex").empty() && !fs::exists(in / "alone"));
    fs::remove_all(root);
    std::puts("PASS: Xbox 360 packages read, checked, installed, listed and removed without touching a save");
}
