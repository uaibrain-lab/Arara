// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The library screen's geometry and focus, shared by the canvas that draws it and the input that
// moves on it (1280x720 layout units). Three tabs under one header: Home, where the focused game
// fills the hero and one row of square covers sits in focus under it (the pinned and played games
// first, the rail, then the whole collection seven to a row); Library, the collection as a grid
// under a filter; and Settings. Moving between rows scrolls so the focused row lands in the same
// place.

#include <algorithm>
#include <cstddef>
#include <cwctype>
#include <string>
#include <string_view>
#include <vector>

#include "jadyx/library/game_library.h"

namespace Jadyx::LibraryLayout {

inline constexpr float Margin = 64;
inline constexpr std::size_t Columns = 7;
inline constexpr float Tile = 144;
inline constexpr float Gutter = 24;
inline constexpr float Stride = Tile + Gutter; ///< 7 tiles and 6 gutters fill 1152 = 1280 - 2x64.
/// The focused row's covers, on screen.
inline constexpr float RowTop = 474;
/// One row: the cover, its title and meta line, and the gap to the next.
inline constexpr float RowHeight = 216;
/// A section title above a section's first row.
inline constexpr float HeadingHeight = 42;

// The header's two buttons and the hero's actions (their widths follow their labels: the canvas
// reports them for the pointer, see Hits).
inline constexpr float HeaderTop = 34;
inline constexpr float HeaderButtonHeight = 40;
inline constexpr float PillTop = 360;
inline constexpr float PillHeight = 44;
// The footer's prompts end about 36 above the bottom: inside a TV's safe area.
inline constexpr float FooterTop = 650;

/// The rail holds the pinned games, then the played ones (the library's order puts them first),
/// at most one row of them.
inline std::size_t RailCount(const std::vector<LibraryEntry>& entries) {
    std::size_t count = 0;
    while (count < std::min(entries.size(), Columns) &&
           (entries[count].pinned || entries[count].last_played > 0))
        ++count;
    return count;
}

enum class LibraryTab : unsigned { Home, Library, Online, Settings, Count };

/// The focus: an entry, and whether it is focused in the rail (the same game also has a place
/// in the collection).
struct Focus {
    std::size_t selected{};
    bool rail{};
};

/// The row the focus is on, counting the rail as row 0 when there is one.
inline std::size_t RowOf(Focus focus, std::size_t rail_count) {
    if (focus.rail) return 0;
    return (rail_count ? 1 : 0) + focus.selected / Columns;
}

/// Where a row's covers are in the scrolling content (the rail, or the first row, at 0).
inline float RowContentTop(std::size_t row, std::size_t rail_count) {
    if (rail_count && row > 0) return RowHeight + HeadingHeight + (row - 1) * RowHeight;
    return static_cast<float>(row) * RowHeight;
}

inline float TileLeft(std::size_t column) {
    return Margin + static_cast<float>(column) * Stride;
}

inline std::size_t ColumnOf(Focus focus) {
    return focus.rail ? focus.selected : focus.selected % Columns;
}

/// The focus after a d-pad move; unchanged when there is nowhere to go.
enum class Move { Left, Right, Up, Down };
inline Focus Moved(Focus focus, Move move, std::size_t count, std::size_t rail_count) {
    if (count == 0) return focus;
    switch (move) {
    case Move::Left:
        if (focus.selected > 0) --focus.selected;
        break;
    case Move::Right:
        if (focus.selected + 1 < (focus.rail ? rail_count : count)) ++focus.selected;
        break;
    case Move::Up:
        if (focus.rail) break;
        if (focus.selected >= Columns) focus.selected -= Columns;
        else if (rail_count) focus = {std::min(focus.selected, rail_count - 1), true};
        break;
    case Move::Down:
        if (focus.rail) focus = {focus.selected, false};
        else if (focus.selected + Columns < count) focus.selected += Columns;
        // The last row may be shorter: its last game, as long as it is a row further down.
        else if (focus.selected / Columns < (count - 1) / Columns) focus.selected = count - 1;
        break;
    }
    return focus;
}

/// The entries whose covers the screen may show around the focus: the rail and the focused row's
/// neighbours, nearest first. Covers outside are released.
struct CoverWindow {
    std::size_t first; ///< Collection rows [first, end) as entry indices.
    std::size_t end;
    std::size_t rail;  ///< Entries [0, rail) for the rail.
    bool Contains(std::size_t index) const {
        return index < rail || (index >= first && index < end);
    }
};
inline CoverWindow CoversAround(Focus focus, std::size_t count, std::size_t rail_count) {
    const std::size_t row = focus.rail ? 0 : focus.selected / Columns;
    const std::size_t first = (row > 0 ? row - 1 : 0) * Columns;
    return {first, std::min(count, (row + 3) * Columns), rail_count};
}

// ---- The Library tab: the collection as a grid under a filter ----

enum class Filter : unsigned { All, Played, Alphabetical, Pinned, Recent, Pulse, Count };
inline constexpr std::size_t FilterCount = static_cast<std::size_t>(Filter::Count);

/// The heading and the filter bar on one line; the toolbar (search, platform, arrangement) and
/// the count under them; the grid under those.
inline constexpr float ShelfHeadingTop = 100;
inline constexpr float FilterTop = 106;
inline constexpr float FilterHeight = 36;
inline constexpr float ToolbarTop = 160;
inline constexpr float ToolbarHeight = 36;
inline constexpr float ShelfTop = 226;
inline constexpr float ShelfRowHeight = 212; // The focused title may take two lines.
/// A platform's title above its first row, when the collection is arranged by platform.
inline constexpr float SectionHeadingHeight = 40;

/// The Library tab's bars above the grid: the filter, then the toolbar.
enum class ShelfBar : unsigned { Filter, Toolbar };
/// The toolbar's controls, left to right.
enum class ShelfTool : unsigned { Search, Platform, Arrangement, Count };
inline constexpr std::size_t ShelfToolCount = static_cast<std::size_t>(ShelfTool::Count);

/// One grid for the whole collection, or a section for each platform.
enum class Arrangement : unsigned { Collection, ByPlatform };

/// What narrows and arranges the shelf besides the filter.
struct ShelfQuery {
    std::wstring platform; ///< A platform's label (LibraryPlatformLabel); empty for all.
    std::wstring search;   ///< Part of the title; empty for every game.
    Arrangement arrangement{Arrangement::Collection};
    bool Narrowed() const { return !platform.empty() || !search.empty(); }
};

/// A letter as search compares it: lower case, Portuguese, Spanish and French accents folded.
inline wchar_t SearchFold(wchar_t c) {
    c = static_cast<wchar_t>(std::towlower(c));
    switch (c) {
    case L'á': case L'à': case L'â': case L'ã': case L'ä': case L'Á': case L'À': case L'Â': case L'Ã': case L'Ä':
        return L'a';
    case L'é': case L'è': case L'ê': case L'ë': case L'É': case L'È': case L'Ê': case L'Ë': return L'e';
    case L'í': case L'ì': case L'î': case L'ï': case L'Í': case L'Ì': case L'Î': case L'Ï': return L'i';
    case L'ó': case L'ò': case L'ô': case L'õ': case L'ö': case L'Ó': case L'Ò': case L'Ô': case L'Õ': case L'Ö':
        return L'o';
    case L'ú': case L'ù': case L'û': case L'ü': case L'Ú': case L'Ù': case L'Û': case L'Ü': return L'u';
    case L'ç': case L'Ç': return L'c';
    case L'ñ': case L'Ñ': return L'n';
    default: return c;
    }
}

/// Whether a title holds the search, ignoring case, accents, spaces and punctuation: "zelda"
/// finds "The Legend of Zelda", "pokemon" finds "Pokémon", "spiderman" finds "Spider-Man".
inline bool TitleMatches(std::wstring_view title, std::wstring_view search) {
    std::wstring folded_title, folded_search;
    const auto fold = [](std::wstring_view text, std::wstring& out) {
        for (const wchar_t c : text)
            if (std::iswalnum(c) || c > 0x7f) out.push_back(SearchFold(c));
    };
    fold(title, folded_title);
    fold(search, folded_search);
    return folded_search.empty() || folded_title.find(folded_search) != std::wstring::npos;
}

/// Where a platform goes among the others: Switch, God of War III, PlayStation 2, Xbox 360, then
/// the classic consoles in their table's order.
inline unsigned PlatformRank(const LibraryEntry& entry) {
    switch (entry.platform) {
    case GamePlatform::Switch: return 0;
    case GamePlatform::NativePort: return 1;
    case GamePlatform::PS2: return 2;
    case GamePlatform::Xbox360: return 3;
    case GamePlatform::Classic:
        if (const auto* info = Classic::ForMediaPath(entry.launch_path.empty() ? entry.relative_path.generic_string()
                                                                                : entry.launch_path))
            return 10 + static_cast<unsigned>(info->system);
        return 9;
    }
    return 99;
}

/// A platform with games in the library, and how many.
struct PlatformCount {
    std::wstring_view label;
    std::size_t count{};
    unsigned rank{};
};
/// The platforms the library holds, in PlatformRank order.
inline std::vector<PlatformCount> Platforms(const std::vector<LibraryEntry>& entries) {
    std::vector<PlatformCount> platforms;
    for (const auto& entry : entries) {
        const auto label = LibraryPlatformLabel(entry);
        auto found = std::find_if(platforms.begin(), platforms.end(), [&](const auto& p) { return p.label == label; });
        if (found == platforms.end()) platforms.push_back({label, 1, PlatformRank(entry)});
        else ++found->count;
    }
    std::stable_sort(platforms.begin(), platforms.end(), [](const auto& a, const auto& b) { return a.rank < b.rank; });
    return platforms;
}

/// The entries the filter shows, as indices into `entries`, in the order it shows them. All keeps
/// the library's order (pinned and played first); A-Z is by title; Recently added newest first.
inline std::vector<std::size_t> Shelf(const std::vector<LibraryEntry>& entries, Filter filter,
                                      const ShelfQuery& query = {}) {
    std::vector<std::size_t> shelf;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        const bool shown = filter == Filter::Played ? entry.last_played > 0
                         : filter == Filter::Pinned ? entry.pinned
                         : filter == Filter::Pulse  ? !entry.pulse_saved.empty()
                                                    : true;
        if (!shown) continue;
        if (!query.platform.empty() && LibraryPlatformLabel(entry) != query.platform) continue;
        if (!query.search.empty() && !TitleMatches(LibraryDisplayTitle(entry), query.search)) continue;
        shelf.push_back(i);
    }
    if (filter == Filter::Alphabetical) {
        std::stable_sort(shelf.begin(), shelf.end(), [&](std::size_t a, std::size_t b) {
            const auto x = LibraryDisplayTitle(entries[a]), y = LibraryDisplayTitle(entries[b]);
            return std::lexicographical_compare(x.begin(), x.end(), y.begin(), y.end(), [](wchar_t l, wchar_t r) {
                return SearchFold(l) < SearchFold(r);
            });
        });
    } else if (filter == Filter::Recent) {
        std::stable_sort(shelf.begin(), shelf.end(),
                         [&](std::size_t a, std::size_t b) { return entries[a].added > entries[b].added; });
    } else if (filter == Filter::Played) {
        std::stable_sort(shelf.begin(), shelf.end(), [&](std::size_t a, std::size_t b) {
            return entries[a].last_played > entries[b].last_played;
        });
    }
    // By platform: the platforms in their order, each keeping the filter's order inside it.
    if (query.arrangement == Arrangement::ByPlatform)
        std::stable_sort(shelf.begin(), shelf.end(), [&](std::size_t a, std::size_t b) {
            return PlatformRank(entries[a]) < PlatformRank(entries[b]);
        });
    return shelf;
}

/// The whole collection, not narrowed, ends with the tile that opens Arara Portal to import more.
inline bool HasImportTile(Filter filter, const ShelfQuery& query = {}) {
    return filter == Filter::All && !query.Narrowed();
}

/// One row of the grid: its items, where its covers start in the scrolling content, and the
/// platform title above it when it opens a section.
struct ShelfRow {
    std::size_t first{}, count{};
    float top{};
    std::wstring_view heading;
    std::size_t section_count{}; ///< The section's games, for the heading.
};

/// The Library tab's grid: the shelf's entries (and the import tile after them), as rows that
/// start again at each platform when the collection is arranged by platform.
struct ShelfGrid {
    std::vector<std::size_t> items; ///< Indices into the library's entries.
    bool import{};                  ///< The import tile follows the items.
    std::vector<ShelfRow> rows;

    std::size_t Count() const { return items.size() + (import ? 1 : 0); }
    /// The row holding item `item` (the import tile is item items.size()).
    std::size_t RowOf(std::size_t item) const {
        if (rows.empty()) return 0;
        const auto found = std::upper_bound(rows.begin(), rows.end(), item,
                                            [](std::size_t i, const ShelfRow& row) { return i < row.first; });
        return found == rows.begin() ? 0 : static_cast<std::size_t>(found - rows.begin()) - 1;
    }
    std::size_t ColumnOf(std::size_t item) const {
        return rows.empty() ? 0 : item - rows[RowOf(item)].first;
    }
    /// Where the content is scrolled to: the focused row stays on the second line, with the row
    /// above it (and that row's title) on the first.
    float Scroll(std::size_t focus) const {
        const std::size_t row = RowOf(focus);
        if (row == 0 || rows.empty()) return 0;
        const auto& above = rows[row - 1];
        return above.top - (above.heading.empty() ? 0 : SectionHeadingHeight);
    }
    /// The focus after a d-pad move; Up from the first row leaves the grid, which the caller
    /// handles.
    std::size_t Moved(std::size_t focus, Move move) const {
        const std::size_t count = Count();
        if (count == 0 || rows.empty()) return 0;
        focus = std::min(focus, count - 1);
        const std::size_t row = RowOf(focus), column = focus - rows[row].first;
        switch (move) {
        case Move::Left: return focus > 0 ? focus - 1 : focus;
        case Move::Right: return focus + 1 < count ? focus + 1 : focus;
        case Move::Up:
            if (row == 0) return focus;
            return rows[row - 1].first + std::min(column, rows[row - 1].count - 1);
        case Move::Down:
            if (row + 1 >= rows.size()) return focus;
            return rows[row + 1].first + std::min(column, rows[row + 1].count - 1);
        }
        return focus;
    }
    /// The content's height, from the first row's title to the last row's covers.
    float Height() const { return rows.empty() ? 0 : rows.back().top + Tile; }
};

inline ShelfGrid MakeShelfGrid(const std::vector<LibraryEntry>& entries, Filter filter, const ShelfQuery& query) {
    ShelfGrid grid;
    grid.items = Shelf(entries, filter, query);
    grid.import = HasImportTile(filter, query);
    const bool sections = query.arrangement == Arrangement::ByPlatform;
    float top = 0;
    std::size_t i = 0;
    const std::size_t count = grid.Count();
    while (i < count) {
        // A section: the items of one platform (by platform), or all of them; the import tile
        // closes the grid in a row of its own when the grid has sections.
        std::size_t end = count;
        std::wstring_view heading;
        if (sections) {
            if (i == grid.items.size()) end = count;
            else {
                heading = LibraryPlatformLabel(entries[grid.items[i]]);
                end = i;
                while (end < grid.items.size() && LibraryPlatformLabel(entries[grid.items[end]]) == heading) ++end;
            }
        }
        if (!heading.empty()) top += SectionHeadingHeight;
        for (std::size_t first = i; first < end; first += Columns) {
            const std::size_t n = std::min(Columns, end - first);
            grid.rows.push_back({first, n, top, first == i ? heading : std::wstring_view{}, end - i});
            top += ShelfRowHeight;
        }
        i = end;
    }
    return grid;
}

/// Where the grid's rows are scrolled to: the focused row stays on the first two lines.
inline float ShelfScroll(std::size_t focus) {
    const std::size_t row = focus / Columns;
    return static_cast<float>(row > 0 ? row - 1 : 0) * ShelfRowHeight;
}

/// The shelf focus after a d-pad move over `count` tiles (the import tile included); Up from the
/// first row leaves the grid for the filter bar, which the caller handles.
inline std::size_t ShelfMoved(std::size_t focus, Move move, std::size_t count) {
    if (count == 0) return 0;
    switch (move) {
    case Move::Left: return focus > 0 ? focus - 1 : focus;
    case Move::Right: return focus + 1 < count ? focus + 1 : focus;
    case Move::Up: return focus >= Columns ? focus - Columns : focus;
    case Move::Down:
        if (focus + Columns < count) return focus + Columns;
        return focus / Columns < (count - 1) / Columns ? count - 1 : focus;
    }
    return focus;
}

// ---- The arrangement the player chose, kept in LocalState/jadyx/library-view.txt ----

inline constexpr std::string_view ShelfViewHeader = "jadyx-library-view 1";
inline Arrangement ParseShelfArrangement(std::string_view text) {
    if (!text.starts_with(ShelfViewHeader)) return Arrangement::Collection;
    return text.find("\narrangement=platform") != std::string_view::npos ? Arrangement::ByPlatform
                                                                         : Arrangement::Collection;
}
inline std::string SerializeShelfArrangement(Arrangement arrangement) {
    std::string out{ShelfViewHeader};
    out += arrangement == Arrangement::ByPlatform ? "\narrangement=platform\n" : "\narrangement=collection\n";
    return out;
}

} // namespace Jadyx::LibraryLayout
