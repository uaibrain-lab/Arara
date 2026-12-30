// SPDX-License-Identifier: GPL-3.0-or-later
// The classic consoles' host (classic_core.*) against classic-fake-core.cpp, or against a real core
// and game given on the command line: classic-core <core.so> [game] [frames].
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "jadyx/classic/classic_core.h"
#include "jadyx/classic/classic_netplay_options.h"
#include "jadyx/classic/libretro.h"
#include "jadyx/classic/classic_systems.h"
#include "jadyx/classic/classic_audio.h"
#include "jadyx/classic/classic_states.h"
#include "jadyx/classic/classic_menu.h"
#include "jadyx/classic/classic_controls.h"
#include "jadyx/classic/classic_picture.h"

using namespace Jadyx::Classic;
namespace fs = std::filesystem;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static std::unique_ptr<Core> Boot(const fs::path& core_file, const fs::path& root, std::map<std::string, std::string> chosen = {}) {
    std::string error;
    auto library = OpenLibrary(core_file, error);
    if (!library) { std::cerr << error << "\n"; return nullptr; }
    CoreSetup setup;
    setup.system_dir = root / "system";
    setup.save_dir = root / "saves";
    setup.options = std::move(chosen);
    setup.log = [](int level, const std::string& text) { std::cerr << "core[" << level << "] " << text << "\n"; };
    auto core = Core::Open(std::move(library), std::move(setup), error);
    if (!core) std::cerr << error << "\n";
    return core;
}

static const wchar_t* Say(const wchar_t* en, const wchar_t*, const wchar_t*) { return en; }

static int MenuChecks() {
    using namespace Menu;
    Model m;
    CHECK(BuildPage(m, Say).rows.size() == m.MainRows().size() && m.MainRows().size() == RowCount - 4);
    m.Select(SaveState);
    CHECK(Choose(m) == Command::None && m.page == Page::Save && BuildPage(m, Say).rows.size() == 10);
    CHECK(Choose(m) == Command::Save && m.ListSlot() == 1);            // an empty slot saves at once
    m.slots[1].used = true;
    CHECK(Choose(m) == Command::None && m.notice == Notice::ConfirmReplace && Choose(m) == Command::Save);
    CHECK(Back(m) == Command::None && m.page == Page::Main && m.MainRow() == SaveState);
    m.Select(LoadState);
    Choose(m);
    CHECK(BuildPage(m, Say).rows.size() == SlotCount && BuildPage(m, Say).rows[0].label == L"Saved on exit");
    CHECK(Choose(m) == Command::None && m.notice == Notice::Empty);   // nothing saved on exit yet
    Move(m, 1);
    CHECK(Choose(m) == Command::None && m.notice == Notice::ConfirmLoad && Choose(m) == Command::Load);
    Back(m);
    m.Select(Picture);
    CHECK(Change(m, 1) == Command::PictureChanged && m.picture == PictureMode::Smooth);
    Change(m, -2);
    CHECK(m.picture == PictureMode::Stretched && BuildPage(m, Say).sharp);
    CHECK(Change(m, -1) == Command::PictureChanged && m.picture == PictureMode::HandheldLcd);
    CHECK(Change(m, -1) == Command::PictureChanged && m.picture == PictureMode::OldTv);
    CHECK(Change(m, -1) == Command::PictureChanged && m.picture == PictureMode::TvLines);
    CHECK(PictureName(Say, PictureMode::TvLines) == L"TV lines (CRT)");
    CHECK(PictureName(Say, PictureMode::OldTv) == L"Old TV (CRT, curved)");
    CHECK(PictureName(Say, PictureMode::HandheldLcd) == L"Handheld screen (LCD)");
    Change(m, 3);
    CHECK(m.picture == PictureMode::Stretched);
    // The TV lines follow the console's own lines, also when the GPU draws at a higher resolution.
    CHECK(TvLineCount(224) == 224 && TvLineCount(240) == 240 && TvLineCount(144) == 144);
    CHECK(TvLineCount(960) == 240 && TvLineCount(480) == 240 && TvLineCount(448) == 224);
    CHECK(TvLineCount(816) == 272 && TvLineCount(1056) == 264);
    // The handheld grid follows the console's pixels too: a GBA's 240x160, a PSP drawn at 3x.
    CHECK(ConsolePixels(240, 160).columns == 240 && ConsolePixels(240, 160).rows == 160);
    CHECK(ConsolePixels(1440, 816).columns == 480 && ConsolePixels(1440, 816).rows == 272);
    CHECK(ConsolePixels(256, 384).columns == 256 && ConsolePixels(256, 384).rows == 384);
    CHECK(ConsolePixels(640, 480).columns == 320 && ConsolePixels(640, 480).rows == 240);
    CHECK(ConsolePixels(0, 160).columns == 0);
    CHECK(LcdGridPattern[0] == 0 && LcdGridPattern[LcdCell - 1] > 0 && LcdGridPattern.back() > LcdGridPattern[LcdCell - 1]);
    CHECK(OldTvVignette.clear > 0 && OldTvVignette.clear < 1 && OldTvVignette.edge <= 0.75f);
    m.Select(Reset);
    CHECK(Choose(m) == Command::None && Choose(m) == Command::Reset);
    Move(m, -1);
    CHECK(m.MainRow() == Cheats);
    Move(m, -1);
    CHECK(m.MainRow() == Buttons);
    Move(m, -10);
    CHECK(m.row == (4 + 9 * 2 - 10) % 9); // Buttons is the fifth of nine rows in view
    {
        // Buttons: one row a console button, then "back to default"; left and right change the Xbox button.
        Model b;
        b.default_buttons = b.buttons = DefaultButtons(true, System::GameCube);
        b.button_names = ButtonNames(System::GameCube);
        b.Select(Buttons);
        CHECK(Choose(b) == Command::None && b.page == Page::Buttons);
        auto page = BuildPage(b, Say);
        CHECK(page.rows.size() == ButtonRowCount + 1 && page.rows[1].label == L"A" && page.rows[1].value == L"A");
        CHECK(page.rows[FasterRow].label == L"Faster" && page.rows[FasterRow].value == L"RS" && page.rows[RewindRow].value == L"—");
        CHECK(page.rows[5].label == L"Z" && page.rows[5].value == L"RB" && page.rows[0].detail.empty());
        CHECK(Change(b, 1) == Command::ButtonsChanged && b.buttons.xbox[0] == XboxButton::X && BuildPage(b, Say).rows[0].detail == L"Changed");
        CHECK(Choose(b) == Command::ButtonsChanged && b.buttons.xbox[0] == XboxButton::Y);
        b.rewind = false;
        b.row = RewindRow;
        CHECK(Change(b, 1) == Command::None); // no rewind on the GameCube
        b.row = 0;
        Move(b, -1); // to "back to default"
        CHECK(b.row == ButtonRowCount && Change(b, 1) == Command::None);
        CHECK(Choose(b) == Command::ButtonsChanged && b.buttons == b.default_buttons && b.notice == Notice::ButtonsRestored);
        CHECK(Choose(b) == Command::None); // already as it was
        CHECK(Back(b) == Command::None && b.page == Page::Main && b.MainRow() == Buttons);
    }
    {
        // Cheats: the row is always there (it says where codes come from); A turns one on or off.
        Model c;
        c.Select(Cheats);
        CHECK(c.MainRow() == Cheats && Choose(c) == Command::None && c.page == Page::Cheats && BuildPage(c, Say).rows.size() == 1);
        CHECK(Choose(c) == Command::None); // nothing to turn on
        CHECK(Back(c) == Command::None && c.MainRow() == Cheats);
        c.cheats = {{"Vidas", "7E0DBE:05", false}, {"Tempo", "7E0F00:63", true}};
        CHECK(Choose(c) == Command::None && c.page == Page::Cheats && BuildPage(c, Say).rows.size() == 2);
        CHECK(Choose(c) == Command::CheatsChanged && c.cheats[0].enabled && BuildPage(c, Say).rows[0].value == L"On");
        Move(c, 1);
        CHECK(Change(c, -1) == Command::CheatsChanged && !c.cheats[1].enabled);
    }
    m.Select(SaveAndExit);
    CHECK(Choose(m) == Command::SaveAndExit);
    m.Select(Exit);
    CHECK(Choose(m) == Command::Exit && Back(m) == Command::Resume);
    {
        // The core's settings, the Resolution row and the discs show only when the core has them.
        Model o;
        o.options.push_back({"fake_scale", L"Internal resolution", L"How sharp", {{"1x", L"1x"}, {"2x", L"2x"}, {"4x", L"4x"}}, "1x", "1x"});
        o.options.push_back({"fake_lang", L"Language", L"", {{"en", L"English"}, {"pt", L"Português"}}, "en", "en"});
        o.resolution = 0;
        o.disc_count = 2;
        o.disc_labels = {L"", L"Disco B"};
        o.achievements_on = true;
        CHECK(o.MainRows().size() == RowCount && BuildPage(o, Say).rows.size() == RowCount);
        o.Select(Resolution);
        CHECK(BuildPage(o, Say).rows[o.row].value == L"1x" && BuildPage(o, Say).sharp);
        CHECK(Change(o, 1) == Command::OptionChanged && o.changed == 0 && o.options[0].value == "2x");
        CHECK(Change(o, -2) == Command::OptionChanged && o.options[0].value == "4x"); // round the list
        o.Select(Disc);
        CHECK(BuildPage(o, Say).rows[o.row].value == L"Disc 1 of 2");
        CHECK(Choose(o) == Command::DiscChanged && o.disc == 1 && BuildPage(o, Say).rows[o.row].value == L"Disco B");
        o.Select(Options);
        // Settings Arara does not name go under Advanced; the page lists the groups, then "back to default".
        CHECK(Choose(o) == Command::None && o.page == Page::Options && BuildPage(o, Say).rows.size() == 2);
        CHECK(BuildPage(o, Say).rows[0].label == L"Advanced" && BuildPage(o, Say).rows[0].value == L"2");
        CHECK(BuildPage(o, Say).rows[0].detail.starts_with(L"1 changed"));
        CHECK(Choose(o) == Command::None && o.page == Page::OptionGroup && BuildPage(o, Say).rows.size() == 2);
        CHECK(BuildPage(o, Say).title == L"Advanced" && BuildPage(o, Say).rows[0].detail == L"Changed" &&
              BuildPage(o, Say).rows[1].detail.empty() && !BuildPage(o, Say).note.empty());
        Move(o, 1);
        CHECK(Choose(o) == Command::OptionChanged && o.changed == 1 && o.options[1].ValueLabel() == L"Português");
        CHECK(Back(o) == Command::None && o.page == Page::Options && o.row == 0);
        Move(o, 1);
        CHECK(Choose(o) == Command::OptionsRestored && o.options[0].value == "1x" && o.options[1].value == "en");
        CHECK(Choose(o) == Command::None);
        CHECK(Back(o) == Command::None && o.MainRow() == Options);
        // A setting Arara names goes to its group, first, in the player's words.
        Model g;
        g.options.push_back({"swanstation_CPU_Overclock", L"CPU Overclock", L"", {{"100", L"100%"}, {"200", L"200%"}}, "100", "100"});
        g.options.push_back({"swanstation_GPU_ResolutionScale", L"Internal resolution", L"", {{"1", L"1x"}, {"4", L"4x"}}, "4", "4"});
        const auto sections = g.Sections();
        CHECK(sections.size() == 2 && sections[0].group == Guide::Group::Picture && sections[0].options == std::vector<std::size_t>{1} &&
              sections[1].group == Guide::Group::Advanced);
        CHECK(Guide::Hidden("swanstation_BIOS_PathPAL") && Guide::Hidden("ppsspp_change_mac_address03") && !Guide::Hidden("swanstation_GPU_PGXPEnable"));
        // PSP ad hoc play in its own group, the server's IP digits with it; N64's GL renderers hidden.
        Model net;
        net.options.push_back({"ppsspp_pro_ad_hoc_server_address03", L"PRO Ad Hoc Server IP Address Pt 3", L"", {{"0", L"0"}, {"1", L"1"}}, "0", "0"});
        net.options.push_back({"ppsspp_enable_wlan", L"Enable Networking/WLAN", L"", {{"disabled", L"Disabled"}, {"enabled", L"Enabled"}}, "disabled", "disabled"});
        const auto net_sections = net.Sections();
        CHECK(net_sections.size() == 1 && net_sections[0].group == Guide::Group::Network &&
              net_sections[0].options == (std::vector<std::size_t>{1, 0}) && Guide::GroupName(Guide::Group::Network)[1] == L"Jogo em rede");
        CHECK(!Guide::Hidden("ppsspp_enable_wlan") && !Guide::Hidden("ppsspp_pro_ad_hoc_server_address01") &&
              Guide::Hidden("parallel-n64-gfxplugin-accuracy") && !Guide::Hidden("parallel-n64-cpucore") &&
              !Guide::Hidden("reicast_dcnet") && Guide::Find("reicast_network_device")->group == Guide::Group::Network);
        CHECK(Guide::ValueLabel(L"Enabled", 1) == L"Ligado" && Guide::ValueLabel(L"4x", 1) == L"4x");
        CHECK(Guide::StartValues().at("swanstation_GPU_ResolutionScale") == "4");
        CHECK(Guide::StartValues().at("parallel-n64-cpucore") == "cached_interpreter");
        CHECK(Guide::Find("dolphin_gc_sp1")->group == Guide::Group::Network);
        const auto sp1 = Guide::HiddenValues().at("dolphin_gc_sp1"); // TAP, tapserver, IPC and the arcade board
        CHECK(std::find(sp1.begin(), sp1.end(), "12") == sp1.end() && std::find(sp1.begin(), sp1.end(), "5") != sp1.end());
        const std::vector<std::pair<std::string, std::string>> backends{{"auto", "Automatic"}, {"vulkan", "Vulkan"}};
        const std::vector<std::pair<std::string, std::string>> scales{{"1x", "1x"}, {"2x", "2x"}};
        CHECK(HiddenCoreOption("ppsspp_backend", backends) && HiddenCoreOption("dolphin_renderer", scales) &&
              !HiddenCoreOption("ppsspp_internal_resolution", scales));
        Model plain;
        plain.disc_count = 1;
        plain.Select(Disc);
        CHECK(plain.row == 0 && plain.MainRows().size() == RowCount - 4); // one disc: no Disc row
        // RetroAchievements: the row only once signed in; its page lists the game's, A does nothing there.
        Model ra;
        ra.achievements_on = true;
        ra.achievements_value = L"Not recognized";
        ra.Select(Achievements);
        CHECK(ra.MainRow() == Achievements && Choose(ra) == Command::None && ra.page == Page::Achievements);
        CHECK(BuildPage(ra, Say).rows.size() == 1 && BuildPage(ra, Say).rows[0].label == L"Not recognized" && Choose(ra) == Command::None);
        ra.achievements = {{L"First steps", L"Clear 1-1", L"", 5, true}, {L"Collector", L"100 coins", L"40/100", 10, false}};
        CHECK(BuildPage(ra, Say).rows.size() == 2 && BuildPage(ra, Say).rows[1].value == L"40/100 · 10 pts");
        Move(ra, 1);
        CHECK(ra.row == 1 && Back(ra) == Command::None && ra.MainRow() == Achievements);
        // Hardcore: no state to load and no cheats in view.
        Model hard;
        const auto before = hard.MainRows().size();
        hard.hardcore = true;
        CHECK(hard.MainRows().size() == before - 2);
        hard.Select(LoadState);
        CHECK(hard.MainRow() == Continue);
    }
    return 0;
}

static int Real(int argc, char** argv) {
    const fs::path root = fs::temp_directory_path() / "arara-classic-real";
    fs::create_directories(root / "system");
    auto core = Boot(argv[1], root);
    CHECK(core);
    std::cout << "core " << core->CoreName() << " " << core->CoreVersion() << ", " << core->Options().size() << " options\n";
    if (argc < 3) return 0;
    std::string error;
    if (!core->LoadGame(argv[2], error)) { std::cerr << error << "\n"; return 1; }
    const int frames = argc > 3 ? std::atoi(argv[3]) : 120;
    std::size_t samples = 0;
    for (int i = 0; i < frames; ++i) {
        core->SetPad(0, {static_cast<std::uint16_t>(i % 60 < 5 ? Start : 0), {}});
        core->RunFrame();
        samples += core->TakeAudio().size() / 2;
    }
    const auto& f = core->LastFrame();
    std::uint32_t mixed = 0;
    for (auto p : f.pixels) mixed = mixed * 31 + p;
    std::cout << "frame " << f.width << "x" << f.height << " serial " << f.serial << " hash " << std::hex << mixed << std::dec
              << ", aspect " << core->DisplayAspect() << ", fps " << core->Av().fps << ", " << samples << " samples at "
              << core->Av().sample_rate << "\n";
    auto state = core->SaveState();
    CHECK(state && !state->empty());
    core->RunFrame();
    CHECK(core->LoadState(*state));
    std::cout << "state " << state->size() << " bytes, round trip ok\n";
    if (argc > 4) { // Write the last frame as a PPM to look at.
        std::ofstream out(argv[4], std::ios::binary);
        out << "P6\n" << f.width << " " << f.height << "\n255\n";
        for (auto p : f.pixels) { const char rgb[3] = {char(p >> 16), char(p >> 8), char(p)}; out.write(rgb, 3); }
    }
    return 0;
}

/// Opens, plays and closes the same game `count` times in one process, as the library does when the
/// player leaves a game and starts it again: every close lets go of the core and its library.
static int Cycle(const char* core_file, const char* game, int count) {
    const fs::path root = fs::temp_directory_path() / "arara-classic-cycle";
    fs::create_directories(root / "system");
    for (int round = 1; round <= count; ++round) {
        auto core = Boot(core_file, root);
        CHECK(core);
        std::string error;
        if (!core->LoadGame(game, error)) { std::cerr << error << "\n"; return 1; }
        for (int i = 0; i < 120; ++i) {
            core->SetPad(0, {static_cast<std::uint16_t>(i % 60 < 5 ? Start : 0), {}});
            core->RunFrame();
            (void)core->TakeAudio();
        }
        CHECK(core->LastFrame().serial > 0);
        auto state = core->SaveState();
        CHECK(state && !state->empty());
        core.reset(); // the game, the core and its library closed
        std::cout << "round " << round << ": played, saved a state and closed\n";
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 3 && std::string_view{argv[1]} == "--cycle") return Cycle(argv[2], argv[3], argc > 4 ? std::atoi(argv[4]) : 3);
    if (argc > 1 && std::string_view{argv[1]} != "--fake") return Real(argc, argv);
    const fs::path fake = argc > 2 ? argv[2] : "./classic-fake-core.so";
    const fs::path root = fs::temp_directory_path() / "arara-classic-test";
    fs::remove_all(root);
    fs::create_directories(root / "system");
    const fs::path game = root / "Meu Jogo.nes";
    { std::ofstream(game, std::ios::binary) << "FAKE rom"; }

    // Systems table.
    CHECK(ForPath("C:/x/Super Mario.NES") && ForPath("C:/x/Super Mario.NES")->id == "nes");
    CHECK(ForPath("a/b.gba")->system == System::GameBoyAdvance);
    CHECK(ForPath("a/b.cue")->id == "psx" && NeedsBios(*ForPath("a/b.cue")));
    CHECK(!ForPath("a/b.chd") && !ForPath("a/b.iso") && !ForPath("a/b.xex") && !ForPath("a.b/c"));
    CHECK(ForId("snes") && Info(System::GameGear).portable);
    CHECK(ForPath("a/Shenmue.cdi")->id == "dreamcast" && ForPath("a/b.GDI")->gpu && !NeedsBios(*ForPath("a/b.gdi")));
    CHECK(ForMediaPath("jogos/Dreamcast/Sonic.chd")->system == System::Dreamcast && ForMediaPath("x/Sonic.dc.chd")->gpu);
    CHECK(ForMediaPath("jogos/psx/Crash.chd")->system == System::PlayStation && !ForMediaPath("jogos/God.chd"));
    CHECK(!ForMediaPath("dc.chd") && !ForMediaPath("dreamcast/") && ForPath("a/b.cue")->gpu && !ForPath("a/b.nes")->gpu);
    CHECK(ForPath("a/b.cso")->id == "psp" && !Info(System::Psp).assets.empty() && Info(System::Dreamcast).assets.empty());
    CHECK(ForMediaPath("jogos/PSP/God of War.iso")->system == System::Psp && ForMediaPath("x/Patapon.psp.pbp")->gpu);
    CHECK(ForMediaPath("jogos/ps1/Crash.pbp")->system == System::PlayStation && !ForMediaPath("jogos/God.iso"));
    CHECK(ForPath("a/Zelda.rvz")->id == "gamecube" && ForMediaPath("jogos/Wii/Mario Kart.iso")->system == System::GameCube);
    CHECK(ForMediaPath("x/Melee.gc.iso")->gpu && Info(System::GameCube).assets == L"dolphin-emu" && !ForMediaPath("x/Melee.iso"));
    CHECK(AllExtensions().find(".sfc") != std::string::npos && AllExtensions().find(",,") == std::string::npos);
    {
        // GameCube or Wii, by name, by the image's own header, then by folder.
        std::vector<std::uint8_t> head(0x8020, 0);
        const auto put32 = [&](std::size_t at, std::uint32_t v) { head[at] = v >> 24; head[at + 1] = v >> 16; head[at + 2] = v >> 8; head[at + 3] = v; };
        CHECK(IsWiiDisc("x/Mario.wbfs", {}) && IsWiiDisc("x/Mario.wii.iso", {}) && !IsWiiDisc("wii/Melee.gc.iso", {}));
        put32(0x1C, 0xC2339F3Du);
        CHECK(!IsWiiDisc("wii/Melee.iso", head));
        std::fill(head.begin(), head.end(), 0);
        put32(0x18, 0x5D1C9EA3u);
        CHECK(IsWiiDisc("x/Zelda.iso", head));
        std::fill(head.begin(), head.end(), 0);
        head[0] = 'R', head[1] = 'V', head[2] = 'Z', head[3] = 1;
        put32(0x48, 1);
        CHECK(!IsWiiDisc("wii/Zelda.rvz", head));
        put32(0x48, 2);
        CHECK(IsWiiDisc("x/Zelda.rvz", head));
        std::fill(head.begin(), head.end(), 0);
        head[0] = 0x0B, head[1] = 0xB1, head[2] = 0x0B, head[3] = 0xB1, head[4] = 1;
        CHECK(IsWiiDisc("x/Sports.gcz", head));
        head[4] = 0;
        CHECK(!IsWiiDisc("x/Sports.gcz", head));
        std::fill(head.begin(), head.end(), 0);
        head[0] = 'C', head[1] = 'I', head[2] = 'S', head[3] = 'O';
        put32(0x8000 + 0x18, 0x5D1C9EA3u);
        CHECK(IsWiiDisc("x/Sports.ciso", head));
        CHECK(IsWiiDisc("jogos/Wii/Nada.rvz", {}) && !IsWiiDisc("jogos/gc/Nada.rvz", {}));
    }
    {
        // The player's buttons: kept as text, read back over the console's default.
        auto map = DefaultButtons();
        CHECK(map.xbox[0] == XboxButton::A && map.xbox[1] == XboxButton::B && DefaultButtons(true).xbox[1] == XboxButton::A);
        map.xbox[0] = XboxButton::RT;
        map.xbox[6] = XboxButton::RB; // L2 on a shoulder button
        CHECK(ParseButtons(SerializeButtons(map), DefaultButtons()) == map);
        CHECK(ParseButtons("b=x\r\nnonsense\nl2=zz\nstart=view\n", DefaultButtons()).xbox[0] == XboxButton::X);
        CHECK(ParseButtons("start=view", DefaultButtons()).xbox[10] == XboxButton::View &&
              ParseButtons("l2=zz", DefaultButtons()).xbox[6] == XboxButton::LT);
        CHECK(Cycle(XboxButton::View, 1) == XboxButton::None && Cycle(XboxButton::None, -1) == XboxButton::View);
        // A pad button that runs faster or rewinds is Arara's; with neither on it, it plays the game.
        {
            PadState taken;
            XboxPress rt{.right_trigger = 1.0};
            rt.buttons = 1u << static_cast<unsigned>(XboxButton::RT);
            ApplyButtons(map, rt, taken);
            CHECK(!(taken.buttons & B) && taken.triggers[1] == 0);
        }
        map.faster = map.rewind = XboxButton::None;
        CHECK(ParseButtons(SerializeButtons(map), DefaultButtons()) == map);
        PadState pad;
        XboxPress press{.left_trigger = 0.5, .right_trigger = 1.0};
        press.buttons = 1u << static_cast<unsigned>(XboxButton::RT) | 1u << static_cast<unsigned>(XboxButton::RB);
        ApplyButtons(map, press, pad);
        // RT plays B; RB plays both R and L2 (fully: a shoulder has no travel); R2 on RT goes as far as it.
        CHECK((pad.buttons & B) && (pad.buttons & R) && (pad.buttons & L2) && !(pad.buttons & A));
        CHECK(pad.triggers[0] == 0 && pad.triggers[1] == 32767);
        PadState plain;
        ApplyButtons(DefaultButtons(false, System::PlayStation), XboxPress{.left_trigger = 0.25}, plain);
        CHECK(plain.buttons == 0 && plain.triggers[0] == static_cast<std::int16_t>(0.25 * 32767.0));
    }
    // The left stick works the D-pad only on the consoles whose pad has no stick.
    CHECK(HasAnalogStick(System::GameCube) && HasAnalogStick(System::Psp) && HasAnalogStick(System::Dreamcast) &&
          HasAnalogStick(System::PlayStation) && !HasAnalogStick(System::Snes) && !HasAnalogStick(System::GameBoyAdvance));
    // The left stick works the D-pad there and on the PlayStation, whose first pad had no stick.
    CHECK(StickMovesDpad(System::Snes) && StickMovesDpad(System::PlayStation) && !StickMovesDpad(System::GameCube) &&
          !StickMovesDpad(System::Psp) && !StickMovesDpad(System::Dreamcast));
    CHECK(Info(System::PlayStation).gpu); // SwanStation draws on the graphics device

    {
        auto core = Boot(fake, root);
        CHECK(core);
        CHECK(core->CoreName() == "Fake");
        CHECK(core->Options().size() == 1 && core->Options()[0].value == "blue" && core->Options()[0].category == "video");
        std::string error;
        CHECK(!Core::Open(nullptr, {}, error)); // one core at a time, and none without a library
        CHECK(core->LoadGame(game, error));
        CHECK(core->GameName() == "Meu Jogo");
        core->RunFrame();
        const auto& f = core->LastFrame();
        CHECK(f.width == 4 && f.height == 2 && f.serial == 1);
        CHECK(f.pixels[1] == 0xFF0000FFu); // blue in 565 -> 0xFF0000FF
        CHECK(core->DisplayAspect() == 2.0f);
        CHECK(core->TakeAudio().size() == 735 * 2 && core->TakeAudio().empty());
        CHECK(core->SetOption("fake_color", "red") && !core->SetOption("fake_color", "green") && !core->SetOption("x", "red"));
        CHECK(core->Options()[0].default_value == "blue" && core->Options()[0].visible);
        // The disc tray: two discs, the second by its name; a change opens and closes the tray.
        CHECK(core->DiscCount() == 2 && core->DiscIndex() == 0 && core->DiscLabel(0).empty() && core->DiscLabel(1) == "Disco B");
        CHECK(core->InsertDisc(1) && core->DiscIndex() == 1 && !core->InsertDisc(2) && core->InsertDisc(1));
        core->SetPad(0, {static_cast<std::uint16_t>(A | Start), {}});
        core->RunFrame();
        CHECK(f.pixels[1] == 0xFF00FF00u); // A held: green
        CHECK((f.pixels[0] & 0xFFFF) != 0);  // the bitmask reached the core
        core->SetPad(0, {});
        core->RunFrame();
        CHECK(f.pixels[1] == 0xFFFF0000u); // red option
        auto state = core->SaveState();
        CHECK(state && state->size() == 4);
        core->RunFrame();
        core->RunFrame();
        CHECK(core->LoadState(*state));
        auto again = core->SaveState();
        CHECK(again && *again == *state);
        CHECK(core->FlushSaveRam());
        CHECK(fs::exists(root / "saves" / "Meu Jogo.srm"));
        CHECK(core->OptionValues().at("fake_color") == "red");
    }
    {
        // A value the console cannot use is left out, and a choice of it falls back to one shown.
        std::string error;
        auto library = OpenLibrary(fake, error);
        CHECK(library);
        CoreSetup setup;
        setup.system_dir = root / "system";
        setup.save_dir = root / "saves";
        setup.options = {{"fake_color", "blue"}};
        setup.hidden_values = {{"fake_color", {"blue"}}};
        auto core = Core::Open(std::move(library), std::move(setup), error);
        CHECK(core && core->Options()[0].values.size() == 1 && core->Options()[0].value == "red" &&
              core->Options()[0].default_value == "red");
    }
    {
        // Arara's own network play setting, after the core's, in the player's language, with its value kept.
        std::string error;
        auto library = OpenLibrary(fake, error);
        CHECK(library);
        CoreSetup setup;
        setup.system_dir = root / "system";
        setup.save_dir = root / "saves";
        setup.options = {{"arara_netplay", "join"}};
        setup.extra_options = Jadyx::Classic::Netplay::Definitions("pt");
        auto core = Core::Open(std::move(library), std::move(setup), error);
        CHECK(core);
        const auto& options = core->Options();
        const auto net = std::find_if(options.begin(), options.end(), [](const auto& o) { return o.key == "arara_netplay"; });
        CHECK(net != options.end() && net == options.end() - 1 && net->value == "join" && net->default_value == "disabled");
        CHECK(net->values.size() == 3 && net->values[1].second == "Hospedar (jogador 1)");
        CHECK(core->OptionValues().at("arara_netplay") == "join");
        CHECK(Jadyx::Classic::Netplay::Offered(Jadyx::Classic::System::Nes) && !Jadyx::Classic::Netplay::Offered(Jadyx::Classic::System::Psp));
    }
    {
        // A second session in the same process, its battery save put back and the option kept.
        auto core = Boot(fake, root, {{"fake_color", "red"}});
        CHECK(core);
        CHECK(core->Options()[0].value == "red");
        std::string error;
        CHECK(core->LoadGame(game, error));
        std::ifstream in(root / "saves" / "Meu Jogo.srm", std::ios::binary);
        char first = 0;
        in.get(first);
        CHECK(first == 2); // Start was held on the second frame (counter 1)
    }
    {
        // A core that draws on the graphics device: offered the platform's, given it once the game is
        // loaded, its pictures kept by the device and read back only when asked.
        struct FakeDevice final : HardwareRender {
            retro_hw_render_interface face{RETRO_HW_RENDER_INTERFACE_D3D11, 1};
            unsigned taken = 0, reads = 0, last_w = 0;
            unsigned ContextType() const override { return RETRO_HW_CONTEXT_D3D11; }
            const void* Interface() override { return &face; }
            bool TakeFrame(unsigned w, unsigned) override { ++taken; last_w = w; return true; }
            bool ReadPixels(std::vector<std::uint32_t>& p, unsigned w, unsigned h) override {
                ++reads;
                p.assign(std::size_t{w} * h, 0xFF123456u);
                return true;
            }
        } device;
        const fs::path hw_game = root / "Desenho.nes";
        { std::ofstream(hw_game, std::ios::binary) << "FAKE hw"; }
        std::string error;
        auto library = OpenLibrary(fake, error);
        CHECK(library);
        auto* resets = reinterpret_cast<int (*)()>(library->Symbol("fake_hw_resets"));
        auto* destroys = reinterpret_cast<int (*)()>(library->Symbol("fake_hw_destroys"));
        auto* version = reinterpret_cast<unsigned (*)()>(library->Symbol("fake_hw_interface"));
        auto* trigger = reinterpret_cast<int (*)(unsigned)>(library->Symbol("fake_trigger"));
        CHECK(resets && destroys && version && trigger);
        CoreSetup setup;
        setup.system_dir = root / "system";
        setup.save_dir = root / "saves";
        setup.hardware = &device;
        {
            auto core = Core::Open(std::move(library), std::move(setup), error);
            CHECK(core);
            CHECK(core->LoadGame(hw_game, error));
            CHECK(core->DrawsInHardware() && resets() == 1 && version() == 1);
            core->RunFrame();
            core->RunFrame();
            const auto& f = core->LastFrame();
            CHECK(f.hardware && f.width == 640 && f.height == 480 && f.serial == 2 && f.pixels.empty());
            CHECK(device.taken == 2 && device.last_w == 640 && device.reads == 0);
            CHECK(core->Picture().pixels.size() == 640u * 480 && core->Picture().pixels[0] == 0xFF123456u);
            CHECK(device.reads == 1); // once per frame, however often it is asked
            // Analog triggers: how far each is pressed; a bit alone stands for a full press.
            PadState pad{static_cast<std::uint16_t>(L2 | R2), {}};
            pad.triggers = {1000, 0};
            core->SetPad(0, pad);
            core->RunFrame();
            CHECK(trigger(0) == 1000 && trigger(1) == 0x7FFF);
            core->SetPad(0, {});
            core->RunFrame();
            CHECK(trigger(0) == 0 && trigger(1) == 0);
        }
    }
    {
        // A game that closes itself: no frame after it, and the host knows.
        const fs::path bye = root / "Fim.nes";
        { std::ofstream(bye, std::ios::binary) << "FAKE bye"; }
        auto core = Boot(fake, root);
        std::string error;
        CHECK(core && core->LoadGame(bye, error) && !core->ShutdownRequested());
        core->RunFrame();
        CHECK(core->ShutdownRequested() && core->LastFrame().serial == 0);
        core->RunFrame();
        CHECK(core->LastFrame().serial == 0);
    }
    {
        // Sound: one second of each rate comes out as one second at 48 kHz, give or take the nudge.
        for (const double rate : {32040.0, 44100.0, 131072.0}) {
            Resampler resampler;
            resampler.SetInputRate(rate);
            std::vector<std::int16_t> out;
            const std::size_t chunk = static_cast<std::size_t>(rate / 60);
            std::vector<std::int16_t> in(chunk * 2, 1000);
            for (int i = 0; i < 60; ++i) resampler.Process(in, 4800, 4800, out);
            CHECK(out.size() % 2 == 0);
            const double seconds = static_cast<double>(out.size() / 2) / 48000.0;
            CHECK(seconds > 0.99 && seconds < 1.01);
            CHECK(std::all_of(out.begin(), out.end(), [](std::int16_t v) { return v == 1000 || v == 0; }));
            // An empty queue speeds up, a full one slows down.
            std::vector<std::int16_t> fast, slow;
            Resampler a, b;
            a.SetInputRate(rate);
            b.SetInputRate(rate);
            for (int i = 0; i < 60; ++i) { a.Process(in, 0, 4800, fast); b.Process(in, 9600, 4800, slow); }
            CHECK(fast.size() > out.size() && slow.size() < out.size());
        }
    }
    {
        // States with their pictures, written whole.
        const auto folder = GameFolder(root, "nes", "Jogo: \"um\"?. ");
        CHECK(folder.filename() == "Jogo_ _um__");
        Frame frame{4, 2, std::vector<std::uint32_t>(8, 0xFF102030u), 1};
        const auto thumb = Thumbnail(frame, 2.0f, 8);
        CHECK(thumb.width == 4 && thumb.height == 2 && thumb.rgba[0] == 0x10 && thumb.rgba[2] == 0x30 && thumb.rgba[3] == 0xFF);
        const std::vector<std::uint8_t> state{1, 2, 3};
        CHECK(!ReadState(folder, 3) && !StateTime(folder, 3));
        CHECK(WriteState(folder, 3, state, thumb));
        CHECK(ReadState(folder, 3) == state && StateTime(folder, 3));
        const auto picture = ReadPicture(folder, 3);
        CHECK(picture.Valid() && picture.rgba == thumb.rgba);
        CHECK(WriteState(folder, 3, state, {})); // a new state without a picture takes the old one away
        CHECK(!ReadPicture(folder, 3).Valid());
        {
            // The library's cover: the picture's middle square as a BMP, the bottom row first.
            StatePicture wide{4, 2, std::vector<std::uint8_t>(32, 0)};
            for (unsigned i = 0; i < 8; ++i) wide.rgba[i * 4] = static_cast<std::uint8_t>(i), wide.rgba[i * 4 + 3] = 0xFF;
            const auto bmp = CoverBitmap(wide, 2);
            CHECK(bmp.size() == 54 + 16 && bmp[0] == 'B' && bmp[1] == 'M' && bmp[28] == 32 && bmp[18] == 2 && bmp[22] == 2);
            // Columns 1 and 2 of 4 are the middle; the BMP's first row is the picture's bottom one (pixels 5, 6).
            CHECK(bmp[54 + 2] == 5 && bmp[54 + 4 + 2] == 6 && bmp[54 + 8 + 2] == 1 && bmp[54 + 12 + 2] == 2);
            CHECK(CoverBitmap({}).empty());
        }
        CHECK(!WriteState(folder, SlotCount, state, thumb) && !WriteState(folder, 1, {}, thumb));
        CHECK(RemoveState(folder, 3) && !ReadState(folder, 3));
    }
    {
        // Four players: past two, the adapter the core names goes in on its port, and out again.
        std::string error;
        auto library = OpenLibrary(fake, error);
        CHECK(library);
        auto* device = reinterpret_cast<unsigned (*)(unsigned)>(library->Symbol("fake_port_device"));
        CHECK(device);
        CoreSetup setup;
        setup.system_dir = root / "system";
        setup.save_dir = root / "saves";
        auto core = Core::Open(std::move(library), std::move(setup), error);
        CHECK(core && core->LoadGame(game, error));
        CHECK(core->MaxPlayers() == 4 && device(0) == RETRO_DEVICE_JOYPAD && device(1) == RETRO_DEVICE_JOYPAD);
        core->SetPlayers(3);
        CHECK(device(1) == RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1));
        core->SetPlayers(4);
        CHECK(device(1) == RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1));
        core->SetPlayers(2);
        CHECK(device(1) == RETRO_DEVICE_JOYPAD);
        CHECK(IsFourPlayerAdapter("NES Four Score") && IsFourPlayerAdapter("Team Player") && !IsFourPlayerAdapter("DualShock"));
    }
    if (MenuChecks()) return 1;
    std::puts("classic core: ok");
    return 0;
}
