// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// Settings > Emulators for the classic consoles (classic_settings.h, engine_settings.h), on the host:
// the files the game's menu and the library share, and the rows of a console's page.
#include <cstdio>

#include "jadyx/library/engine_settings.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/library_overrides.h"
#include "jadyx/classic/classic_saves.h"
#include "jadyx/classic/classic_cheats.h"
#include "jadyx/classic/classic_states.h"

using namespace Jadyx;

namespace {
int failures = 0;
void Check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}
std::size_t IndexOf(Classic::System system) {
    for (std::size_t i = 0; i < Classic::Systems.size(); ++i)
        if (Classic::Systems[i].system == system) return i;
    return Classic::Systems.size();
}
} // namespace

int main() {
    // The core's settings list survives the file, labels with accents and odd characters included.
    std::vector<Classic::OptionInfo> list{
        {"dolphin_efb_scale", "Internal Resolution", "How sharp", "x1", {{"x1", "Native"}, {"x2", "2x (1280x1056)"}, {"x3", "3x"}}},
        {"swanstation_GPU_Renderer", "Resolução\tcom\ntabs", "", "Software", {{"Software", "Software"}, {"Hardware", "Acelerado"}}},
    };
    const auto text = Classic::SerializeOptionInfo(list);
    const auto back = Classic::ParseOptionInfo(text);
    Check(back.size() == 2, "both settings read back");
    Check(back.size() == 2 && back[0] == list[0], "the first setting is the same");
    Check(back.size() == 2 && back[1].label == "Resolução com tabs", "a label keeps one line");
    Check(back.size() == 2 && back[1].values.size() == 2 && back[1].values[1].second == "Acelerado", "a value keeps its label");

    // A broken entry is left out: one value only, a default that is none of them, an unsafe key.
    const auto broken = Classic::ParseOptionInfo(
        "option=one\nlabel=One\ndefault=a\nvalue=a\ta\n"
        "option=bad\nlabel=Bad\ndefault=z\nvalue=a\ta\nvalue=b\tb\n"
        "option=a=b\nlabel=Eq\ndefault=a\nvalue=a\ta\nvalue=b\tb\n"
        "option=good\nlabel=Good\ndefault=b\nvalue=a\tA\nvalue=b\tB\n");
    Check(broken.size() == 1 && broken[0].key == "good", "only the whole setting is kept");
    Check(Classic::ParseOptionInfo("").empty(), "no file, no settings");

    // The player's choices, as the game's menu writes them, keeping its picture line.
    std::string console = "picture=sharp\ncore.dolphin_efb_scale=x2\n";
    auto chosen = Classic::ParseConsoleOptions(console);
    Check(chosen.size() == 1 && chosen["dolphin_efb_scale"] == "x2", "a choice is read");
    Check(Classic::CurrentValue(list[0], chosen) == "x2", "the chosen value shows");
    Check(Classic::CurrentValue(list[1], chosen) == "Software", "an unchosen one shows its default");
    Check(Classic::CurrentValue(list[0], {{"dolphin_efb_scale", "x9"}}) == "x1", "an unknown value shows the default");
    Check(Classic::NextValue(list[0], "x2", false) == "x3", "right goes to the next value");
    Check(Classic::NextValue(list[0], "x1", true) == "x3", "left from the first goes to the last");
    console = Classic::SetConsoleOption(console, "dolphin_efb_scale", "x3", "x1");
    Check(console == "picture=sharp\ncore.dolphin_efb_scale=x3\n", "a change replaces its line");
    console = Classic::SetConsoleOption(console, "swanstation_GPU_Renderer", "Hardware", "Software");
    Check(Classic::ParseConsoleOptions(console).size() == 2, "a second setting is added");
    console = Classic::SetConsoleOption(console, "dolphin_efb_scale", "x1", "x1");
    Check(console == "picture=sharp\ncore.swanstation_GPU_Renderer=Hardware\n", "the default is not written");
    Check(Classic::ClearConsoleOptions(console) == "picture=sharp\n", "back to default keeps the picture");
    Check(Classic::SetConsoleOption("", "a=b", "x", "y").empty(), "an unsafe key is never written");

    // The Emulators list: the four engines, then every classic console.
    Check(EngineSettingsCount(EngineSettingsPane::List) == 4 + Classic::Systems.size() + 1 && EngineRetroAchievementsRow == 4 + Classic::Systems.size(), "every console is listed, then RetroAchievements");

    // A console's page.
    EngineSettingsPage e;
    e.pane = EngineSettingsPane::Classic;
    e.classic = IndexOf(Classic::System::Nes);
    auto rows = ClassicRows(e);
    Check(rows.size() == 2 && rows[0].kind == ClassicRow::Buttons && rows[1].kind == ClassicRow::NoOptions,
          "a console never opened: buttons, and how to see its options");
    Check(EngineSettingsCount(e) == 2, "the page's count follows its rows");
    e.classic = IndexOf(Classic::System::PlayStation);
    e.classic_options = list;
    rows = ClassicRows(e);
    // dolphin_efb_scale is a setting Arara names (Picture); the other is the core's own (Advanced).
    Check(rows.size() == 6 && rows[1].kind == ClassicRow::Bios && rows[2].kind == ClassicRow::ImportBios &&
              rows[3].kind == ClassicRow::Group && rows[3].option == 0 && rows[4].kind == ClassicRow::Group &&
              rows[4].option == 1 && rows[5].kind == ClassicRow::RestoreOptions,
          "the PlayStation: buttons, BIOS, import, the groups of its options and back to default");
    e.pane = EngineSettingsPane::ClassicOptions;
    e.classic_section = 0;
    Check(EngineSettingsCount(e) == 1 && ClassicOptionAt(e, 0) == 0 && ClassicOptionAt(e, 1) == e.classic_options.size(),
          "a group's page lists its settings");
    e.classic_section = 1;
    Check(ClassicOptionAt(e, 0) == 1, "the second group holds the other setting");
    e.pane = EngineSettingsPane::Classic;
    e.classic = IndexOf(Classic::System::GameCube);
    e.classic_options.clear();
    rows = ClassicRows(e);
    Check(rows.size() == 3 && rows[1].kind == ClassicRow::WiiButtons, "the GameCube/Wii page has the Wii's buttons apart");
    Check(ClassicDefaultButtons(e) == Classic::DefaultButtons(true, Classic::System::GameCube), "the GameCube's buttons go by their letters");
    e.classic_wii = true;
    Check(ClassicDefaultButtons(e) == Classic::DefaultButtons(false, Classic::System::GameCube), "the Wii's go by place");
    e.classic = Classic::Systems.size();
    Check(ClassicRows(e).empty(), "no console, no rows");
    Check(EngineSettingsCount(EngineSettingsPane::ClassicButtons) == Classic::MappedButtons.size() + 3,
          "the Buttons page: every button, faster, rewind and back to default");

    // A PlayStation disc as one raw image: "<game>.ps1.bin", as the Portal names it. A plain .bin is
    // a .cue's track or another console's cartridge, never a game of its own.
    Check(Classic::ForMediaPath("games/Crash (USA).ps1.bin") == &Classic::Info(Classic::System::PlayStation), "a .ps1.bin is a PlayStation game");
    Check(Classic::ForMediaPath("games/Crash.PSX.BIN") == &Classic::Info(Classic::System::PlayStation), "so is a .psx.bin, in any case");
    Check(!Classic::ForMediaPath("games/ps1/Crash (Track 1).bin"), "a .cue's track is not listed");
    // Saturn and PC Engine CD discs: by their folder or their name, never taken for PlayStation ones.
    Check(Classic::ForMediaPath("games/Saturn/Nights (USA).cue") == &Classic::Info(Classic::System::Saturn), "a .cue in a saturn folder");
    Check(Classic::ForMediaPath("games/Panzer Dragoon.saturn.chd") == &Classic::Info(Classic::System::Saturn), "a .saturn.chd");
    Check(Classic::ForMediaPath("games/PC Engine CD/Rondo.cue") == &Classic::Info(Classic::System::PcEngineCd), "a .cue in a pc engine cd folder");
    Check(Classic::ForMediaPath("games/Rondo.pcecd.chd") == &Classic::Info(Classic::System::PcEngineCd), "a .pcecd.chd");
    Check(Classic::ForMediaPath("games/ps1/Crash.cue") == &Classic::Info(Classic::System::PlayStation), "a PlayStation .cue stays one");
    Check(Classic::ForMediaPath("games/Bonk.pce") == &Classic::Info(Classic::System::PcEngine), "a HuCard");
    Check(Classic::ForMediaPath("games/Mario Kart DS.nds") == &Classic::Info(Classic::System::NintendoDs), "a DS game");
    Check(Classic::ForMediaPath("games/Mario 64.z64") == &Classic::Info(Classic::System::Nintendo64) &&
          Classic::ForMediaPath("games/Zelda.V64") == &Classic::Info(Classic::System::Nintendo64), "an N64 game, in any byte order");
    // Their BIOS files, by name and size.
    Check(Classic::ForBiosName("mpr-17933.bin") == &Classic::Info(Classic::System::Saturn), "the Saturn's BIOS");
    Check(Classic::ForBiosName("SYSCARD3.PCE") == &Classic::Info(Classic::System::PcEngineCd), "the System Card, in any case");
    Check(Classic::ForBiosName("scph5501.bin") == &Classic::Info(Classic::System::PlayStation), "the PlayStation's still");
    Check(!Classic::ForBiosName("game.bin"), "no other name");
    Check(Classic::BiosSizeFits(Classic::System::Saturn, 512 * 1024) && !Classic::BiosSizeFits(Classic::System::Saturn, 256 * 1024), "the Saturn's size");
    Check(Classic::BiosSizeFits(Classic::System::PcEngineCd, 256 * 1024 + 512), "a System Card with its header");
    Check(ClassifyMediaPath("games/Crash.ps1.bin") == MediaKind::ClassicRom, "the library takes a .ps1.bin");
    Check(ClassifyMediaPath("games/Crash.bin") == MediaKind::Unknown, "and leaves a plain .bin");
    Check(ClassifyMediaPath("dump/eboot.bin") == MediaKind::NativePortExecutable, "eboot.bin is still a port's");

    // Settings > Controls: the assistant, Switch, PS2, each classic console (GameCube and Wii apart).
    {
        const auto rows=ControlsRows();
        Check(rows.size()==ControlsRowCount() && rows.size()==EngineSettingsCount(EngineSettingsPane::Controls),
              "Controls counts its rows once");
        Check(rows.front().kind==ControlsRow::Assistant && rows[1].kind==ControlsRow::Switch && rows[2].kind==ControlsRow::Ps2,
              "Controls starts with the assistant, then Switch and PS2");
        std::size_t wii=0,classic=0;
        for(const auto& at:rows){
            if(at.kind!=ControlsRow::Classic)continue;
            ++classic;
            if(at.wii){++wii;Check(Classic::Systems[at.console].system==Classic::System::GameCube,"only the GameCube page has the Wii's buttons");}
        }
        Check(classic==Classic::Systems.size()+1 && wii==1,"every classic console once, and the Wii apart");
    }

    // Faster and rewind: on the free triggers, on the right stick where the game plays with them.
    {
        const auto snes = Classic::DefaultButtons(false, Classic::System::Snes), psx = Classic::DefaultButtons(false, Classic::System::PlayStation);
        Check(snes.faster == Classic::XboxButton::RT && snes.rewind == Classic::XboxButton::LT, "SNES: RT runs faster, LT rewinds");
        Check(psx.faster == Classic::XboxButton::RS && psx.rewind == Classic::XboxButton::None, "PlayStation: faster on the right stick, no rewind");
        const auto ds = Classic::DefaultButtons(false, Classic::System::NintendoDs);
        Check(Classic::RewindSupported(Classic::System::NintendoDs) && ds.rewind == Classic::XboxButton::LT,
              "Nintendo DS: LT rewinds, its moments kept as what changed");
        Check(Classic::NextSpeed(1) == 2 && Classic::NextSpeed(4) == 1, "each press faster, then back to normal");
        auto map = snes;
        Classic::Bound(map, Classic::FasterRow) = Classic::XboxButton::Y;
        const auto read = Classic::ParseButtons(Classic::SerializeButtons(map), snes);
        Check(read == map && Classic::ParseButtons("a=b\n", snes).faster == Classic::XboxButton::RT,
              "faster and rewind are kept, and an older file gets the console's");
        Classic::PadState pad;
        Classic::XboxPress press{.buttons = 1u << static_cast<unsigned>(Classic::XboxButton::LT), .left_trigger = 1.0};
        Classic::ApplyButtons(snes, press, pad);
        Check(!(pad.buttons & Classic::L2) && pad.triggers[0] == 0, "the rewind trigger does not reach the game");
    }

    // Cheats: a RetroArch .cht read and written back, codes with no text left out.
    {
        const auto cheats = Classic::ParseCheats("cheats = 3\n\ncheat0_desc = \"Vidas infinitas\"\ncheat0_code = \"7E0DBE:05\"\ncheat0_enable = true\n"
                                                 "cheat1_desc = \"Vazio\"\ncheat2_code = \"ABC-DEF\"\r\ncheat2_enable = false\n");
        Check(cheats.size() == 2 && cheats[0].description == "Vidas infinitas" && cheats[0].code == "7E0DBE:05" && cheats[0].enabled &&
              cheats[1].code == "ABC-DEF" && !cheats[1].enabled && cheats[1].description == "Cheat 2", "a .cht's codes, in order");
        Check(Classic::ParseCheats(Classic::SerializeCheats(cheats)) == cheats && Classic::ParseCheats("nonsense").empty(),
              "the codes survive their file");
    }

    // A disc that does not say its console: the tag the player picks makes the library read it.
    for (const auto& console : DiscConsoles) {
        const auto named = TaggedDiscName("Game Name.iso", console.tag);
        Check(named == "Game Name." + std::string{console.tag} + ".iso", "the console's tag goes before .iso");
        Check(ClassifyMediaPath("games/" + named) != MediaKind::AmbiguousDisc, "and the renamed disc says its console");
    }
    Check(TaggedDiscName("noextension", "ps2").empty() && TaggedDiscName(".iso", "ps2").empty(),
          "a name without an extension is left alone");

    // The pencil: a name and a cover kept beside the game, never in it, and taken away with an empty one.
    {
        namespace fs = std::filesystem;
        const auto folder = Overrides::Folder(fs::temp_directory_path() / "arara-overrides-test");
        std::error_code ec; fs::remove_all(folder, ec);
        const std::string game = "jadyx-usb:/token/Jogos/Crash.ps1.bin";
        Check(Overrides::Key(game).size() == 16 && Overrides::Key(game) == Overrides::Key(game) &&
              Overrides::Key(game) != Overrides::Key(game + "x"), "each game has its own key");
        Check(Overrides::CleanName("  Meu\tJogo \n") == "Meu Jogo" && Overrides::CleanName("   ").empty() &&
              Overrides::CleanName(std::string(121, 'a')).empty(), "a name is one trimmed line of at most 120 bytes");
        Check(!Overrides::Name(folder, game), "no name before the pencil");
        Check(Overrides::SetName(folder, game, "Crash Bandicoot (meu)") && Overrides::Name(folder, game) == "Crash Bandicoot (meu)",
              "the name chosen is the one read");
        Check(Overrides::SetName(folder, game, "") && !Overrides::Name(folder, game), "an empty name brings the game's own back");
        const std::string png = std::string{"\x89PNG\r\n\x1a\n", 8} + "data";
        Check(!Overrides::SetCover(folder, game, "not a picture") && !Overrides::Cover(folder, game), "only a picture is a cover");
        Check(Overrides::SetCover(folder, game, png) && Overrides::Cover(folder, game) == png, "a PNG cover is kept");
        Check(Overrides::SetCover(folder, game, {}) && !Overrides::Cover(folder, game), "an empty cover brings the game's own back");
        fs::remove_all(folder.parent_path(), ec);
    }

    // A classic game's saves for the Portal: its own files and states; the shared memories are the console's.
    {
        namespace fs = std::filesystem;
        const auto root = fs::temp_directory_path() / "arara-classic-saves-test";
        std::error_code ec; fs::remove_all(root, ec);
        const auto& psx = Classic::Info(Classic::System::PlayStation);
        const std::string game = "jadyx-usb:/token/Jogos/Crash.ps1.bin";
        Check(Classic::SaveStem(game) == "Crash.ps1" && Classic::SaveStem("C:\\g\\Mario.sfc") == "Mario", "a save starts with the game's name");
        const auto saves = root / "saves" / std::string{psx.id};
        fs::create_directories(saves);
        (void)WriteFileAtomically(saves / "Crash.ps1.srm", "card");
        (void)WriteFileAtomically(saves / "Crash.ps1_2.mcd", "card2");
        (void)WriteFileAtomically(saves / "Crash.ps1x.srm", "another game");
        const auto folder = Classic::GameFolder(root, psx.id, Classic::SaveStem(game));
        (void)WriteFileAtomically(folder / "state-1.bin", "state");
        (void)WriteFileAtomically(folder / "state-1.pic", "pic");
        (void)WriteFileAtomically(folder / "settings.txt", "not a save");
        const auto found = Classic::FindSaves(root, psx, game, folder);
        Check(!found.shared && found.battery.size() == 2 && found.battery[0].name == "Crash.ps1.srm" &&
              found.battery[1].name == "Crash.ps1_2.mcd", "the game's own battery save and card, no other game's");
        Check(found.states.size() == 2 && found.battery[0].bytes == 4 && found.battery[0].modified > 0, "its states, sizes and dates");
        Check(Classic::SharedSaves(Classic::System::Psp) && Classic::SharedSaves(Classic::System::GameCube) &&
              !Classic::SharedSaves(Classic::System::Snes), "PSP, GameCube and Wii keep one memory for every game");
        Check(Classic::IncomingSaveName("Crash.ps1", "backup/Whatever.SRM") == "Crash.ps1.srm" &&
              Classic::IncomingSaveName("Crash.ps1", "Card_1.mcd") == "Crash.ps1_1.mcd" &&
              Classic::IncomingSaveName("Crash.ps1", "noextension").empty() && Classic::IncomingSaveName("Crash.ps1", "x.tar.gz!").empty(),
              "a save sent from the Portal takes the game's name");
        fs::remove_all(root, ec);
    }

    if (failures) return 1;
    std::puts("classic settings: ok");
    return 0;
}
