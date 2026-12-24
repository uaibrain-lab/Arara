// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include <memory>
#include <optional>
#include <vector>
#include "jadyx/content/content_session.h"
#include "jadyx/library/x360_content_page.h"
#include <string_view>
#include "jadyx/cheats/cheat_session.h"
#include "jadyx/cheats/cheats_page.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/game_options_page.h"
#include "jadyx/library/library_layout.h"
#include "jadyx/mods/mod_session.h"
#include "jadyx/mods/mods_page.h"
#include "jadyx/settings/graphics_page.h"
#include "jadyx/settings/online_page.h"
#include "jadyx/settings/system_page.h"
#include "jadyx/input/uwp_input.h"
#include "jadyx/input/uwp_controllers.h"
#include "jadyx/storage/uwp_drive_saves.h"
#include "jadyx/storage/uwp_file_manager.h"
#ifdef ARARA_ACHIEVEMENTS_ENABLED
#include "jadyx/achievements/profile_navigation.h"
#endif
namespace Jadyx {
/// The selected game's options page, when open.
struct GameOptionsView {
    const GameOptionsPage& page;
    const LibraryEntry* game;            ///< nullptr when the page is closed.
    const Cheats::CheatSession* cheats;  ///< The open cheats page's.
    const Cheats::CheatsPage& cheats_page;
    std::wstring_view notice;
    const Content::ContentSession* content{};
    const X360::ContentPage* x360{};     ///< The open Xbox 360 content page's.
    const Mods::ModSession* mods{};      ///< The open mods page's.
    const Mods::ModsPage* mods_page{};
    bool other_copies{};                 ///< Another dump of the game stays if this one is deleted.
    const GameGraphics* graphics{};      ///< The game's own graphics, once read for it.
    GraphicsCursor graphics_cursor;      ///< Where its Graphics pane's cursor is.
    const GraphicsSettings* global_graphics{}; ///< Settings > Graphics, which the game follows.
};
/// The active controller's battery, as Windows.Gaming.Input reports it; unknown when it does not.
struct ControllerBattery {
    bool known{};
    float level{};   ///< 0..1, remaining over full capacity.
    bool charging{};
    bool operator==(const ControllerBattery&) const = default;
};
/// Everything one frame of the library shows.
/// A bare .iso's console, asked when it is started (DiscConsoles); its file is then renamed to say it.
struct ConsoleQuestion {
    bool open{};
    std::string path;
    std::wstring title;
    unsigned choice{};
};
struct LibraryView {
    const LibraryScan& scan;
    std::size_t selected;
    bool loading;
    bool controller_panel;
    unsigned controller_row;
    unsigned controller_section; ///< ControllerSection; 0 is the main page.
    const ControllerOptions& options;
    const std::wstring& notice;
    const ControllerPanel& panel;
    const ConfigurationPanel& configuration;
    const SystemPage& system;
    const GraphicsPage& graphics;
    const OnlinePage& online;
    const GameOptionsView& game_options;
    bool missing_content{};
    bool menu_hint{}; ///< How to open the menu over a game, once, before the first.
    bool quit_question{};   ///< "Leave Arara?", after B on the Home.
    unsigned quit_choice{}; ///< 0 Cancel, 1 Leave.
    const DriveSaves::Question* drive_question{}; ///< Which save the game goes on from, when asked.
    const ConsoleQuestion* console_question{};    ///< Which console a disc without one is for, when asked.
    bool rail{}; ///< The focus is in the played games' row (library_layout.h).
    LibraryLayout::LibraryTab tab{};
    LibraryLayout::Filter filter{};
    const std::vector<std::size_t>* shelf{}; ///< The Library tab's entries, filtered (LibraryLayout::Shelf).
    std::size_t shelf_focus{};               ///< In `shelf`; its size is the import tile.
    bool filter_focus{};                     ///< The Library tab's focus is on a bar above the grid.
    const LibraryLayout::ShelfGrid* shelf_grid{};   ///< `shelf` in rows, by platform when so arranged.
    const LibraryLayout::ShelfQuery* shelf_query{}; ///< The search, the platform and the arrangement.
    LibraryLayout::ShelfBar shelf_bar{};            ///< Which bar, while filter_focus.
    std::size_t shelf_tool{};                       ///< The toolbar's focused control.
    const std::vector<LibraryLayout::PlatformCount>* platforms{}; ///< For the platform list.
    bool platform_picker{};                         ///< The platform list is open...
    std::size_t platform_row{};                     ///< ...on this row (0: every platform).
    ControllerBattery battery{};
    bool app_mode{};                ///< Running as an App: only the App-mode notice shows.
    std::uint64_t app_memory_mib{}; ///< The app's memory limit, for that notice.
    std::optional<std::size_t> header_focus; ///< 0 profile; 1..4 navigation icons.
    bool profile_menu{};
#ifdef ARARA_ACHIEVEMENTS_ENABLED
    const AchievementView::ProfileNavigation* profile_navigation{};
#endif
};
/// What the pointer can press on the library screen.
enum class LibraryHit : unsigned {
    None, Controller, Play, Options, Tab, Filter, RailTile, Tile, ShelfTile, Import, ImportDrive,
    GameOptionSelect, ManagerTab, ManagerRow, ManagerCard,
    Category,   ///< A settings category (ConfigurationHomeRow).
    SettingRow, ///< A row of the settings category shown.
    UpdateAction,  ///< A row of the update page, or UpdateBackHit for its Back prompt.
    NetworkAction, ///< Full-screen network page: back, renew code, stop.
    UpdateNotice,  ///< The library's new-version notice: 0 opens the update page, 1 hides it.
    OnlineRow,     ///< A row of the Online tab (OnlinePage::selected).
    OnlineRefresh, ///< The Online tab's refresh button.
    OnlineHostRow, ///< A row of the Online tab in Host mode (OnlinePage::host_selected).
    OnlineMode,    ///< The Online tab's Join/Host switch: 0 joins, 1 hosts.
    OnlineNetwork, ///< The Online tab's network switch: 0 Eden rooms, 1 Nextendo.
    NextendoRow,   ///< A row of the Nextendo view's left column (NextendoPage::Row).
    NextendoGame,  ///< A game of the Nextendo catalog list.
    Profile, ProfileEdit, ProfileRoute, FirstUseChoice, DriveSaveChoice,
    QuitChoice,     ///< A button of "Leave Arara?": 0 Cancel, 1 Leave.
    ConsoleChoice,  ///< A console of the question for a disc without one (DiscConsoles).
    ShelfTool,      ///< A control of the Library tab's toolbar (LibraryLayout::ShelfTool).
    PlatformChoice, ///< A row of the toolbar's platform list.
};
inline constexpr std::size_t UpdateBackHit = 99;
/// A press: what, and which (the tab, the filter, the entry, the shelf position or the row).
struct LibraryTarget {
    LibraryHit hit{};
    std::size_t index{};
};
class LibraryCanvas {
public:
    LibraryCanvas(void* window, unsigned width, unsigned height);
    /// Without a window: each Draw lands in a picture that SavePng writes (the CI's screens, on a
    /// PC). `assets` stands for the package's Assets folder (fonts, logo, icons).
    static std::unique_ptr<LibraryCanvas> Offscreen(unsigned width, unsigned height, const std::filesystem::path& assets);
    /// The last frame drawn offscreen, as a PNG; false on a canvas with a window.
    bool SavePng(const std::filesystem::path& file) const;
    ~LibraryCanvas();
    /// Drops decoded covers, e.g. after the library cache is cleared.
    void InvalidateCovers();
    void Draw(const LibraryView& view);
    /// A transition is under way: draw again next frame even if nothing changed.
    bool Animating() const;
    /// True when the opening was still covering the screen: the press that asked only ends it.
    bool DismissIntro();
    /// What is under (x, y) in layout units, as the last frame drew it.
    LibraryTarget HitAt(float x, float y) const;
private:
    LibraryCanvas() = default;
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
