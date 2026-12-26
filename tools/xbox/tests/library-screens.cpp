// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The console's library screens, drawn on a PC without a window (LibraryCanvas::Offscreen, WARP
// when there is no GPU) and saved as PNGs, so a change to the interface can be looked at before
// it reaches a TV. Built and run by tools/xbox/tests/run-library-screens.ps1.
//
//   library-screens.exe <Assets folder> <output folder>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>
#include <winrt/base.h>

#include "jadyx/i18n/localization.h"
#include "jadyx/library/engine_settings.h"
#include "jadyx/library/uwp_library_canvas.h"
#include "jadyx/ui/tween.h"

using namespace Jadyx;
namespace fs = std::filesystem;

namespace {

/// What a frame needs that the screens below leave as it starts.
struct World {
    LibraryScan scan;
    ControllerOptions options;
    std::wstring notice;
    ControllerPanel panel;
    ConfigurationPanel configuration;
    SystemPage system;
    GraphicsPage graphics;
    OnlinePage online;
    GameOptionsPage game_options;
    Cheats::CheatsPage cheats_page;
    std::vector<std::size_t> shelf;
    LibraryLayout::ShelfGrid shelf_grid;
    LibraryLayout::ShelfQuery shelf_query;
    std::vector<LibraryLayout::PlatformCount> platforms;
};

LibraryEntry Game(std::wstring name, GamePlatform platform, std::string path) {
    LibraryEntry entry;
    entry.name = std::move(name);
    entry.platform = platform;
    entry.launch_path = std::move(path);
    entry.relative_path = entry.launch_path;
    entry.metadata_loaded = entry.title_loaded = true;
    return entry;
}

/// A few games of different consoles, with a long name among them.
void FillLibrary(World& world) {
    world.scan.entries = {
        Game(L"The Legend of Zelda: Tears of the Kingdom", GamePlatform::Switch, "switch/zelda.nsp"),
        Game(L"God of War III", GamePlatform::NativePort, "gow3/eboot.bin"),
        Game(L"Shadow of the Colossus", GamePlatform::PS2, "ps2/sotc.chd"),
        Game(L"Halo 3", GamePlatform::Xbox360, "x360/halo3.iso"),
        Game(L"Crash Bandicoot", GamePlatform::Classic, "ps1/Crash.chd"),
        Game(L"Super Mario World", GamePlatform::Classic, "snes/smw.sfc"),
        Game(L"Sonic the Hedgehog 2", GamePlatform::Classic, "md/sonic2.md"),
    };
    world.scan.entries[0].play_seconds = 36 * 3600;
    world.scan.entries[0].last_played = 1766500000;
    // As LibrarySession::RebuildShelf.
    world.platforms = LibraryLayout::Platforms(world.scan.entries);
    world.shelf_grid = LibraryLayout::MakeShelfGrid(world.scan.entries, LibraryLayout::Filter{}, world.shelf_query);
    world.shelf = world.shelf_grid.items;
}

struct Screen {
    const char* name;
    void (*set)(World&, LibraryView&);
};

LibraryView View(World& world, const GameOptionsView& game_options) {
    return LibraryView{.scan = world.scan, .selected = 0, .loading = false, .controller_panel = false,
                       .controller_row = 0, .controller_section = 0, .options = world.options,
                       .notice = world.notice, .panel = world.panel, .configuration = world.configuration,
                       .system = world.system, .graphics = world.graphics, .online = world.online,
                       .game_options = game_options, .shelf = &world.shelf, .shelf_grid = &world.shelf_grid,
                       .shelf_query = &world.shelf_query, .platforms = &world.platforms};
}

void Settings(World& world, LibraryView& view, std::size_t category) {
    FillLibrary(world);
    view.tab = LibraryLayout::LibraryTab::Settings;
    world.configuration.open = true;
    world.configuration.selected = category;
}

const Screen Screens[]{
    {"home-empty", [](World& world, LibraryView&) { world.scan.entries.clear(); world.shelf.clear(); }},
    {"home", [](World& world, LibraryView&) { FillLibrary(world); }},
    {"library", [](World& world, LibraryView& view) { FillLibrary(world); view.tab = LibraryLayout::LibraryTab::Library; }},
    {"leave-question", [](World& world, LibraryView& view) { FillLibrary(world); view.quit_question = true; }},
    {"before-first-game", [](World& world, LibraryView& view) { FillLibrary(world); view.menu_hint = true; }},
    {"settings-emulators", [](World& world, LibraryView& view) { Settings(world, view, HomeGraphics); }},
    {"settings-controls", [](World& world, LibraryView& view) {
         Settings(world, view, HomeControllers);
         world.configuration.engines.pane = EngineSettingsPane::Controls;
     }},
    {"settings-retroachievements", [](World& world, LibraryView& view) {
         Settings(world, view, HomeGraphics);
         world.configuration.engines.pane = EngineSettingsPane::List;
         world.configuration.engines.row = EngineRetroAchievementsRow;
         world.configuration.engines.ra_user = "Gustavo";
         world.configuration.engines.ra_hardcore = true;
     }},
    {"settings-system", [](World& world, LibraryView& view) { Settings(world, view, HomeSystem); }},
    {"settings-files", [](World& world, LibraryView& view) { Settings(world, view, HomeFiles); }},
};

} // Anonymous namespace

int Run(int argc, char** argv);

int main(int argc, char** argv) {
    // What failed, in words: a bare exit code says nothing on a CI log.
    try { return Run(argc, argv); }
    catch (const winrt::hresult_error& error) {
        std::fprintf(stderr, "library-screens: %08X %s\n", static_cast<unsigned>(error.code().value),
                     winrt::to_string(error.message()).c_str());
    } catch (const std::exception& error) {
        std::fprintf(stderr, "library-screens: %s\n", error.what());
    } catch (...) {
        std::fprintf(stderr, "library-screens: an unknown exception\n");
    }
    return 3;
}

int Run(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: library-screens <Assets> <output>\n"); return 2; }
    // Something linked in may have joined an apartment already; either kind serves WIC and DirectWrite.
    try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (const winrt::hresult_error&) {}
    const fs::path assets = fs::absolute(argv[1]), out = fs::absolute(argv[2]);
    fs::create_directories(out);
    // Everything lands at once: a picture shows the screen at rest, not a transition.
    ReduceMotion = true;
    std::printf("canvas\n");
    std::fflush(stdout);
    auto canvas = LibraryCanvas::Offscreen(1920, 1080, assets);
    int failed = 0;
    for (const wchar_t* language : {L"pt-BR", L"es", L"en"}) {
        if (const auto* found = I18n::FindUiLanguage(language)) I18n::SetUiLanguage(*found);
        const std::string tag{winrt::to_string(language)};
        for (const auto& screen : Screens) {
            World world;
            // As a player who chose the language, and the clock people there read.
            world.system.settings.ui_language = language;
            // The clock follows the console, set to the language's own country.
            const std::wstring_view lang{language};
            world.system.locale = SystemLocale{{std::wstring{lang}}, lang == L"pt-BR" ? L"BR" : lang == L"es" ? L"ES" : L"US", {}};
            const GameOptionsView game_options{world.game_options, nullptr, nullptr, world.cheats_page, {}};
            LibraryView view = View(world, game_options);
            screen.set(world, view);
            std::printf("drawing %s %s\n", tag.c_str(), screen.name);
            std::fflush(stdout);
            // Twice: what the first frame sets in motion is where it rests on the second.
            canvas->Draw(view);
            canvas->Draw(view);
            const auto file = out / (tag + "-" + screen.name + ".png");
            if (!canvas->SavePng(file)) { std::fprintf(stderr, "could not save %s\n", file.string().c_str()); ++failed; }
            else std::printf("%s\n", file.filename().string().c_str());
        }
    }
    return failed ? 1 : 0;
}
