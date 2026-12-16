// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/storage/drive_saves.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <set>
#include <openssl/evp.h>
#include "jadyx/library/save_transfer.h"
#include "jadyx/mods/mod_layout.h"
#include "jadyx/storage/atomic_file.h"

namespace Jadyx::DriveSaves {
namespace fs = std::filesystem;
namespace {

constexpr std::size_t MaxRemembered = 256, MaxInfo = 4096;

std::string Digest(std::string_view bytes) {
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    unsigned size = 0;
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &size, EVP_sha256(), nullptr) != 1 || size != 32) return {};
    std::string text;
    constexpr char hex[] = "0123456789abcdef";
    for (unsigned i = 0; i < size; ++i) { text += hex[digest[i] >> 4]; text += hex[digest[i] & 15]; }
    return text;
}
bool IsDigest(std::string_view text) {
    return text.size() == 64 && text.find_first_not_of("0123456789abcdef") == std::string_view::npos;
}
std::string Name(unsigned number, std::string_view extension) {
    char text[32];
    std::snprintf(text, sizeof(text), "save-%06u", number);
    return text + std::string{extension};
}
/// The number of a "save-<digits><extension>" name; 0 when it is not one.
unsigned NumberOf(std::string_view name, std::string_view extension) {
    if (!name.starts_with("save-") || !name.ends_with(extension) || name.size() < 6 + extension.size()) return 0;
    name.remove_prefix(5);
    name.remove_suffix(extension.size());
    unsigned number = 0;
    const auto [end, error] = std::from_chars(name.data(), name.data() + name.size(), number);
    return error == std::errc{} && end == name.data() + name.size() && number < 1'000'000'000 ? number : 0;
}
std::string Line(std::string_view text) {
    std::string clean;
    for (const char c : text.substr(0, 200)) clean += static_cast<unsigned char>(c) < 0x20 ? ' ' : c;
    return clean;
}
std::string Describe(const Generation& g) {
    return "arara-save=1\nsha256=" + g.content + "\nbytes=" + std::to_string(g.bytes) +
           "\nsaved=" + std::to_string(g.saved) + "\ntitle=" + Line(g.title) + "\nend\n";
}
template <class Number>
bool ParseNumber(std::string_view text, Number& value) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return !text.empty() && error == std::errc{} && end == text.data() + text.size();
}
std::optional<Generation> Parse(unsigned number, std::string_view info) {
    if (!info.starts_with("arara-save=1\n") || !info.ends_with("\nend\n")) return std::nullopt;
    Generation g;
    g.number = number;
    bool size = false, time = false;
    while (!info.empty()) {
        const auto line = info.substr(0, info.find('\n'));
        info.remove_prefix(std::min(info.size(), line.size() + 1));
        if (line.starts_with("sha256=")) g.content = line.substr(7);
        else if (line.starts_with("bytes=")) size = ParseNumber(line.substr(6), g.bytes);
        else if (line.starts_with("saved=")) time = ParseNumber(line.substr(6), g.saved);
        else if (line.starts_with("title=")) g.title = line.substr(6);
    }
    if (!IsDigest(g.content) || !size || !time || g.bytes == 0 || g.bytes > MaxBytes) return std::nullopt;
    return g;
}
/// Whole generations, the newest first. One whose archive is missing is not whole.
std::vector<Generation> Generations(Drive& drive) {
    const auto names = drive.List();
    const std::set<std::string> present{names.begin(), names.end()};
    std::vector<unsigned> numbers;
    for (const auto& name : names)
        if (const auto number = NumberOf(name, ".info"); number && present.contains(Name(number, ".zip"))) numbers.push_back(number);
    std::sort(numbers.rbegin(), numbers.rend());
    std::vector<Generation> result;
    for (const auto number : numbers)
        if (const auto info = drive.Read(Name(number, ".info"), MaxInfo))
            if (auto generation = Parse(number, *info)) result.push_back(std::move(*generation));
    return result;
}

/// The console's save packed; `error` is ExportSaveFolder's word.
std::string Pack(const fs::path& folder, const std::string& skip, std::string& error) {
    std::string zip;
    error = ExportSaveFolder(folder, zip, true, skip);
    return error.empty() ? std::move(zip) : std::string{};
}

std::uint32_t Get32(std::string_view bytes, std::size_t at) {
    std::uint32_t value = 0;
    for (int i = 3; i >= 0; --i) value = value << 8 | static_cast<unsigned char>(bytes[at + static_cast<std::size_t>(i)]);
    return value;
}
unsigned Get16(std::string_view bytes, std::size_t at) { return Get32(std::string{bytes.substr(at, 2)} + std::string(2, '\0'), 0); }

/// The entries ExportSaveFolder stores, written under `folder`. Only that plain form is read, and the
/// archive's SHA-256 has been checked: anything else is refused whole.
std::string Unpack(std::string_view zip, const fs::path& folder) {
    std::error_code ec;
    fs::create_directories(folder, ec);
    if (ec) return "cannot create the folder: " + ec.message();
    std::size_t at = 0, files = 0;
    while (at + 4 <= zip.size() && Get32(zip, at) == 0x04034B50) {
        if (at + 30 > zip.size() || Get16(zip, at + 8) != 0) return "not a stored archive";
        const std::size_t size = Get32(zip, at + 18), name_size = Get16(zip, at + 26), extra = Get16(zip, at + 28);
        if (Get32(zip, at + 22) != size || at + 30 + name_size + extra + size > zip.size()) return "truncated archive";
        std::string name{zip.substr(at + 30, name_size)};
        const auto data = zip.substr(at + 30 + name_size + extra, size);
        at += 30 + name_size + extra + size;
        const bool directory = name.ends_with('/');
        if (directory) name.pop_back();
        if (!Mods::SafeRelativePath(name)) return "unsafe name";
        const auto path = folder / fs::path{std::u8string{name.begin(), name.end()}};
        if (directory) fs::create_directories(path, ec);
        else if (!WriteFileAtomically(path, data)) return "cannot write a file";
        if (ec) return "cannot create a folder: " + ec.message();
        ++files;
    }
    return files && at + 4 <= zip.size() && Get32(zip, at) == 0x02014B50 ? std::string{} : "unexpected archive";
}

fs::path Beside(const fs::path& folder, const char* suffix) {
    auto path = folder;
    path += suffix;
    return path;
}
/// Moves what a choice replaced out of the way, under a name of its own.
bool KeepBackup(const fs::path& from, const fs::path& backups, const std::string& place, std::int64_t now) {
    std::error_code ec;
    const auto parent = backups / fs::path{place};
    fs::create_directories(parent, ec);
    auto target = parent / std::to_string(now);
    for (int n = 2; fs::exists(target, ec); ++n) target = parent / (std::to_string(now) + "-" + std::to_string(n));
    fs::rename(from, target, ec);
    return !ec;
}
std::int64_t NewestFile(const fs::path& folder) {
    std::int64_t newest = 0;
    std::error_code ec;
    for (fs::recursive_directory_iterator it{folder, ec}, end; !ec && it != end; it.increment(ec)) {
        std::error_code error;
        if (!it->is_regular_file(error)) continue;
        const auto time = it->last_write_time(error);
        if (error) continue;
        const auto unix_time = std::chrono::duration_cast<std::chrono::seconds>(
            (time - fs::file_time_type::clock::now() + std::chrono::system_clock::now()).time_since_epoch()).count();
        newest = std::max<std::int64_t>(newest, unix_time);
    }
    return newest;
}
} // namespace

Memory::Memory(fs::path file_) : file{std::move(file_)} {
    const auto bytes = ReadWholeFile(file);
    if (!bytes) return;
    std::string_view rest = *bytes;
    while (!rest.empty()) {
        const auto line = rest.substr(0, rest.find('\n'));
        rest.remove_prefix(std::min(rest.size(), line.size() + 1));
        // "<a|d> <sha256> <place>"
        if (line.size() < 68 || line[1] != ' ' || line[66] != ' ' || !IsDigest(line.substr(2, 64))) continue;
        if (line[0] != 'a' && line[0] != 'd') continue;
        lines.push_back({std::string{line.substr(67)}, std::string{line.substr(2, 64)},
                         line[0] == 'a' ? State::Agreed : State::Declined});
    }
}
Memory::State Memory::Find(std::string_view place, std::string_view content) const {
    for (auto it = lines.rbegin(); it != lines.rend(); ++it)
        if (it->place == place && it->content == content) return it->state;
    return State::Unknown;
}
bool Memory::Remember(const std::string& place, const std::string& content, State state) {
    auto next = lines;
    std::erase_if(next, [&](const Line& line) { return line.place == place && line.content == content; });
    next.push_back({place, content, state});
    if (next.size() > MaxRemembered) next.erase(next.begin(), next.begin() + static_cast<std::ptrdiff_t>(next.size() - MaxRemembered));
    std::string bytes;
    for (const auto& line : next)
        bytes += std::string{line.state == State::Agreed ? "a " : "d "} + line.content + " " + line.place + "\n";
    if (!WriteFileAtomically(file, bytes)) return false;
    lines = std::move(next);
    return true;
}

std::optional<Generation> Newest(Drive& drive) {
    auto all = Generations(drive);
    return all.empty() ? std::nullopt : std::optional{std::move(all.front())};
}

Comparison Check(const Unit& unit, Drive& drive, Memory& memory) {
    Comparison result;
    const auto newest = Newest(drive);
    if (!newest) return result;
    std::string error;
    const auto packed = Pack(unit.folder, unit.skip, error);
    result.console_save = error != "no_save"; // Unreadable is not absent.
    result.console_saved = result.console_save ? NewestFile(unit.folder) : 0;
    if (!packed.empty() && Digest(packed) == newest->content) {
        memory.Remember(unit.place, newest->content, Memory::State::Agreed);
        return result;
    }
    const auto known = memory.Find(unit.place, newest->content);
    // Known: the console only went further. Without a save here it is asked again, unless turned down.
    result.ask = known == Memory::State::Unknown || (known == Memory::State::Agreed && !result.console_save);
    result.drive = *newest;
    return result;
}

Copied Publish(const Unit& unit, Drive& drive, Memory& memory, std::int64_t now, std::string* why) {
    const auto fail = [&](std::string reason) {
        if (why) *why = std::move(reason);
        return Copied::Failed;
    };
    std::string error;
    const auto zip = Pack(unit.folder, unit.skip, error);
    if (error == "no_save") return Copied::NoSave;
    if (error == "save_limit" || zip.size() > MaxBytes) return Copied::TooLarge;
    if (!error.empty()) return fail("cannot read the save: " + error);
    const auto content = Digest(zip);
    if (content.empty()) return fail("no digest");
    try {
        auto generations = Generations(drive);
        if (!generations.empty() && generations.front().content == content) {
            memory.Remember(unit.place, content, Memory::State::Agreed);
            return Copied::Same;
        }
        // Past every number in use, whole or not: a name is never written twice.
        unsigned number = 0;
        for (const auto& name : drive.List())
            for (const auto extension : {".zip", ".info", ".zip.part", ".info.part"}) number = std::max(number, NumberOf(name, extension));
        ++number;
        const Generation next{number, content, zip.size(), now, unit.title};
        const auto info = Describe(next);
        for (const auto& [name, bytes] : {std::pair<std::string, std::string_view>{Name(number, ".zip"), zip},
                                          std::pair<std::string, std::string_view>{Name(number, ".info"), info}}) {
            const auto part = name + ".part";
            drive.Write(part, bytes);
            const auto back = drive.Read(part, bytes.size());
            if (!back || *back != bytes) {
                drive.Remove(part);
                return fail("what the drive kept is not what was written");
            }
            drive.Rename(part, name);
        }
        if (!memory.Remember(unit.place, content, Memory::State::Agreed)) return fail("cannot remember the copy");
        // Tidy: leftovers of a pulled drive, and old generations this console agreed with. One it
        // turned down, or does not know, may be the only copy of somebody's game.
        try {
            for (const auto& name : drive.List())
                if (name.starts_with("save-") && name.ends_with(".part")) drive.Remove(name);
            for (std::size_t i = KeptGenerations; i < generations.size(); ++i) {
                if (memory.Find(unit.place, generations[i].content) != Memory::State::Agreed) continue;
                drive.Remove(Name(generations[i].number, ".info")); // First: without it there is no generation.
                drive.Remove(Name(generations[i].number, ".zip"));
            }
        } catch (const DriveError&) {} // The new generation is already whole.
        return Copied::Written;
    } catch (const DriveError& e) {
        return fail(e.reason);
    }
}

std::string Adopt(const Unit& unit, const Generation& generation, Drive& drive, Memory& memory,
                  const fs::path& backups, std::int64_t now) {
    std::optional<std::string> zip;
    try {
        zip = drive.Read(Name(generation.number, ".zip"), generation.bytes);
    } catch (const DriveError& e) {
        return e.reason;
    }
    if (!zip || zip->size() != generation.bytes || Digest(*zip) != generation.content) return "the copy on the drive is damaged";
    const auto next = Beside(unit.folder, ".arara-new"), old = Beside(unit.folder, ".arara-old");
    std::error_code ec;
    Recover(unit, backups);
    fs::create_directories(unit.folder.parent_path(), ec);
    if (ec) return "cannot create the save's folder: " + ec.message();
    if (const auto space = fs::space(unit.folder.parent_path(), ec); !ec && space.available < zip->size() + (16u << 20))
        return "not enough space on the console";
    ec.clear();
    const auto discard = [&] { std::error_code ignored; fs::remove_all(next, ignored); };
    if (auto error = Unpack(*zip, next); !error.empty()) { discard(); return error; }
    // What was written is what was copied.
    std::string error;
    if (Digest(Pack(next, {}, error)) != generation.content) { discard(); return "the copy did not open whole"; }
    const bool had = fs::exists(unit.folder, ec);
    if (had) {
        fs::rename(unit.folder, old, ec);
        if (ec) { discard(); return "cannot set the save aside: " + ec.message(); }
    }
    fs::rename(next, unit.folder, ec);
    if (ec) {
        const auto reason = "cannot place the save: " + ec.message();
        std::error_code undo;
        if (had) fs::rename(old, unit.folder, undo);
        discard();
        return reason;
    }
    if (had) KeepBackup(old, backups, unit.place, now); // Otherwise it stays beside, for Recover.
    memory.Remember(unit.place, generation.content, Memory::State::Agreed);
    return {};
}

bool Decline(const Unit& unit, const Generation& generation, Memory& memory) {
    return memory.Remember(unit.place, generation.content, Memory::State::Declined);
}

void Recover(const Unit& unit, const fs::path& backups) {
    const auto next = Beside(unit.folder, ".arara-new"), old = Beside(unit.folder, ".arara-old");
    std::error_code ec;
    if (fs::exists(old, ec)) {
        // Both are whole: the old one goes back only when nothing took its place.
        if (!fs::exists(unit.folder, ec)) fs::rename(old, unit.folder, ec);
        else KeepBackup(old, backups, unit.place, std::chrono::duration_cast<std::chrono::seconds>(
                 std::chrono::system_clock::now().time_since_epoch()).count());
    }
    if (fs::exists(next, ec)) fs::remove_all(next, ec);
}

} // namespace Jadyx::DriveSaves
