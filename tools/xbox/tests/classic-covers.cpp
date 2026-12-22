// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// Box art lookup for the classic consoles (classic_cover_lookup.h): which picture of libretro's
// thumbnail collection a player's file gets, with names as the collection spells them.
#include <cstdio>
#include <cstdlib>
#include "jadyx/library/classic_cover_lookup.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

using namespace Jadyx::ClassicCover;

int main() {
    const std::vector<std::string> snes{
        "Adventures of Batman _ Robin, The (Europe).png", "Adventures of Batman _ Robin, The (USA).png",
        "Donkey Kong Country (Europe) (En,Fr,De).png", "Donkey Kong Country (USA) (Rev 1).png",
        "Donkey Kong Country (USA).png", "Donkey Kong Country (USA, Europe) (Rev 2) (Virtual Console, Classic Mini, Switch Online).png",
        "Legend of Zelda, The - A Link to the Past (USA).png", "Legend of Zelda, The - A Link to the Past (USA, Europe) (Switch Online).png",
        "Super Mario All-Stars + Super Mario World (USA).png", "Super Mario All-Stars and Super Mario World (Europe).png",
        "Super Mario World (Europe) (Rev 1).png", "Super Mario World (Europe).png", "Super Mario World (USA).png",
        "Super Mario World 2 - Yoshi's Island (USA, Asia) (Rev 1).png", "Super Metroid (Japan, USA) (En,Ja).png",
        "Bahamut Lagoon (Japan) [T-En by DeJap _ Neill Corlett _ Tomato v1.3].png", "Bahamut Lagoon (Japan).png"};
    CHECK(BestPicture(snes, "Super Mario World (USA)") == "Super Mario World (USA).png");
    CHECK(BestPicture(snes, "Super Mario World") == "Super Mario World (USA).png");
    CHECK(BestPicture(snes, "super mario world (europe)") == "Super Mario World (Europe).png");
    CHECK(BestPicture(snes, "Donkey Kong Country") == "Donkey Kong Country (USA).png");
    CHECK(BestPicture(snes, "The Legend of Zelda - A Link to the Past") == "Legend of Zelda, The - A Link to the Past (USA).png");
    CHECK(BestPicture(snes, "Adventures of Batman & Robin, The (Europe)") == "Adventures of Batman _ Robin, The (Europe).png");
    CHECK(BestPicture(snes, "Super Mario All-Stars and Super Mario World") == "Super Mario All-Stars + Super Mario World (USA).png");
    CHECK(BestPicture(snes, "Super Metroid") == "Super Metroid (Japan, USA) (En,Ja).png");
    CHECK(BestPicture(snes, "Bahamut Lagoon") == "Bahamut Lagoon (Japan).png"); // not the fan translation
    CHECK(BestPicture(snes, "Super Mario World 2").empty() && BestPicture(snes, "Zelda").empty() && BestPicture(snes, "").empty());
    const std::vector<std::string> gc{"Legend of Zelda, The - The Wind Waker (Europe) (En,Fr,De,Es,It).png",
                                      "Legend of Zelda, The - The Wind Waker (USA).png", "Super Smash Bros. Melee (USA).png"};
    CHECK(BestPicture(gc, "The Legend of Zelda The Wind Waker") == "Legend of Zelda, The - The Wind Waker (USA).png");
    CHECK(BestPicture(gc, "Super Smash Bros Melee") == "Super Smash Bros. Melee (USA).png");
    const std::vector<std::string> psx{"Final Fantasy VII (Europe) (Disc 1).png", "Final Fantasy VII (USA) (Disc 1).png",
                                       "Final Fantasy VII (USA) (Disc 2).png"};
    CHECK(BestPicture(psx, "Final Fantasy VII") == "Final Fantasy VII (USA) (Disc 1).png");

    CHECK(Repository(Jadyx::Classic::System::GameCube) == "Nintendo_-_GameCube" &&
          Repository(Jadyx::Classic::System::GameCube, true) == "Nintendo_-_Wii" &&
          Repository(Jadyx::Classic::System::MegaDrive) == "Sega_-_Mega_Drive_-_Genesis");
    CHECK(PictureUrl("Sony_-_PlayStation", "Crash Bandicoot (USA).png") ==
          "https://raw.githubusercontent.com/libretro-thumbnails/Sony_-_PlayStation/master/Named_Boxarts/Crash%20Bandicoot%20(USA).png");
    CHECK(PictureUrl("x", "A, B _ C's.png").ends_with("/A%2C%20B%20_%20C%27s.png"));
    const std::string top = R"({"sha":"1","tree":[{"path":"Named_Snaps","type":"tree","sha":"aa"},{"path":"Named_Boxarts","type":"tree","sha":"bb"}]})";
    CHECK(FolderSha(top) == "bb" && FolderSha("not json").empty() && FolderSha(R"({"tree":[]})").empty());
    const std::string tree = R"({"tree":[{"path":"A (USA).png","type":"blob"},{"path":"readme.txt","type":"blob"},{"path":"x","type":"tree"}]})";
    CHECK(PictureNames(tree) == std::vector<std::string>{"A (USA).png"} && PictureNames("[").empty());
    CHECK(IsPng(std::string{"\x89PNG\r\n\x1a\n", 8} + "data") && !IsPng("GIF89a....."));
    // The pencil's choices: every word of what the player typed, the best releases first.
    {
        const std::vector<std::string> names{"Crash Bandicoot (Europe).png", "Crash Bandicoot (USA).png",
                                             "Crash Bandicoot 2 - Cortex Strikes Back (USA).png", "Spyro the Dragon (USA).png",
                                             "Crash Bandicoot (USA) (Demo).png"};
        const auto found = Candidates(names, "crash bandicoot");
        CHECK(found.size() == 4 && found[0] == "Crash Bandicoot (USA).png" && found.back() == "Crash Bandicoot (USA) (Demo).png");
        CHECK(Candidates(names, "cortex").size() == 1 && Candidates(names, "zelda").empty() && Candidates(names, "  ").empty());
        CHECK(Candidates(names, "crash", 2).size() == 2);
    }
    std::puts("classic covers: ok");
}
