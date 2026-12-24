// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// The Library tab's search, platform filter and arrangement (library_layout.h), on the host.
#include <cstdio>
#include <cstdlib>

#include "jadyx/library/library_layout.h"

using namespace Jadyx;
using namespace Jadyx::LibraryLayout;

namespace {
int failures = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}
LibraryEntry Entry(const wchar_t* name, GamePlatform platform, const char* path = "") {
    LibraryEntry entry;
    entry.name = name;
    entry.platform = platform;
    entry.launch_path = path;
    return entry;
}
} // namespace

int main() {
    Check(TitleMatches(L"The Legend of Zelda", L"zelda"), "a word inside the title");
    Check(TitleMatches(L"Pokémon Emerald", L"pokemon"), "accents fold");
    Check(TitleMatches(L"Spider-Man", L"spider man"), "punctuation and spaces fold");
    Check(TitleMatches(L"GOD OF WAR", L"God of"), "case folds");
    Check(!TitleMatches(L"Halo", L"zelda"), "a title without the search");

    std::vector<LibraryEntry> entries;
    for (int i = 0; i < 9; ++i) entries.push_back(Entry(L"Switch game", GamePlatform::Switch));
    entries.push_back(Entry(L"God of War III Remastered", GamePlatform::NativePort));
    for (int i = 0; i < 3; ++i) entries.push_back(Entry(L"Mario", GamePlatform::Classic, "/games/mario.nes"));
    entries.push_back(Entry(L"Pokémon Emerald", GamePlatform::Classic, "/games/emerald.gba"));
    entries.push_back(Entry(L"Okami", GamePlatform::PS2));

    // One collection: rows of seven, the import tile last.
    auto grid = MakeShelfGrid(entries, Filter::All, {});
    Check(grid.Count() == 16 && grid.import, "every game and the import tile");
    Check(grid.rows.size() == 3 && grid.rows[2].count == 2, "rows of seven");
    Check(grid.Moved(13, Move::Down) == 15, "down to the shorter last row");
    Check(grid.Scroll(14) == ShelfRowHeight, "the focused row stays on the second line");

    // By platform: a section for each, in their order; the import tile in a row of its own.
    ShelfQuery query;
    query.arrangement = Arrangement::ByPlatform;
    grid = MakeShelfGrid(entries, Filter::All, query);
    Check(grid.rows.size() == 7, "two Switch rows, four platforms and the import row");
    Check(grid.rows[0].heading == L"Nintendo Switch" && grid.rows[0].section_count == 9, "Switch first");
    Check(grid.rows[1].heading.empty(), "a section's second row has no title");
    Check(grid.rows[2].heading == L"God of War III" && grid.rows[3].heading == L"PlayStation 2", "then PS4 and PS2");
    Check(grid.rows[4].heading == L"NES" && grid.rows[5].heading == L"GBA", "then the classics in table order");
    Check(grid.rows[6].heading.empty() && grid.rows[6].first == 15, "the import tile closes the grid");
    Check(grid.Moved(8, Move::Down) == 9, "down from Switch to PS4");
    Check(grid.Moved(9, Move::Up) == 7, "up keeps the column where the row is shorter");
    Check(grid.Moved(11, Move::Right) == 12, "right goes on through the section");
    Check(grid.Scroll(7) == 0 && grid.Scroll(9) == grid.rows[1].top, "the row above stays in view");

    // Narrowed: a platform, a search; no import tile.
    query.platform = L"NES";
    grid = MakeShelfGrid(entries, Filter::All, query);
    Check(grid.items.size() == 3 && !grid.import, "only the NES games");
    query.platform.clear();
    query.search = L"pokemon";
    grid = MakeShelfGrid(entries, Filter::All, query);
    Check(grid.items.size() == 1 && grid.rows.size() == 1 && grid.rows[0].heading == L"GBA", "a search by name");
    query.search = L"nothing like it";
    grid = MakeShelfGrid(entries, Filter::All, query);
    Check(grid.Count() == 0 && grid.rows.empty() && grid.Moved(0, Move::Down) == 0, "no result");

    const auto platforms = Platforms(entries);
    Check(platforms.size() == 5 && platforms[0].label == L"Nintendo Switch" && platforms[0].count == 9,
          "the platforms the library holds, with counts");
    Check(ParseShelfArrangement(SerializeShelfArrangement(Arrangement::ByPlatform)) == Arrangement::ByPlatform &&
              ParseShelfArrangement("") == Arrangement::Collection,
          "the arrangement is kept");
    if (failures) return EXIT_FAILURE;
    std::printf("library shelf: ok\n");
    return 0;
}
