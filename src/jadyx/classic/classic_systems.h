// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The classic consoles Arara plays through libretro cores that ship inside its own package. One row
// a console: how its games are recognized, which core plays them, how it is called on screen and
// what it needs besides the game. Only cores whose licence can sit with the app's GPL-3 are listed
// (docs/xbox/classic-consoles.md); nothing here opens RetroArch or any window of a core's own.

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace Jadyx::Classic {

enum class System : std::uint8_t {
    Nes, Snes, MegaDrive, MasterSystem, GameGear, GameBoy, GameBoyColor, GameBoyAdvance, PlayStation, Dreamcast, Psp, GameCube,
    PcEngine, PcEngineCd, Saturn, NintendoDs, Nintendo64
};

/// A file the console's core needs before any game starts (a BIOS), looked for in the system folder.
struct BiosFile {
    std::string_view name;    ///< As the core asks for it, lower case.
    std::wstring_view region; ///< Shown to the player: which consoles it came from.
};

struct SystemInfo {
    System system;
    std::string_view id;          ///< Stable: folders, saves, achievements, the portal. Never change one.
    std::wstring_view name;       ///< As players call it (the same in every language).
    std::wstring_view short_name; ///< Under a cover.
    std::array<std::string_view, 6> extensions; ///< Lower case, with the dot; empty ones end the list.
    std::wstring_view core;       ///< The core's DLL in the package.
    std::string_view core_name;   ///< The project it comes from, for the credits and the logs.
    float aspect;                 ///< The screen the console was made for, width over height.
    bool portable;                ///< A screen of its own: drawn whole, never stretched to the TV.
    std::array<BiosFile, 3> bios; ///< Any one of them is enough; none at all: no BIOS needed.
    bool gpu = false;             ///< The core draws on the graphics device (Direct3D 11), not in memory.
    /// A folder of files the core reads from its system folder (fonts, shaders), shipped beside it in the
    /// package: its system folder is then the package's, and it needs no BIOS from the player.
    std::wstring_view assets{};
};

inline constexpr std::array Systems{
    SystemInfo{System::Nes, "nes", L"Nintendo Entertainment System", L"NES", {".nes", ".fds", ".unf", ".unif"},
               L"mesen_libretro.dll", "Mesen", 4.0f / 3.0f, false, {}},
    SystemInfo{System::Snes, "snes", L"Super Nintendo", L"SNES", {".sfc", ".smc", ".bs"},
               L"bsnes_libretro.dll", "bsnes", 4.0f / 3.0f, false, {}},
    // Not ".md" yet: every README.md in a games folder would be listed as a Mega Drive game.
    SystemInfo{System::MegaDrive, "megadrive", L"Mega Drive", L"Mega Drive", {".gen", ".smd", ".68k"},
               L"clownmdemu_libretro.dll", "clownmdemu", 4.0f / 3.0f, false, {}},
    SystemInfo{System::MasterSystem, "mastersystem", L"Master System", L"Master System", {".sms", ".sg"},
               L"gearsystem_libretro.dll", "Gearsystem", 4.0f / 3.0f, false, {}},
    SystemInfo{System::GameGear, "gamegear", L"Game Gear", L"Game Gear", {".gg"},
               L"gearsystem_libretro.dll", "Gearsystem", 10.0f / 9.0f, true, {}},
    SystemInfo{System::GameBoy, "gb", L"Game Boy", L"Game Boy", {".gb"},
               L"mgba_libretro.dll", "mGBA", 10.0f / 9.0f, true, {}},
    SystemInfo{System::GameBoyColor, "gbc", L"Game Boy Color", L"Game Boy Color", {".gbc"},
               L"mgba_libretro.dll", "mGBA", 10.0f / 9.0f, true, {}},
    SystemInfo{System::GameBoyAdvance, "gba", L"Game Boy Advance", L"GBA", {".gba"},
               L"mgba_libretro.dll", "mGBA", 3.0f / 2.0f, true, {}},
    // SwanStation draws on the graphics device (Direct3D 11), where its resolution goes up to the TV's.
    SystemInfo{System::PlayStation, "psx", L"PlayStation", L"PlayStation", {".cue", ".pbp", ".m3u", ".ccd"},
               L"swanstation_libretro.dll", "SwanStation", 4.0f / 3.0f, false,
               {BiosFile{"scph5501.bin", L"América do Norte"}, BiosFile{"scph5500.bin", L"Japão"},
                BiosFile{"scph5502.bin", L"Europa"}}, true},
    // parallel-dc draws on the graphics device and has a BIOS of its own (a real one in the system
    // folder is used when it is there).
    SystemInfo{System::Dreamcast, "dreamcast", L"Dreamcast", L"Dreamcast", {".cdi", ".gdi"},
               L"flycast_libretro.dll", "parallel-dc", 4.0f / 3.0f, false, {}, true},
    // A PSP disc image (.iso) or program (.pbp) is told from a PlayStation 2 disc or a PlayStation one
    // by its folder or its name (IsPspPath); a compressed one (.cso) is always the PSP's.
    SystemInfo{System::Psp, "psp", L"PlayStation Portable", L"PSP", {".cso"},
               L"ppsspp_libretro.dll", "PPSSPP", 16.0f / 9.0f, true, {}, true, L"PPSSPP"},
    // One row for both: Dolphin plays each, and their compressed images (.rvz, .gcz, .wia) look alike.
    // A plain disc image (.iso) is told from a PlayStation 2 one by its folder or its name (IsDolphinPath).
    SystemInfo{System::GameCube, "gamecube", L"GameCube / Wii", L"GameCube / Wii", {".rvz", ".gcz", ".gcm", ".wbfs", ".wia", ".ciso"},
               L"dolphin_libretro.dll", "Dolphin", 4.0f / 3.0f, false, {}, true, L"dolphin-emu"},
    // HuCards and the SuperGrafx's; the CD games are the next row, by their folder (IsPcEngineCdPath).
    SystemInfo{System::PcEngine, "pce", L"PC Engine / TurboGrafx-16", L"PC Engine", {".pce", ".sgx"},
               L"mednafen_pce_fast_libretro.dll", "Beetle PCE Fast", 4.0f / 3.0f, false, {}},
    SystemInfo{System::PcEngineCd, "pcecd", L"PC Engine CD / TurboGrafx-CD", L"PC Engine CD", {},
               L"mednafen_pce_fast_libretro.dll", "Beetle PCE Fast", 4.0f / 3.0f, false,
               {BiosFile{"syscard3.pce", L"Super CD-ROM² System 3.0"}, BiosFile{"syscard2.pce", L"CD-ROM² System 2.0"},
                BiosFile{"syscard1.pce", L"CD-ROM² System 1.0"}}},
    // A Saturn disc (.cue, .chd, .ccd) by its folder or its name (IsSaturnPath), as a PlayStation one is.
    SystemInfo{System::Saturn, "saturn", L"Sega Saturn", L"Saturn", {},
               L"mednafen_saturn_libretro.dll", "Beetle Saturn", 4.0f / 3.0f, false,
               {BiosFile{"mpr-17933.bin", L"América do Norte e Europa"}, BiosFile{"sega_101.bin", L"Japão"}}},
    // Both screens, one above the other: a picture as tall as it is wide times one and a half.
    SystemInfo{System::NintendoDs, "nds", L"Nintendo DS", L"Nintendo DS", {".nds"},
               L"melonds_libretro.dll", "melonDS", 2.0f / 3.0f, true, {}},
    // ParaLLEl-N64 without OpenGL: angrylion draws the picture on the CPU, the interpreter runs the game.
    // Cartridges in each of their byte orders (.z64 big-endian, .v64 byte-swapped, .n64 little-endian).
    SystemInfo{System::Nintendo64, "n64", L"Nintendo 64", L"Nintendo 64", {".z64", ".n64", ".v64"},
               L"parallel_n64_libretro.dll", "ParaLLEl-N64", 4.0f / 3.0f, false, {}},
};

inline std::string Lower(std::string_view text) {
    std::string out{text};
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

/// The console a file's extension belongs to; nothing for any other file.
inline const SystemInfo* ForExtension(std::string_view extension) {
    const auto ext = Lower(extension);
    for (const auto& info : Systems)
        for (const auto known : info.extensions)
            if (!known.empty() && known == ext) return &info;
    return nullptr;
}

inline std::string_view ExtensionOf(std::string_view path) {
    const auto slash = path.find_last_of("/\\"), dot = path.find_last_of('.');
    if (dot == std::string_view::npos || (slash != std::string_view::npos && dot < slash)) return {};
    return path.substr(dot);
}

inline const SystemInfo* ForPath(std::string_view path) { return ForExtension(ExtensionOf(path)); }

/// A folder anywhere above the file named as one of `names` (lower case); the file's own name is not one.
template <std::size_t N>
inline bool InFolderNamed(std::string_view path, const std::array<std::string_view, N>& names) {
    std::size_t start = 0;
    while (start < path.size()) {
        auto end = path.find_first_of("/\\", start);
        if (end == std::string_view::npos) break;
        const auto folder = Lower(path.substr(start, end - start));
        if (std::find(names.begin(), names.end(), folder) != names.end()) return true;
        start = end + 1;
    }
    return false;
}

/// A CD image (.chd) is a PlayStation game in a folder named for the console (ps1, psx, playstation),
/// anywhere above it; elsewhere a .chd is a PlayStation 2 disc, as it always was in this library.
inline bool InPlayStationFolder(std::string_view path) {
    return InFolderNamed(path, std::array<std::string_view, 4>{"ps1", "psx", "playstation", "playstation 1"});
}

/// A PSP game that a PlayStation 2 disc (.iso) or a PlayStation program (.pbp) could also be: in a psp
/// folder, or named "<game>.psp.iso" / "<game>.psp.pbp".
inline bool IsPspPath(std::string_view path) {
    const auto lower = Lower(path);
    if (!lower.ends_with(".iso") && !lower.ends_with(".pbp")) return false;
    return lower.ends_with(".psp.iso") || lower.ends_with(".psp.pbp") ||
           InFolderNamed(path, std::array<std::string_view, 2>{"psp", "playstation portable"});
}

/// A GameCube or Wii disc image (.iso): in a gamecube, gc or wii folder, or named "<game>.gc.iso" /
/// "<game>.wii.iso".
inline bool IsDolphinPath(std::string_view path) {
    const auto lower = Lower(path);
    if (!lower.ends_with(".iso")) return false;
    return lower.ends_with(".gc.iso") || lower.ends_with(".wii.iso") ||
           InFolderNamed(path, std::array<std::string_view, 4>{"gamecube", "gc", "wii", "gamecube e wii"});
}

/// A .chd that is a Dreamcast game: in a dreamcast or dc folder, or named "<game>.dc.chd".
inline bool IsDreamcastChd(std::string_view path) {
    const auto lower = Lower(path);
    if (!lower.ends_with(".chd")) return false;
    return lower.ends_with(".dc.chd") || InFolderNamed(path, std::array<std::string_view, 2>{"dreamcast", "dc"});
}

/// A .chd that is a PlayStation game: in such a folder, or named "<game>.ps1.chd" (as a PS2 disc
/// may be named "<game>.ps2.iso"), which a single file sent from the Portal can carry.
inline bool IsPlayStationChd(std::string_view path) {
    const auto lower = Lower(path);
    if (!lower.ends_with(".chd")) return false;
    return lower.ends_with(".ps1.chd") || lower.ends_with(".psx.chd") || InPlayStationFolder(path);
}

/// A PlayStation disc as one raw image (.bin, 2352-byte sectors), named "<game>.ps1.bin" (or .psx.bin),
/// as the Portal names one it receives. A plain .bin is never a game of its own: it is a track of the
/// .cue beside it, or a cartridge of another console.
inline bool IsPlayStationBin(std::string_view path) {
    const auto lower = Lower(path);
    return lower.ends_with(".ps1.bin") || lower.ends_with(".psx.bin");
}

/// A disc of a console that shares the PlayStation's images (.cue, .chd, .ccd): by its folder anywhere
/// above it, or by its name ("<game>.saturn.cue", "<game>.pcecd.chd").
inline bool IsDiscImage(std::string_view lower) {
    return lower.ends_with(".cue") || lower.ends_with(".chd") || lower.ends_with(".ccd");
}
inline bool IsSaturnPath(std::string_view path) {
    const auto lower = Lower(path);
    if (!IsDiscImage(lower)) return false;
    return lower.find(".saturn.") != std::string::npos ||
           InFolderNamed(path, std::array<std::string_view, 2>{"saturn", "sega saturn"});
}
inline bool IsPcEngineCdPath(std::string_view path) {
    const auto lower = Lower(path);
    if (!IsDiscImage(lower)) return false;
    return lower.find(".pcecd.") != std::string::npos ||
           InFolderNamed(path, std::array<std::string_view, 6>{"pcecd", "pce-cd", "pce cd", "pc engine cd", "turbografx-cd", "tg16cd"});
}

/// The console of a file by its whole path: ForPath, and a PlayStation .chd.
inline const SystemInfo* ForMediaPath(std::string_view path);

inline const SystemInfo& Info(System system) { return Systems[static_cast<std::size_t>(system)]; }

inline const SystemInfo* ForId(std::string_view id) {
    for (const auto& info : Systems)
        if (info.id == id) return &info;
    return nullptr;
}

inline const SystemInfo* ForMediaPath(std::string_view path) {
    if (IsSaturnPath(path)) return &Info(System::Saturn);
    if (IsPcEngineCdPath(path)) return &Info(System::PcEngineCd);
    if (IsPspPath(path)) return &Info(System::Psp);
    if (IsDolphinPath(path)) return &Info(System::GameCube);
    if (IsPlayStationBin(path)) return &Info(System::PlayStation);
    if (Lower(ExtensionOf(path)) == ".iso") return nullptr; // A PlayStation 2 or Xbox 360 disc.
    if (Lower(ExtensionOf(path)) == ".chd") {
        if (IsDreamcastChd(path)) return &Info(System::Dreamcast);
        return IsPlayStationChd(path) ? &Info(System::PlayStation) : nullptr;
    }
    return ForPath(path);
}

/// A Dolphin disc is a Wii one: by its name (.wbfs, .wii.iso, .gc.iso), then by its first bytes (up to
/// 0x8020 of the file), then by a wii folder. Each image keeps the console somewhere near its start:
/// a WIA or RVZ image in its second header, a GCZ image in its own, a CISO one after its block map, and
/// a plain disc in the magic word of its header (0x5D1C9EA3 at 0x18 for Wii, 0xC2339F3D at 0x1C for GameCube).
inline bool IsWiiDisc(std::string_view path, std::span<const std::uint8_t> head) {
    const auto lower = Lower(path);
    if (lower.ends_with(".wbfs") || lower.ends_with(".wii.iso")) return true;
    if (lower.ends_with(".gc.iso")) return false;
    const auto be32 = [&](std::size_t at) -> std::uint32_t {
        if (at + 4 > head.size()) return 0;
        return std::uint32_t{head[at]} << 24 | std::uint32_t{head[at + 1]} << 16 | std::uint32_t{head[at + 2]} << 8 | head[at + 3];
    };
    const auto le32 = [&](std::size_t at) -> std::uint32_t {
        if (at + 4 > head.size()) return 0;
        return std::uint32_t{head[at + 3]} << 24 | std::uint32_t{head[at + 2]} << 16 | std::uint32_t{head[at + 1]} << 8 | head[at];
    };
    const auto disc = [&](std::size_t at) {
        if (be32(at + 0x18) == 0x5D1C9EA3u) return 1;
        if (be32(at + 0x1C) == 0xC2339F3Du) return 0;
        return -1;
    };
    int wii = -1;
    if (head.size() >= 4 && ((head[0] == 'W' && head[1] == 'I' && head[2] == 'A') || (head[0] == 'R' && head[1] == 'V' && head[2] == 'Z'))) {
        const auto type = be32(0x48); // 1: GameCube, 2: Wii; the disc's own header follows at 0x58.
        wii = type == 2 ? 1 : type == 1 ? 0 : disc(0x58);
    } else if (le32(0) == 0xB10BB10Bu) {
        wii = le32(4) == 1 ? 1 : 0;
    } else if (head.size() >= 4 && head[0] == 'C' && head[1] == 'I' && head[2] == 'S' && head[3] == 'O') {
        wii = disc(0x8000);
    } else {
        wii = disc(0);
    }
    if (wii >= 0) return wii == 1;
    return InFolderNamed(path, std::array<std::string_view, 1>{"wii"});
}

/// The console's own pad has an analog stick, so its games read the stick and the D-pad apart.
inline constexpr bool HasAnalogStick(System system) {
    return system == System::PlayStation || system == System::Dreamcast || system == System::Psp ||
           system == System::GameCube;
}

/// The left stick also works the D-pad: on the consoles whose pad has no stick, and on the PlayStation,
/// whose first pad had none and whose games mostly read the D-pad (the DualShock's sticks still reach
/// the games that read them).
inline constexpr bool StickMovesDpad(System system) {
    return !HasAnalogStick(system) || system == System::PlayStation;
}

inline bool NeedsBios(const SystemInfo& info) { return !info.bios.front().name.empty(); }

/// One of the BIOS files the console's core looks for, by its file name (any case).
inline bool IsBiosName(System system, std::string_view name) {
    const auto lower = Lower(name);
    for (const auto& bios : Info(system).bios)
        if (!bios.name.empty() && bios.name == lower) return true;
    return false;
}

/// The size every PlayStation BIOS has: 512 KiB.
inline constexpr std::uint64_t PlayStationBiosSize = 512 * 1024;

/// The console whose core looks for a BIOS by this file name (any case); none for any other name.
inline const SystemInfo* ForBiosName(std::string_view name) {
    for (const auto& info : Systems)
        if (IsBiosName(info.system, name)) return &info;
    return nullptr;
}
/// Whether a BIOS file of that console can be this big: the PlayStation's and the Saturn's are 512 KiB,
/// a PC Engine CD System Card 256 KiB (with a 512-byte header on some dumps).
inline bool BiosSizeFits(System system, std::uint64_t size) {
    switch (system) {
    case System::PlayStation: case System::Saturn: return size == 512 * 1024;
    case System::PcEngineCd: return size == 256 * 1024 || size == 256 * 1024 + 512;
    default: return false;
    }
}

/// Every extension of every console, for the portal's file picker and the drive scan.
inline std::string AllExtensions(char separator = ',') {
    std::string out;
    for (const auto& info : Systems)
        for (const auto ext : info.extensions) {
            if (ext.empty()) continue;
            if (out.find(std::string{ext} + separator) != std::string::npos) continue;
            out += ext;
            out += separator;
        }
    if (!out.empty()) out.pop_back();
    return out;
}

} // namespace Jadyx::Classic
