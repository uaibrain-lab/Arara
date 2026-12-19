// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/storage/uwp_drive_saves.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <mutex>
#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.AccessCache.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.FileProperties.h>
#include <winrt/Windows.Storage.Search.h>
#include <fmt/format.h>
#include "common/fs/path_util.h"
#include "common/logging.h"
#include "core/file_sys/common_funcs.h"
#include "jadyx/library/game_library.h"
#include "jadyx/library/portal_library.h"
#include "jadyx/library/ps2_profile_storage.h"
#include "jadyx/library/x360_player.h"
#include "jadyx/pulse/pulse_sessions.h"
#include "jadyx/storage/atomic_file.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/uwp_rom_storage.h"
#include "jadyx/storage/utf8.h"

namespace Jadyx::DriveSaves {
namespace {
using namespace winrt::Windows::Storage;
using namespace winrt::Windows::Storage::Streams;
using winrt::Windows::Storage::AccessCache::StorageApplicationPermissions;

/// One comparison or copy at a time: a game never opens while its save is being read.
std::mutex working;

std::filesystem::path Root() { return Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir) / "drive-saves"; }
std::filesystem::path Backups() { return Root() / "replaced"; }
std::int64_t Now() {
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

/// "xbox360/<title>/<player>": each profile has saves of its own there.
constexpr std::string_view Xbox360 = "xbox360/";

/// A place's folder under the authorized folder of the game, through Windows' broker: the same access
/// the player gave when choosing the folder, which is for reading and writing.
class AuthorizedDrive final : public Drive {
public:
    AuthorizedDrive(StorageFolder root, const std::string& place) : root{std::move(root)} {
        steps = {L"Arara", L"saves"};
        for (std::size_t at = 0; at <= place.size();) {
            const auto slash = std::min(place.find('/', at), place.size());
            steps.emplace_back(winrt::to_hstring(place.substr(at, slash - at)));
            at = slash + 1;
        }
        // Every profile shares these engines' saves today. An Xbox 360 place ends in its own player.
        if (!place.starts_with(Xbox360)) steps.emplace_back(L"todos");
    }
    std::vector<std::string> List() override {
        return Guard([&] {
            std::vector<std::string> names;
            if (Open(false))
                for (const auto& file : folder.GetFilesAsync().get()) names.push_back(winrt::to_string(file.Name()));
            return names;
        });
    }
    std::optional<std::string> Read(const std::string& name, std::uint64_t limit) override {
        return Guard([&]() -> std::optional<std::string> {
            if (!Open(false)) return std::nullopt;
            const auto item = folder.TryGetItemAsync(winrt::to_hstring(name)).get();
            const auto file = item ? item.try_as<StorageFile>() : nullptr;
            if (!file) return std::nullopt;
            const auto stream = file.OpenReadAsync().get();
            if (stream.Size() > limit) return std::nullopt;
            std::string bytes(static_cast<std::size_t>(stream.Size()), '\0');
            for (std::size_t done = 0; done < bytes.size();) {
                const auto count = static_cast<std::uint32_t>(std::min<std::size_t>(bytes.size() - done, Chunk));
                Buffer buffer{count};
                const auto read = stream.ReadAsync(buffer, count, InputStreamOptions::None).get();
                if (read.Length() == 0) return std::nullopt;
                std::copy_n(reinterpret_cast<const char*>(read.data()), read.Length(), bytes.data() + done);
                done += read.Length();
            }
            return bytes;
        });
    }
    void Write(const std::string& name, std::string_view bytes) override {
        Guard([&] {
            Open(true);
            const auto file = folder.CreateFileAsync(winrt::to_hstring(name), CreationCollisionOption::ReplaceExisting).get();
            const auto stream = file.OpenAsync(FileAccessMode::ReadWrite).get();
            for (std::size_t done = 0; done < bytes.size();) {
                const auto count = static_cast<std::uint32_t>(std::min<std::size_t>(bytes.size() - done, Chunk));
                Buffer buffer{count};
                std::copy_n(bytes.data() + done, count, reinterpret_cast<char*>(buffer.data()));
                buffer.Length(count);
                const auto written = stream.WriteAsync(buffer).get();
                if (written != count) throw DriveError{"short write"};
                done += written;
            }
            if (!stream.FlushAsync().get()) throw DriveError{"the drive did not take the file"};
            stream.Close();
            return 0;
        });
    }
    void Rename(const std::string& from, const std::string& to) override {
        Guard([&] {
            Open(true);
            folder.GetFileAsync(winrt::to_hstring(from)).get()
                .RenameAsync(winrt::to_hstring(to), NameCollisionOption::FailIfExists).get();
            return 0;
        });
    }
    void Remove(const std::string& name) override {
        Guard([&] {
            if (!Open(false)) return 0;
            if (const auto item = folder.TryGetItemAsync(winrt::to_hstring(name)).get())
                item.DeleteAsync(StorageDeleteOption::PermanentDelete).get();
            return 0;
        });
    }

    /// The saves of another player, when they are the only ones of this game on the drive: what a drive
    /// brings to a console whose profile has another name.
    static std::string OnlyOther(StorageFolder root, const std::string& place) {
        AuthorizedDrive all{std::move(root), place.substr(0, place.rfind('/'))};
        return all.Guard([&]() -> std::string {
            if (!all.Open(false)) return {};
            const auto players = all.folder.GetFoldersAsync().get();
            return players.Size() == 1 ? winrt::to_string(players.GetAt(0).Name()) : std::string{};
        });
    }

private:
    static constexpr std::size_t Chunk = 1u << 20;
    /// False when the folder is not there and `create` was not asked.
    bool Open(bool create) {
        if (folder) return true;
        auto next = root;
        for (const auto& step : steps) {
            if (create) {
                next = next.CreateFolderAsync(step, CreationCollisionOption::OpenIfExists).get();
                continue;
            }
            const auto item = next.TryGetItemAsync(step).get();
            const auto found = item ? item.try_as<StorageFolder>() : nullptr;
            if (!found) {
                next.GetFoldersAsync().get(); // Tells a missing folder from a drive that is gone.
                return false;
            }
            next = found;
        }
        folder = next;
        return true;
    }
    template <class Work>
    auto Guard(const Work& work) -> decltype(work()) {
        try {
            return work();
        } catch (const winrt::hresult_error& e) {
            throw DriveError{winrt::to_string(e.message())};
        }
    }

    StorageFolder root;
    StorageFolder folder{nullptr};
    std::vector<winrt::hstring> steps;
};

/// The save of a game that runs from a drive; nullopt for any other, or one without saves of its own.
std::optional<Unit> UnitOf(const Launch& launch) {
    if (!IsStoragePath(launch.path)) return std::nullopt;
    std::optional<Unit> unit;
    switch (ClassifyMediaPath(launch.path)) {
    case MediaKind::PS2Disc:
        unit = Unit{"ps2/memory-cards", Ps2GlobalSettingsPath().parent_path() / L"memcards", "PlayStation 2", ".arara-backups"};
        break;
    case MediaKind::ClassicRom: {
        // Every battery save of that console in one folder, as the PS2's memory cards.
        const auto* info = Classic::ForMediaPath(launch.path);
        if (!info) return std::nullopt;
        const std::string id{info->id};
        unit = Unit{"classic/" + id, std::filesystem::path{ApplicationData::Current().LocalFolder().Path().c_str()} / L"classic" / L"saves" /
                        std::filesystem::path{std::u8string{id.begin(), id.end()}},
                    Utf16ToUtf8(std::wstring{info->name})};
        break;
    }
    case MediaKind::NativePortExecutable:
        unit = Unit{"gow3", std::filesystem::path{ApplicationData::Current().LocalFolder().Path().c_str()} / L"gow3" / L"user" / L"savedata",
                    "God of War III Remastered"};
        break;
    case MediaKind::SwitchPackage: {
        if (!launch.program) return std::nullopt; // Homebrew keeps no save of this kind.
        const auto application = FileSys::GetBaseTitleID(launch.program);
        auto folder = GameSavePath(application);
        if (folder.empty()) return std::nullopt;
        unit = Unit{fmt::format("switch/{:016X}", application), std::move(folder), launch.title};
        break;
    }
    case MediaKind::Xbox360Disc:
    case MediaKind::Xbox360Executable:
    case MediaKind::Xbox360Package: {
        const auto file = ResolveDirectExternalGame(launch.path);
        const auto title = file.empty() ? std::nullopt : X360::ReadTitle(file);
        if (!title) return std::nullopt;
        const auto player = X360::CurrentPlayer();
        unit = Unit{std::string{Xbox360} + X360::TitleHex(title->id) + "/" + player.gamertag,
                    X360::Store().SaveFolder(player.id, title->id), launch.title};
        break;
    }
    default:
        return std::nullopt;
    }
    Recover(*unit, Backups());
    return unit;
}

/// nullptr when the drive is not plugged in or the folder is no longer authorized.
std::unique_ptr<Drive> DriveOf(const Launch& launch, const Unit& unit) {
    const auto parsed = ParseStoragePath(launch.path);
    if (!parsed || !IsGameToken(parsed->token)) return nullptr;
    try {
        const auto chosen = StorageApplicationPermissions::FutureAccessList().GetFolderAsync(winrt::to_hstring(parsed->token)).get();
        if (unit.place.empty()) return std::make_unique<AuthorizedDrive>(chosen, unit.place); // Only whether it is there.
        std::error_code ec;
        const bool first_time = unit.place.starts_with(Xbox360) && !std::filesystem::exists(unit.folder, ec);
        // Another console may have been given a folder inside this one: its saves are beside the game
        // there. The one highest up wins, and a drive with none gets them in the folder chosen here.
        std::vector<StorageFolder> roots{chosen};
        for (std::size_t at = 0; at < parsed->relative.size() && roots.size() < 6;) {
            const auto slash = parsed->relative.find('/', at);
            if (slash == std::string::npos) break;
            roots.push_back(roots.back().GetFolderAsync(winrt::to_hstring(parsed->relative.substr(at, slash - at))).get());
            at = slash + 1;
        }
        for (const auto& root : roots) {
            const auto item = root.TryGetItemAsync(L"Arara").get();
            if (!item || !item.IsOfType(StorageItemTypes::Folder)) continue;
            auto place = unit.place;
            if (!AuthorizedDrive{root, place}.List().empty()) return std::make_unique<AuthorizedDrive>(root, place);
            if (!first_time) continue;
            if (const auto other = AuthorizedDrive::OnlyOther(root, place); !other.empty()) {
                place.replace(place.rfind('/') + 1, std::string::npos, other);
                return std::make_unique<AuthorizedDrive>(root, place);
            }
        }
        return std::make_unique<AuthorizedDrive>(chosen, unit.place);
    } catch (const winrt::hresult_error&) {
        return nullptr;
    } catch (const DriveError&) {
        return nullptr; // Gone while it was being read.
    }
}

/// The saves under `folder`/Arara/saves: "gow3", "ps2/memory-cards", one a game for the other two.
unsigned CountIn(const StorageFolder& folder) {
    const auto inside = [](const StorageFolder& from, const wchar_t* name) {
        const auto item = from.TryGetItemAsync(name).get();
        return item ? item.try_as<StorageFolder>() : StorageFolder{nullptr};
    };
    const auto arara = inside(folder, L"Arara");
    const auto saves = arara ? inside(arara, L"saves") : nullptr;
    if (!saves) return 0;
    unsigned count = inside(saves, L"gow3") ? 1 : 0;
    for (const auto* engine : {L"ps2", L"switch", L"xbox360"})
        if (const auto of = inside(saves, engine)) count += of.GetFoldersAsync().get().Size();
    return count;
}

constexpr std::size_t MaxOwed = 32;
std::mutex owed_mutex;
std::filesystem::path OwedFile() { return Root() / "owed"; }
/// One launch a line: "<program hex>\t<path>\t<title>".
std::vector<Launch> ReadOwed() {
    std::vector<Launch> owed;
    const auto bytes = ReadWholeFile(OwedFile());
    std::string_view rest = bytes ? std::string_view{*bytes} : std::string_view{};
    while (!rest.empty() && owed.size() < MaxOwed) {
        const auto line = rest.substr(0, rest.find('\n'));
        rest.remove_prefix(std::min(rest.size(), line.size() + 1));
        const auto first = line.find('\t'), second = first == std::string_view::npos ? first : line.find('\t', first + 1);
        if (second == std::string_view::npos) continue;
        Launch launch{std::string{line.substr(first + 1, second - first - 1)}, 0, std::string{line.substr(second + 1)}};
        const auto [end, error] = std::from_chars(line.data(), line.data() + first, launch.program, 16);
        if (error == std::errc{} && end == line.data() + first && ParseStoragePath(launch.path)) owed.push_back(std::move(launch));
    }
    return owed;
}
void WriteOwed(const std::vector<Launch>& owed) {
    std::string bytes;
    for (const auto& launch : owed) bytes += fmt::format("{:x}\t{}\t{}\n", launch.program, launch.path, launch.title);
    if (!WriteFileAtomically(OwedFile(), bytes)) LOG_WARNING(Frontend, "Drive saves: cannot write what is owed");
}
} // namespace

void Owe(const Launch& launch) {
    if (!IsStoragePath(launch.path)) return;
    auto kept = launch;
    for (auto& c : kept.title)
        if (static_cast<unsigned char>(c) < 0x20) c = ' ';
    std::lock_guard lock{owed_mutex};
    auto owed = ReadOwed();
    std::erase_if(owed, [&](const Launch& other) { return other.path == launch.path; });
    owed.insert(owed.begin(), std::move(kept));
    if (owed.size() > MaxOwed) owed.resize(MaxOwed);
    WriteOwed(owed);
}

unsigned CountOn(const std::string& token) {
    std::lock_guard wait{working};
    try {
        const auto root = StorageApplicationPermissions::FutureAccessList().GetFolderAsync(winrt::to_hstring(token)).get();
        auto count = CountIn(root);
        // And in the folders another console may have been given instead of the whole drive.
        const auto folders = root.GetFoldersAsync().get();
        for (unsigned i = 0; i < folders.Size() && i < 64; ++i)
            if (folders.GetAt(i).Name() != L"Arara") count += CountIn(folders.GetAt(i));
        return count;
    } catch (const winrt::hresult_error& e) {
        LOG_WARNING(Frontend, "Drive saves: not counted: {}", winrt::to_string(e.message()));
        return 0;
    }
}

bool AnythingOwed() {
    std::lock_guard lock{owed_mutex};
    return !ReadOwed().empty();
}

bool BeforeLaunch(const Launch& launch, Question& question) {
    std::lock_guard wait{working};
    try {
        if (const auto unit = UnitOf(launch)) {
            if (const auto drive = DriveOf(launch, *unit)) {
                Memory memory{Root() / "known"};
                question.comparison = Check(*unit, *drive, memory);
                if (question.comparison.ask) {
                    question.open = true;
                    question.title = Utf8ToUtf16(unit->title);
                    question.pulse = PulseSessions::Find(launch.path).has_value();
                    question.shared = unit->place.starts_with("ps2/");
                    question.choice = question.comparison.console_save ? 1 : 0;
                    return true;
                }
            }
        }
    } catch (const DriveError& e) {
        LOG_WARNING(Frontend, "Drive saves: not compared: {}", e.reason);
    } catch (const std::exception& e) {
        LOG_WARNING(Frontend, "Drive saves: not compared: {}", e.what());
    } catch (const winrt::hresult_error& e) {
        LOG_WARNING(Frontend, "Drive saves: not compared: {}", winrt::to_string(e.message()));
    }
    Owe(launch);
    return false;
}

bool Choose(const Launch& launch, const Question& question) {
    std::lock_guard wait{working};
    try {
        const auto unit = UnitOf(launch);
        if (!unit) return false;
        Memory memory{Root() / "known"};
        if (question.choice == 0) {
            const auto drive = DriveOf(launch, *unit);
            const auto error = drive ? Adopt(*unit, question.comparison.drive, *drive, memory, Backups(), Now()) : std::string{"no drive"};
            if (!error.empty()) {
                LOG_WARNING(Frontend, "Drive saves: {} not brought over: {}", unit->place, error);
                return false;
            }
            // It may come from another console's account, which Xenia would not list.
            if (unit->place.starts_with(Xbox360) && !X360::OwnSaves(unit->folder, X360::CurrentPlayer().id))
                LOG_WARNING(Frontend, "Drive saves: {} was not made this player's", unit->place);
            // Resumed, it would write the replaced save's progress over this one. The question said so.
            if (question.pulse && !PulseSessions::Discard(launch.path))
                LOG_WARNING(Frontend, "Drive saves: the Pulse session of {} was not discarded", unit->place);
            LOG_INFO(Frontend, "Drive saves: {} goes on from generation {}", unit->place, question.comparison.drive.number);
        } else if (!Decline(*unit, question.comparison.drive, memory)) {
            LOG_WARNING(Frontend, "Drive saves: {} will be asked again", unit->place);
        }
        Owe(launch);
        return true;
    } catch (const std::exception& e) {
        LOG_WARNING(Frontend, "Drive saves: choice failed: {}", e.what());
    } catch (const winrt::hresult_error& e) {
        LOG_WARNING(Frontend, "Drive saves: choice failed: {}", winrt::to_string(e.message()));
    }
    return false;
}

Report CopyOwed() {
    std::lock_guard wait{working};
    Report report;
    std::vector<Launch> owed;
    {
        std::lock_guard lock{owed_mutex};
        owed = ReadOwed();
    }
    for (const auto& launch : owed) {
        bool settled = false;
        try {
            // Its title is read from the game itself: without the drive there is nothing to settle yet.
            if (IsXbox360Media(ClassifyMediaPath(launch.path)) && !DriveOf(launch, {})) {
                ++report.missing;
                continue;
            }
            const auto unit = UnitOf(launch);
            const auto drive = unit ? DriveOf(launch, *unit) : nullptr;
            if (!unit) settled = true;
            else if (!drive) ++report.missing;
            else {
                Memory memory{Root() / "known"};
                std::string why;
                const auto result = Publish(*unit, *drive, memory, Now(), &why);
                settled = result != Copied::Failed;
                if (result == Copied::Written) ++report.copied;
                if (result == Copied::Failed || result == Copied::TooLarge) ++report.failed;
                LOG_INFO(Frontend, "Drive saves: {} copy result {} {}", unit->place, static_cast<int>(result), why);
            }
        } catch (const std::exception& e) {
            ++report.failed;
            LOG_WARNING(Frontend, "Drive saves: copy failed: {}", e.what());
        } catch (const winrt::hresult_error& e) {
            ++report.failed;
            LOG_WARNING(Frontend, "Drive saves: copy failed: {}", winrt::to_string(e.message()));
        }
        if (!settled) continue;
        std::lock_guard lock{owed_mutex};
        auto left = ReadOwed();
        std::erase_if(left, [&](const Launch& other) { return other.path == launch.path; });
        WriteOwed(left);
    }
    return report;
}

} // namespace Jadyx::DriveSaves
