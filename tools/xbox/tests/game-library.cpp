// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include "jadyx/library/game_library.h"
#include "jadyx/app/boot_media_route.h"
#include "jadyx/library/gow3_graphics_settings.h"
#include "jadyx/storage/atomic_file.h"

int main() {
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() /
        ("eden-library-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(root);
    struct Cleanup { fs::path root; ~Cleanup() { fs::remove_all(root); } } cleanup{root};
    assert(Jadyx::ScanGameLibrary(root).entries.empty());
    assert(Jadyx::ScanGameLibrary(root / "missing").missing_root);
    fs::create_directory(root / "nested");
    for (const auto& name : {"b.XCI", "a.nsp", "ignored.txt", "partial.nsp.tmp"})
        std::ofstream{root / name};
    std::ofstream{root / "nested" / "homebrew.NRO"};
    const auto scan = Jadyx::ScanGameLibrary(root);
    assert(scan.entries.size() == 3 && scan.error.empty() && !scan.limited);
    assert(scan.entries[0].relative_path == "a.nsp");
    assert(scan.entries[1].relative_path == "b.XCI");
    assert(scan.entries[2].relative_path == fs::path{"nested"} / "homebrew.NRO");
    std::stop_source source;
    source.request_stop();
    assert(Jadyx::ScanGameLibrary(root, source.get_token()).entries.empty());
    auto deep = root;
    for (int i = 0; i < 6; ++i) { deep /= "level"; fs::create_directory(deep); }
    std::ofstream{deep / "too-deep.nsp"};
    assert(Jadyx::ScanGameLibrary(root).entries.size() == 3);
    std::error_code ec;
    fs::create_directory_symlink(root / "nested", root / "link", ec);
    if (!ec) assert(Jadyx::ScanGameLibrary(root).entries.size() == 3);
    // Direct boot and library launch must agree on native engine eligibility.
    assert(Jadyx::HasNativeWindowAdapter("disc.ps2.iso"));
    assert(Jadyx::HasNativeWindowAdapter("jadyx-usb:/jadyx-games-a/Disc.X360.ISO"));
    assert(Jadyx::HasNativeWindowAdapter("default.xex"));
    assert(Jadyx::HasNativeWindowAdapter("disc.chd"));
    assert(!Jadyx::HasNativeWindowAdapter("unassigned.iso"));
    assert(!Jadyx::HasNativeWindowAdapter("eboot.bin"));
    assert(!Jadyx::HasNativeWindowAdapter("switch.nsp"));
    assert(!Jadyx::HasNativeWindowAdapter(Jadyx::MiiEditorLaunch));
    assert(Jadyx::ResolveConfiguredGamePath("LocalState", "disc.ps2.iso") ==
           "LocalState\\games\\disc.ps2.iso");
    assert(Jadyx::ResolveConfiguredGamePath("LocalState", "jadyx-usb:/jadyx-games-a/game.xex") ==
           "jadyx-usb:/jadyx-games-a/game.xex");
    assert(Jadyx::ResolveConfiguredGamePath("", "disc.chd").empty());
    assert(Jadyx::ResolveConfiguredGamePath("LocalState", "").empty());
    using Jadyx::MediaKind;
    assert(Jadyx::ClassifyMediaPath("game.iso") == MediaKind::AmbiguousDisc);
    assert(Jadyx::ClassifyMediaPath("jadyx-usb:/jadyx-games-a/Disc.PS2.ISO") == MediaKind::PS2Disc);
    assert(Jadyx::ClassifyMediaPath("Disc.X360.ISO") == MediaKind::Xbox360Disc);
    assert(Jadyx::ClassifyMediaPath("folder.ps2.iso/game.iso") == MediaKind::AmbiguousDisc);
    std::ofstream{root / "disc.ps2.iso"};
    std::ofstream{root / "disc.x360.iso"};
    std::ofstream{root / "unassigned.iso"};
    const auto multi = Jadyx::ScanGameLibrary(root);
    assert(multi.entries.size() == 5);
    for (const auto& entry : multi.entries) {
        if (entry.relative_path == "disc.ps2.iso") assert(entry.platform == Jadyx::GamePlatform::PS2);
        if (entry.relative_path == "disc.x360.iso") assert(entry.platform == Jadyx::GamePlatform::Xbox360);
    }
    // Visible titles never leak ISO routing suffixes or dump annotations.
    Jadyx::LibraryEntry ps2{};
    ps2.platform = Jadyx::GamePlatform::PS2;
    ps2.name = L"Dragon Ball Z - Budokai 3 (USA) (Greatest Hits).ps2";
    ps2.launch_path = "Dragon Ball Z - Budokai 3 (USA) (Greatest Hits).ps2.iso";
    assert(Jadyx::LibraryDisplayTitle(ps2) == L"Dragon Ball Z - Budokai 3");
    assert(ps2.launch_path == "Dragon Ball Z - Budokai 3 (USA) (Greatest Hits).ps2.iso");
    assert(ps2.name == L"Dragon Ball Z - Budokai 3 (USA) (Greatest Hits).ps2");
    ps2.name = L"Game (Story Mode) [Europe].PS2.ISO";
    assert(Jadyx::LibraryDisplayTitle(ps2) == L"Game (Story Mode)");
    ps2.name = L"Game (Disc 2).chd";
    assert(Jadyx::LibraryDisplayTitle(ps2) == L"Game (Disc 2)");
    Jadyx::LibraryEntry x360{};
    x360.platform = Jadyx::GamePlatform::Xbox360;
    x360.name = L"Game (USA).X360";
    assert(Jadyx::LibraryDisplayTitle(x360) == L"Game");
    Jadyx::LibraryEntry sw{};
    sw.name = L"Game (Special Edition)";
    assert(Jadyx::LibraryDisplayTitle(sw) == sw.name);
    assert(Jadyx::LibraryPlatformLabel(ps2.platform) == L"PlayStation 2");
    assert(Jadyx::LibraryPlatformLabel(x360.platform) == L"Xbox 360");
    assert(Jadyx::LibraryPlatformLabel(sw.platform) == L"Nintendo Switch");
    // A graphics edit must not overwrite other engine settings or future values.
    const std::string current = "# engine\r\nrender_resolution=900p\r\nasync_shaders=0\n"
                                "deferred_readback=future\nstale_readback=1";
    const auto updated = Jadyx::UpdateGow3GraphicsChoice(current, 1, 1);
    assert(updated == "# engine\r\nrender_resolution=900p\r\n"
                      "deferred_readback=future\nstale_readback=1\nasync_shaders=1\n");
    assert(Jadyx::ParseGow3Graphics(updated).choices[1] == 1);
    assert(Jadyx::UpdateGow3GraphicsChoice(current, 4, 0) == current);
    assert(Jadyx::UpdateGow3GraphicsChoice("async_shaders=0\nasync_shaders=1\n", 1, 0)
           == "async_shaders=0\n");
    // Empty, block-aligned and binary reads; failure must preserve the destination.
    const auto config = root / "profile" / "graphics.cfg";
    assert(!Jadyx::ReadWholeFile(config));
    assert(Jadyx::WriteFileAtomically(config, ""));
    assert(Jadyx::ReadWholeFile(config) == std::optional<std::string>{""});
    const std::string bytes(4096, '\0');
    assert(Jadyx::WriteFileAtomically(config, bytes));
    assert(Jadyx::ReadWholeFile(config) == std::optional<std::string>{bytes});
    assert(Jadyx::WriteFileAtomically(config, updated));
    assert(Jadyx::ReadWholeFile(config) == std::optional<std::string>{updated});
    const auto directory = root / "profile" / "not-a-file";
    fs::create_directory(directory);
    assert(!Jadyx::WriteFileAtomically(directory, "bad"));
    assert(fs::is_directory(directory));
    assert(!fs::exists(directory.string() + ".tmp"));
    assert(!Jadyx::ReadWholeFile(directory));
    std::cout << "PASS library extensions, explicit ISO platform, relative paths, nesting, cancellation, empty/missing and links\n";
}
