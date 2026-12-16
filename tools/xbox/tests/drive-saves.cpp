// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
// The saves' copy on the player's drive, with a drive that can be pulled out at any step.
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <source_location>
#include "jadyx/library/save_transfer.h"
#include "jadyx/storage/atomic_file.h"
#include "jadyx/storage/drive_saves.h"
using namespace Jadyx;
using namespace Jadyx::DriveSaves;
namespace fs = std::filesystem;

static void Check(bool ok, std::source_location where = std::source_location::current()) {
    if (!ok) { std::fprintf(stderr, "drive-saves: check failed at line %u\n", where.line()); std::exit(1); }
}
struct MemoryDrive final : Drive {
    std::map<std::string, std::string> files;
    int writes_left = -1;  ///< Writing, renaming or removing once more than this throws, as a pulled drive.
    bool half{};           ///< The write that fails leaves half a file behind.
    bool corrupt{};        ///< Keeps something else than what was written, without saying so.
    void Step() {
        if (writes_left == 0) throw DriveError{"pulled out"};
        if (writes_left > 0) --writes_left;
    }
    std::vector<std::string> List() override {
        std::vector<std::string> names;
        for (const auto& [name, bytes] : files) names.push_back(name);
        return names;
    }
    std::optional<std::string> Read(const std::string& name, std::uint64_t limit) override {
        const auto found = files.find(name);
        if (found == files.end() || found->second.size() > limit) return std::nullopt;
        return found->second;
    }
    void Write(const std::string& name, std::string_view bytes) override {
        if (writes_left == 0 && half) files[name] = bytes.substr(0, bytes.size() / 2);
        Step();
        files[name] = bytes;
        if (corrupt && bytes.size() > 10) files[name][9] ^= 1;
    }
    void Rename(const std::string& from, const std::string& to) override {
        Step();
        Check(files.contains(from) && !files.contains(to));
        files[to] = files[from];
        files.erase(from);
    }
    void Remove(const std::string& name) override { Step(); files.erase(name); }
};
static fs::path base;
struct Console {
    fs::path root;
    Unit unit;
    Memory memory;
    explicit Console(const std::string& name)
        : root{base / name}, unit{"switch/0100", root / "save" / "0100", "Jogo"}, memory{root / "drive-saves"} {}
    void Save(const std::string& text) const {
        Check(WriteFileAtomically(unit.folder / "slot" / "data.bin", text));
        Check(WriteFileAtomically(unit.folder / "system.dat", "s"));
    }
    std::string Loaded() const { return ReadWholeFile(unit.folder / "slot" / "data.bin").value_or("(none)"); }
    fs::path Backups() const { return root / "backups"; }
    std::size_t Kept() const {
        std::size_t n = 0;
        std::error_code ec;
        for (fs::directory_iterator it{Backups() / "switch" / "0100", ec}, end; !ec && it != end; ++it) ++n;
        return n;
    }
};

int main() {
    base = fs::temp_directory_path() / "arara-drive-saves";
    fs::remove_all(base);
    {
        // One console: nothing to ask, one generation per change, none without one.
        MemoryDrive drive;
        Console a{"a"};
        Check(Publish(a.unit, drive, a.memory, 1) == Copied::NoSave && drive.files.empty());
        Check(!DriveSaves::Check(a.unit, drive, a.memory).ask);
        a.Save("one");
        Check(Publish(a.unit, drive, a.memory, 2) == Copied::Written && drive.files.size() == 2);
        Check(Publish(a.unit, drive, a.memory, 3) == Copied::Same && drive.files.size() == 2);
        a.Save("two"); // The app was closed before the copy: the console only went further.
        Check(!DriveSaves::Check(a.unit, drive, a.memory).ask);
        Check(Publish(a.unit, drive, a.memory, 4) == Copied::Written);
        Check(Newest(drive)->number == 2 && Newest(drive)->saved == 4 && Newest(drive)->title == "Jogo");

        // Another console without a save of this: asked, and it goes on from the drive.
        Console b{"b"};
        auto seen = DriveSaves::Check(b.unit, drive, b.memory);
        Check(seen.ask && !seen.console_save && seen.drive.number == 2);
        Check(Adopt(b.unit, seen.drive, drive, b.memory, b.Backups(), 5).empty() && b.Loaded() == "two" && b.Kept() == 0);
        Check(!DriveSaves::Check(b.unit, drive, b.memory).ask);
        b.Save("three");
        Check(Publish(b.unit, drive, b.memory, 6) == Copied::Written);

        // Back on the first: asked although it did not change, since the date never decides.
        seen = DriveSaves::Check(a.unit, drive, a.memory);
        Check(seen.ask && seen.console_save && seen.console_saved > 0 && seen.drive.number == 3);
        // It stays with its own: not asked again, and the other's generation is never tidied away.
        Check(Decline(a.unit, seen.drive, a.memory));
        Check(!DriveSaves::Check(a.unit, drive, a.memory).ask && a.Loaded() == "two");
        for (int i = 0; i < 12; ++i) {
            a.Save("a" + std::to_string(i));
            Check(Publish(a.unit, drive, a.memory, 10 + i) == Copied::Written);
        }
        Check(drive.files.contains("save-000003.info") && drive.files.contains("save-000003.zip"));
        Check(!drive.files.contains("save-000004.info") && !drive.files.contains("save-000004.zip"));
        Check(drive.files.size() == 2 * (KeptGenerations + 2)); // The newest, the kept and the turned down one.

        // The other one now chooses the drive's: what it had is kept.
        seen = DriveSaves::Check(b.unit, drive, b.memory);
        Check(seen.ask && Adopt(b.unit, seen.drive, drive, b.memory, b.Backups(), 40).empty());
        Check(b.Loaded() == "a11" && b.Kept() == 1);
        // A reset console remembers nothing, and is asked.
        fs::remove_all(b.root);
        Console reset{"b"};
        Check(DriveSaves::Check(reset.unit, drive, reset.memory).ask);
        // What a console remembers survives its restart.
        Console again{"a"};
        Check(!DriveSaves::Check(again.unit, drive, again.memory).ask);
        // A save erased on purpose: asked once, and "from the console" is an answer.
        fs::remove_all(again.unit.folder);
        seen = DriveSaves::Check(again.unit, drive, again.memory);
        Check(seen.ask && !seen.console_save && Decline(again.unit, seen.drive, again.memory));
        Check(!DriveSaves::Check(again.unit, drive, again.memory).ask);
    }
    // Pulled out at every step of a copy: the previous generation stays whole and newest, the save
    // untouched, and the next copy goes through.
    for (const bool half : {false, true})
        for (int step = 0; step < 12; ++step) {
            fs::remove_all(base);
            MemoryDrive drive;
            Console a{"a"};
            a.Save("one");
            Check(Publish(a.unit, drive, a.memory, 1) == Copied::Written);
            a.Save("two");
            drive.writes_left = step;
            drive.half = half;
            std::string why;
            const auto result = Publish(a.unit, drive, a.memory, 2, &why);
            Check(result == (step < 4 ? Copied::Failed : Copied::Written));
            Check(step >= 4 || why == "pulled out");
            const auto newest = Newest(drive);
            Check(newest && newest->number == (step < 4 ? 1u : 2u) && drive.files.at(newest->number == 1 ? "save-000001.zip" : "save-000002.zip").size() == newest->bytes);
            Check(a.Loaded() == "two");
            drive.writes_left = -1;
            Check(!DriveSaves::Check(a.unit, drive, a.memory).ask);
            a.Save("three");
            Check(Publish(a.unit, drive, a.memory, 3) == Copied::Written);
            for (const auto& name : drive.List()) Check(!name.ends_with(".part"));
            Console b{"b"};
            Check(Adopt(b.unit, *Newest(drive), drive, b.memory, b.Backups(), 4).empty() && b.Loaded() == "three");
        }
    {
        // A drive that lies, a damaged copy and an archive that climbs out: nothing changes here.
        fs::remove_all(base);
        MemoryDrive drive;
        Console a{"a"}, b{"b"};
        a.Save("one");
        drive.corrupt = true;
        Check(Publish(a.unit, drive, a.memory, 1) == Copied::Failed && !Newest(drive));
        drive.corrupt = false;
        Check(Publish(a.unit, drive, a.memory, 2) == Copied::Written);
        b.Save("mine");
        const auto good = *Newest(drive);
        const auto name = "save-00000" + std::to_string(good.number) + ".zip";
        auto bytes = drive.files.at(name);
        drive.files.at(name)[50] ^= 1;
        Check(!Adopt(b.unit, good, drive, b.memory, b.Backups(), 3).empty() && b.Loaded() == "mine" && b.Kept() == 0);
        drive.files.at(name) = bytes;
        auto cut = drive.files.at("save-00000" + std::to_string(good.number) + ".info");
        drive.files.at("save-00000" + std::to_string(good.number) + ".info") = cut.substr(0, cut.size() - 3);
        Check(!Newest(drive)); // An info cut short publishes nothing.
        // An Adopt cut between its two renames: the save comes back.
        fs::rename(b.unit.folder, fs::path{b.unit.folder} += ".arara-old");
        fs::create_directories(fs::path{b.unit.folder} += ".arara-new");
        Recover(b.unit, b.Backups());
        Check(b.Loaded() == "mine" && !fs::exists(fs::path{b.unit.folder} += ".arara-new"));
        // After both: the new one stays, the old one becomes a copy.
        fs::copy(b.unit.folder, fs::path{b.unit.folder} += ".arara-old", fs::copy_options::recursive);
        b.Save("newer");
        Recover(b.unit, b.Backups());
        Check(b.Loaded() == "newer" && b.Kept() == 1);
    }
    {
        // Backups kept inside the folder (the PS2 cards') are not part of the save.
        MemoryDrive drive;
        Console a{"c"};
        a.unit.skip = ".arara-backups";
        a.Save("one");
        Check(Publish(a.unit, drive, a.memory, 1) == Copied::Written);
        Check(WriteFileAtomically(a.unit.folder / ".arara-backups" / "old" / "card.ps2", "old"));
        Check(Publish(a.unit, drive, a.memory, 2) == Copied::Same);
    }
    fs::remove_all(base);
    std::puts("PASS drive saves: whole generations, pulled drive at every step, the player chooses, what is replaced is kept");
}
