// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/portal_library.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <fmt/format.h>
#include "common/fs/path_util.h"
#include "common/logging.h"
#include "common/settings.h"
#include "core/file_sys/common_funcs.h"
#include "core/hle/service/acc/profile_manager.h"
#include "jadyx/content/content_actions.h"
#include "jadyx/content/content_service.h"
#include "jadyx/library/foreign_game_files.h"
#include "jadyx/library/library_overrides.h"
#include "jadyx/classic/classic_achievements.h"
#include "jadyx/classic/classic_saves.h"
#include "jadyx/classic/classic_cheats.h"
#include "jadyx/classic/classic_states.h"
#include "jadyx/mods/mod_archive.h"
#include <winrt/Windows.Storage.h>
#include "jadyx/library/save_transfer.h"
#include "jadyx/library/uwp_library_metadata.h"
#include "jadyx/library/x360_player.h"
#include "jadyx/storage/uwp_rom_storage.h"
#include "jadyx/storage/storage_location.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/utf8.h"

#include <objbase.h>

namespace Jadyx {

std::filesystem::path GameSavePath(std::uint64_t application) {
    // Reading the profiles makes the default user when there is none, as a game's boot would:
    // one at a time, so two portal jobs never make two.
    static std::mutex profiles_mutex;
    std::lock_guard lock{profiles_mutex};
    Service::Account::ProfileManager profiles;
    const auto index = static_cast<std::size_t>(std::clamp<int>(
        Settings::values.current_user.GetValue(), 0, static_cast<int>(Service::Account::MAX_USERS) - 1));
    const auto user = profiles.GetUser(index);
    if (!user) return {};
    // SaveDataFactory::GetFullPath: the newer account layout when it exists, else the older one.
    const auto saves = Common::FS::GetEdenPath(Common::FS::EdenPath::SaveDir) / "user" / "save";
    const auto future = saves / "account" / user->RawString() / fmt::format("{:016X}", application & ~0xFFull) / "0";
    std::error_code ec;
    if (std::filesystem::is_directory(future, ec)) return future;
    const auto id = user->AsU128();
    return saves / "0000000000000000" / fmt::format("{:016X}{:016X}", id[1], id[0]) /
           fmt::format("{:016X}", application);
}

namespace {
std::string ExportSave(std::uint64_t application, std::string& zip) {
    const auto folder = GameSavePath(application);
    if (folder.empty()) return "profile";
    const auto error = ExportSaveFolder(folder, zip);
    if (!error.empty() && error != "no_save")
        LOG_WARNING(Frontend, "Portal save {:016X}: export failed: {}", application, error);
    return error;
}

std::string ImportSave(const std::filesystem::path& archive, std::uint64_t application, std::stop_token stop,
                       const Mods::ArchiveProgress& progress) {
    const auto target = GameSavePath(application);
    if (target.empty()) return "profile";
    const auto backups = Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir) / "mods" / "save-backups";
    std::string log;
    const auto error = ImportSaveArchive(archive, application, target, backups, stop, progress, &log);
    if (error.empty()) LOG_INFO(Frontend, "Portal save {:016X}: loaded, {}", application, log);
    else LOG_WARNING(Frontend, "Portal save {:016X}: not loaded: {} ({})", application, error, log);
    return error;
}

/// Where the GoW III engine keeps what the player saved (native_gow3.h).
std::filesystem::path Gow3User(const std::filesystem::path& root) { return root.parent_path() / L"gow3" / L"user"; }

/// The artwork a dump carries for the console's own menu.
std::optional<std::string> DumpIcon(const std::filesystem::path& eboot) {
    std::ifstream in{eboot.parent_path() / L"sce_sys" / L"icon0.png", std::ios::binary};
    std::string bytes(4u << 20, '\0');
    in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    bytes.resize(static_cast<std::size_t>(in.gcount()));
    if (!bytes.starts_with("\x89PNG") || bytes.size() == 4u << 20) return std::nullopt;
    return bytes;
}

} // namespace

/// The portal answers on threads of its own: what asks Windows for a folder there needs this first.
struct PortalApartment {
    const HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ~PortalApartment() { if (SUCCEEDED(result)) CoUninitialize(); }
};

std::uint64_t ContentTagApplication(const std::string& tag) {
    const auto colon = tag.find(':');
    const auto kind = tag.substr(0, colon);
    std::uint64_t application{};
    if (colon == std::string::npos || (kind != "update" && kind != "dlc" && kind != "save" && kind != "x360" && kind != "x360save") ||
        std::from_chars(tag.data() + colon + 1, tag.data() + tag.size(), application, 16).ec != std::errc{})
        return 0;
    return application;
}

PortalLibrarySource::PortalLibrarySource(std::filesystem::path root_, std::filesystem::path cache_directory)
    : root{std::move(root_)}, cache{std::move(cache_directory)} {}

void PortalLibrarySource::Publish(const std::vector<LibraryEntry>& entries, std::uint32_t language_) {
    std::vector<Game> previous;
    {
        std::lock_guard lock{mutex};
        previous = games;
    }
    std::vector<Game> next;
    const auto listed = [&](std::uint64_t application) {
        return std::any_of(next.begin(), next.end(), [&](const auto& g) { return g.info.program_id == application; });
    };
    for (const auto& entry : entries) {
        if (entry.launch_path.empty() || IsForeignMedia(ClassifyMediaPath(entry.launch_path))) continue;
        if (!entry.title_loaded) {
            // A rescan reads metadata again; keep showing what was known of a dump still present
            // rather than emptying the page until the fill reaches it.
            const auto known = std::find_if(previous.begin(), previous.end(),
                [&](const auto& g) { return g.launch_path == entry.launch_path; });
            if (known != previous.end() && !listed(known->info.program_id)) next.push_back(*known);
            continue;
        }
        if (!entry.program_id) continue;
        const auto application = FileSys::GetBaseTitleID(entry.program_id);
        // One card per game: a second dump of the same title adds nothing to manage.
        if (listed(application)) continue;
        auto files = FindGameFiles(entries, application);
        const bool removable = !files.external;
        next.push_back({.info = {.program_id = application, .name = Utf16ToUtf8(entry.name),
                                 .developer = Utf16ToUtf8(entry.developer),
                                 .version = Utf16ToUtf8(entry.display_version), .removable = removable},
                        .launch_path = entry.launch_path, .relative_path = entry.relative_path,
                        .files = std::move(files)});
    }
    // PS2 discs, God of War III, Xbox 360 and classic games have no Switch title ID. Keep one portal
    // card per actual launch path, using a portal-only ID in a separate range; never pass that ID to Eden.
    for (const auto& entry : entries) {
        const auto media = ClassifyMediaPath(entry.launch_path);
        const bool native = media == MediaKind::NativePortExecutable, x360 = IsXbox360Media(media);
        const auto* classic = entry.platform == GamePlatform::Classic ? Classic::ForMediaPath(entry.launch_path) : nullptr;
        if (entry.launch_path.empty() || (media != MediaKind::PS2Disc && !native && !x360 && !classic)) continue;
        if (std::any_of(next.begin(), next.end(), [&](const auto& g) {
                return (g.info.ps2 || g.info.native || g.info.x360 || g.info.classic) && g.launch_path == entry.launch_path;
            })) continue;
        std::uint64_t hash = 14695981039346656037ull;
        for (unsigned char byte : entry.launch_path) { hash ^= byte; hash *= 1099511628211ull; }
        constexpr std::uint64_t prefix = 0xff00000000000000ull, mask = 0x00ffffffffffffffull;
        auto id = prefix | (hash & mask);
        while (listed(id)) id = prefix | ((id + 1) & mask);
        const auto known = std::find_if(previous.begin(), previous.end(), [&](const auto& g) {
            return g.info.ps2 && g.launch_path == entry.launch_path;
        });
        // A classic game is removable when it is one file (a cartridge, a PBP or a CHD), or a CUE and its
        // tracks in a folder of their own (as the Portal sends them), in the internal games.
        const bool removable = !IsStoragePath(entry.launch_path) && (!x360 || X360::WholeGameFile(root / entry.relative_path)) &&
                               (!classic || ClassicSingleFile(entry.launch_path) ||
                                (entry.relative_path.is_relative() && ClassicDiscFolder(root, entry.relative_path)));
        const bool cover_ready = !entry.icon.empty() || (known != previous.end() && known->ps2_cover_ready);
        next.push_back({.info = {.program_id = id, .name = Utf16ToUtf8(LibraryDisplayTitle(entry)),
                                 .developer = native ? Utf16ToUtf8(entry.developer) : x360 ? "Xbox 360"
                                            : classic ? Utf16ToUtf8(classic->name) : "PlayStation 2", .version = {},
                                 .removable = removable, .ps2 = !native && !x360 && !classic, .native = native, .x360 = x360,
                                 .classic = classic != nullptr, .system = classic ? Utf16ToUtf8(classic->short_name) : std::string{}},
                        .launch_path = entry.launch_path, .relative_path = entry.relative_path, .files = {},
                        .x360_title = x360 ? X360::ParseTitleHex(entry.disc_serial).value_or(0) : 0, .ps2_cover_ready = cover_ready});
    }
    std::lock_guard lock{mutex};
    if (next == games && language_ == language) return;
    games = std::move(next);
    language = language_;
    ++revision;
}

namespace {
std::filesystem::path ClassicFolder() {
    return std::filesystem::path{winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path().c_str()} / L"classic";
}
Classic::GameSaves ClassicGameSaves(const Classic::SystemInfo& info, const std::string& launch_path) {
    const auto root = ClassicFolder();
    return Classic::FindSaves(root, info, launch_path, Classic::GameFolder(root, info.id, Classic::SaveStem(launch_path)));
}
/// The game's saves and states in one zip: saves/ and states/.
std::string ExportClassicSaves(const Classic::GameSaves& saves, std::string& zip) {
    namespace fs = std::filesystem;
    if (saves.battery.empty() && saves.states.empty()) return "no_save";
    const auto stage = ClassicFolder() / L"portal-export";
    std::error_code ec;
    fs::remove_all(stage, ec);
    std::string error;
    try {
        const auto copy = [&](const std::vector<Classic::SaveFile>& files, const char* under) {
            for (const auto& file : files) {
                const auto target = stage / under / fs::path{std::u8string{file.name.begin(), file.name.end()}};
                fs::create_directories(target.parent_path());
                fs::copy_file(file.path, target, fs::copy_options::overwrite_existing);
            }
        };
        copy(saves.battery, "saves");
        copy(saves.states, "states");
        error = ExportSaveFolder(stage, zip);
    } catch (...) { error = "disk"; }
    fs::remove_all(stage, ec);
    return error;
}
/// Puts `from`'s files under `to`, each replaced one kept once as .old.
bool PlaceSaves(const std::filesystem::path& from, const std::filesystem::path& to) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_directory(from, ec)) return true;
    for (fs::recursive_directory_iterator it{from, ec}, end; !ec && it != end; it.increment(ec)) {
        std::error_code type_ec;
        if (!it->is_regular_file(type_ec)) continue;
        const auto target = to / it->path().lexically_relative(from);
        fs::create_directories(target.parent_path(), type_ec);
        if (fs::is_regular_file(target, type_ec)) {
            auto old = target; old += L".old";
            fs::remove(old, type_ec);
            fs::rename(target, old, type_ec);
            if (type_ec) return false;
        }
        fs::copy_file(it->path(), target, fs::copy_options::overwrite_existing, type_ec);
        if (type_ec) return false;
    }
    return !ec;
}
/// A zip like the one exported: saves/ go to the console's save folder, states/ to the game's. A zip
/// of a shared console without those folders is taken as its save folder as it is.
std::string ImportClassicZip(const Classic::SystemInfo& info, const std::string& launch_path, const std::string& bytes) {
    namespace fs = std::filesystem;
    const auto root = ClassicFolder();
    const auto stage = root / L"portal-import";
    std::error_code ec;
    fs::remove_all(stage, ec);
    const auto zip = stage / L"saves.zip";
    if (!WriteFileAtomically(zip, bytes)) return "disk";
    std::string error;
    {
        std::vector<std::unique_ptr<Mods::ArchiveSource>> volumes;
        if (auto source = Mods::OpenFileSource(zip)) volumes.push_back(std::move(source));
        const auto listing = Mods::ListArchive(volumes);
        if (volumes.empty() || listing.error != Mods::ArchiveError::None || listing.items.empty()) error = "save_name";
        else {
            const bool laid_out = std::any_of(listing.items.begin(), listing.items.end(), [](const Mods::ArchiveItem& item) {
                return item.path.starts_with("saves/") || item.path.starts_with("states/");
            });
            if (!laid_out && !Classic::SharedSaves(info.system)) error = "save_name";
            std::vector<Mods::LayoutFile> files;
            for (const auto& item : listing.items) {
                if (item.path.find("..") != std::string::npos) continue;
                if (laid_out && !item.path.starts_with("saves/") && !item.path.starts_with("states/")) continue;
                files.push_back({item.path, laid_out ? item.path : "saves/" + item.path});
            }
            if (error.empty() && files.empty()) error = "save_name";
            if (error.empty() && Mods::ExtractArchive(volumes, files, stage / L"files", 512ull << 20) != Mods::ArchiveError::None)
                error = "save_name";
        }
    }
    if (error.empty()) {
        const auto saves = root / L"saves" / fs::path{std::u8string{info.id.begin(), info.id.end()}};
        const auto states = Classic::GameFolder(root, info.id, Classic::SaveStem(launch_path));
        if (!PlaceSaves(stage / L"files" / L"saves", saves) || !PlaceSaves(stage / L"files" / L"states", states)) error = "disk";
    }
    fs::remove_all(stage, ec);
    return error;
}
} // namespace

PortalLibrary PortalLibrarySource::View() {
    return {
        .games = [this] {
            std::lock_guard lock{mutex};
            std::vector<PortalGame> list;
            list.reserve(games.size());
            for (const auto& game : games) list.push_back(game.info);
            return std::pair{revision, std::move(list)};
        },
        .cover = [this](std::uint64_t application) { return Cover(application); },
        .contents = [this](std::uint64_t application) {
            const auto game = Find(application);
            if (!game || game->info.ps2 || game->info.native || game->info.classic) return std::vector<PortalContent>{};
            if (game->info.x360) {
                const PortalApartment apartment;
                std::vector<PortalContent> list;
                if (const auto title = Xbox360Title(*game))
                    for (const auto& item : X360::Store().List(title->id, X360::ContentLanguage())) {
                        const bool update = item.package.kind == X360::Kind::Update;
                        const auto number = update ? X360::UpdateNumber(item.package.title) : 0;
                        list.push_back({.id = item.id, .kind = update ? "update" : "dlc", .name = item.package.name,
                                        .version = number ? std::to_string(number) : "", .title = title->id,
                                        .bytes = item.package.bytes, .enabled = true, .internal = true});
                    }
                return list;
            }
            Content::Catalog catalog;
            if (Content::DefaultStore().Load(catalog) != Content::Error::None) throw std::runtime_error{"catalog"};
            std::vector<PortalContent> list;
            for (const auto& r : catalog.revisions) {
                if (r.application != application) continue;
                list.push_back({.id = r.id, .kind = r.kind == Content::Kind::Update ? "update" : "dlc",
                                .name = r.name, .version = r.display_version, .title = r.title,
                                .bytes = r.bytes, .enabled = r.enabled, .internal = r.internal,
                                .developer = r.internal && r.developer});
            }
            return list;
        },
        .progress = [this] { return std::pair{installed.load() >> 20, install_total.load() >> 20}; },
        .save_export = [this](std::uint64_t application, std::string& zip) -> std::string {
            const auto game = Find(application);
            if (game && game->info.classic) {
                const auto* info = Classic::ForMediaPath(game->launch_path);
                return info ? ExportClassicSaves(ClassicGameSaves(*info, game->launch_path), zip) : "game";
            }
            if (!game || game->info.ps2 || game->info.native) return "game";
            if (game->info.x360) {
                const PortalApartment apartment;
                const auto title = Xbox360Title(*game);
                return title ? ExportSaveFolder(X360::Store().SaveFolder(X360::CurrentPlayer().id, title->id), zip) : "x360_title";
            }
            return ExportSave(application, zip);
        },
        .native_saves = [this](std::uint64_t application) {
            std::vector<PortalSave> list;
            const auto game = Find(application);
            if (!game || !game->info.native) return list;
            for (auto& save : ListGow3Saves(Gow3User(root)))
                list.push_back({.id = std::move(save.id), .title = std::move(save.title), .subtitle = std::move(save.subtitle),
                                .detail = std::move(save.detail), .modified = save.modified, .bytes = save.bytes});
            return list;
        },
        .rename = [this](std::uint64_t application, const std::string& name) -> std::string {
            const auto game = Find(application);
            if (!game) return "game";
            if (!name.empty() && Overrides::CleanName(name).empty()) return "name";
            const auto folder = Overrides::Folder(Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir));
            if (!Overrides::SetName(folder, game->launch_path, name)) return "disk";
            ++Overrides::Changes;
            return {};
        },
        .set_cover = [this](std::uint64_t application, const std::string& bytes) -> std::string {
            const auto game = Find(application);
            if (!game) return "game";
            if (!bytes.empty() && !Overrides::IsCoverPicture(bytes)) return "picture";
            const auto folder = Overrides::Folder(Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir));
            if (!Overrides::SetCover(folder, game->launch_path, bytes)) return "disk";
            ++Overrides::Changes;
            return {};
        },
        .classic_saves = [this](std::uint64_t application) {
            PortalClassicSaves result;
            const auto game = Find(application);
            const auto* info = game && game->info.classic ? Classic::ForMediaPath(game->launch_path) : nullptr;
            if (!info) return result;
            const auto saves = ClassicGameSaves(*info, game->launch_path);
            result.shared = saves.shared;
            for (const auto& file : saves.battery)
                result.files.push_back({.id = file.name, .title = file.name, .modified = file.modified, .bytes = file.bytes});
            for (const auto& file : saves.states)
                if (file.name.ends_with(".bin")) { ++result.states; result.state_bytes += file.bytes; }
            const auto root = ClassicFolder();
            if (const auto text = ReadWholeFile(Classic::GameFolder(root, info->id, Classic::SaveStem(game->launch_path)) / L"cheats.cht"))
                result.cheats = static_cast<unsigned>(Classic::ParseCheats(*text).size());
            // Its RetroAchievements as the game last showed them (classic_achievements.h).
            if (const auto text = ReadWholeFile(Classic::GameFolder(root, info->id, Classic::SaveStem(game->launch_path)) / L"achievements.txt")) {
                auto [title, rows] = Classic::Achievements::ParseList(*text);
                result.achievements_title = std::move(title);
                for (auto& row : rows)
                    result.achievements.push_back({std::move(row.title), std::move(row.description), std::move(row.progress), row.points, row.unlocked});
            }
            return result;
        },
        .classic_save_put = [this](std::uint64_t application, const std::string& name, const std::string& bytes) -> std::string {
            namespace fs = std::filesystem;
            const auto game = Find(application);
            const auto* info = game && game->info.classic ? Classic::ForMediaPath(game->launch_path) : nullptr;
            if (!info) return "game";
            if (bytes.size() > 4 && bytes.starts_with("PK\x03\x04")) return ImportClassicZip(*info, game->launch_path, bytes);
            // A .cht: the game's cheat codes, all off until the game's menu turns them on.
            if (std::string lower = name; std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); }),
                lower.ends_with(".cht")) {
                auto cheats = Classic::ParseCheats(bytes);
                if (cheats.empty() || bytes.size() > (1u << 20)) return "cheats";
                for (auto& cheat : cheats) cheat.enabled = false;
                const auto folder = Classic::GameFolder(ClassicFolder(), info->id, Classic::SaveStem(game->launch_path));
                return WriteFileAtomically(folder / L"cheats.cht", Classic::SerializeCheats(cheats)) ? std::string{} : "disk";
            }
            if (Classic::SharedSaves(info->system)) return "shared";
            const auto target_name = Classic::IncomingSaveName(Classic::SaveStem(game->launch_path), name);
            if (target_name.empty() || bytes.empty()) return "save_name";
            const auto folder = ClassicFolder() / L"saves" / fs::path{std::u8string{info->id.begin(), info->id.end()}};
            const auto target = folder / fs::path{std::u8string{target_name.begin(), target_name.end()}};
            // The one it replaces stays beside it, once, as .old.
            std::error_code ec;
            if (fs::is_regular_file(target, ec)) {
                auto old = target; old += L".old";
                fs::remove(old, ec); ec.clear();
                fs::copy_file(target, old, ec);
                if (ec) return "disk";
            }
            return WriteFileAtomically(target, bytes) ? std::string{} : "disk";
        },
        .classic_save_delete = [this](std::uint64_t application) -> std::string {
            const auto game = Find(application);
            const auto* info = game && game->info.classic ? Classic::ForMediaPath(game->launch_path) : nullptr;
            if (!info) return "game";
            const auto saves = ClassicGameSaves(*info, game->launch_path);
            // A shared memory belongs to every game of the console: only this game's states go.
            std::error_code ec;
            bool failed = false;
            if (!saves.shared)
                for (const auto& file : saves.battery) { std::filesystem::remove(file.path, ec); failed |= !!ec; ec.clear(); }
            for (const auto& file : saves.states) { std::filesystem::remove(file.path, ec); failed |= !!ec; ec.clear(); }
            return failed ? "disk" : "";
        },
        .cover_choices = [this](std::uint64_t application, const std::string& query) {
            const auto game = Find(application);
            if (!game || !game->info.classic) return std::vector<std::string>{};
            return ClassicCoverChoices(game->launch_path, query);
        },
        .cover_choice = [this](std::uint64_t application, const std::string& query, std::size_t index) -> std::optional<std::string> {
            const auto game = Find(application);
            if (!game || !game->info.classic) return std::nullopt;
            return ClassicCoverChoice(game->launch_path, query, index);
        },
        .native_save_export = [this](std::uint64_t application, const std::string& id, std::string& zip) -> std::string {
            const auto game = Find(application);
            if (!game || !game->info.native) return "game";
            for (const auto& save : ListGow3Saves(Gow3User(root)))
                if (save.id == id) return ExportSaveFolder(save.folder, zip);
            return "no_save";
        },
    };
}

std::optional<PortalLibrarySource::Game> PortalLibrarySource::Find(std::uint64_t application) const {
    std::lock_guard lock{mutex};
    const auto found = std::find_if(games.begin(), games.end(),
        [&](const auto& g) { return g.info.program_id == application; });
    if (found == games.end()) return std::nullopt;
    return *found;
}

std::optional<X360::Title> PortalLibrarySource::Xbox360Title(const Game& game) const {
    const auto file = IsStoragePath(game.launch_path) ? std::filesystem::path{ResolveDirectExternalGame(game.launch_path)} :
                                                        root / game.relative_path;
    if (auto title = file.empty() ? std::nullopt : X360::ReadTitle(file)) return title;
    // Its drive may be out: what the library read before still names it.
    return game.x360_title ? std::optional{X360::Title{game.x360_title}} : std::nullopt;
}

std::string PortalLibrarySource::Install(const std::filesystem::path& package, const std::string& tag,
                                         bool developer, std::stop_token stop, const Content::Progress& progress) {
    // The portal validated the tag when the upload was created; parse it again, never trust it.
    const auto application = ContentTagApplication(tag);
    if (!application) return "file";
    const auto game = Find(application);
    if (!game || game->info.ps2 || game->info.native || game->info.classic) return "game";
    const bool for_x360 = tag.starts_with("x360");
    if (for_x360 != game->info.x360) return "game";
    const auto report = [&](std::uint64_t done, std::uint64_t total) {
        Progress(done, total);
        if (progress) progress(done, total);
    };
    if (for_x360) {
        const auto title = Xbox360Title(*game);
        if (!title) return "x360_title";
        auto store = X360::Store();
        if (tag.starts_with("x360:")) return store.Install(package, {}, *title, stop, report);
        const auto incoming = X360::EngineFolder() / L"staging" / L"save";
        std::error_code ec;
        std::filesystem::remove_all(incoming, ec);
        const auto backups = X360::EngineFolder() / L"save-backups";
        auto error = ImportSaveArchive(package, application, incoming, backups, stop, report, nullptr,
                                       {"00000001/", "Headers/"}); // At any depth: alone or inside the title's folder.
        const auto player = X360::CurrentPlayer().id;
        if (error.empty()) error = X360::AdoptSaves(incoming, store.SaveFolder(player, title->id), title->id, player, backups);
        std::filesystem::remove_all(incoming, ec);
        return error;
    }
    if (tag.starts_with("save:")) return ImportSave(package, application, stop, report);
    return Content::ImportUploadedContent(package, tag.starts_with("update:") ? Content::Kind::Update : Content::Kind::Dlc,
        application, game->launch_path, developer, stop, report);
}

std::string PortalLibrarySource::Remove(const PortalRemoval& removal, std::stop_token stop,
                                        const Content::Progress& progress) {
    const auto game = Find(removal.application);
    if (!game) return "game";
    if (game->info.x360 && !removal.content.empty()) {
        const auto title = removal.destination.empty() ? Xbox360Title(*game) : std::nullopt;
        return title ? X360::Store().Remove(title->id, removal.content) : "game";
    }
    if (game->info.ps2 || game->info.native || game->info.x360 || game->info.classic) {
        if (!game->info.removable || !removal.content.empty()) return "game";
        // Dumps in Dev Mode's storage are named by their absolute path.
        const bool developer = game->relative_path.is_absolute();
        if (developer && !InDeveloperGames(game->relative_path)) return "game";
        const auto base = developer ? DeveloperGames() : root;
        const auto relative = developer ? game->relative_path.lexically_normal().lexically_relative(base) : game->relative_path;
        // On the same volume as the game: the folder is renamed there before it is erased.
        const auto trash = developer ? DeveloperFiles() / L"Jadyx" / L"transfers" / L"removed" :
                                       root.parent_path() / L"jadyx" / L"transfers" / L"removed";
        EmptyDumpTrash(trash);
        const auto error = game->info.native ? RemoveDumpFolder(base, relative, trash) :
                           game->info.x360 ? X360::RemoveGameFile(base, relative) :
                           game->info.classic ? RemoveClassicRom(base, relative, trash) : RemoveDiscImage(base, relative);
        // Its Pulse sessions stay with the saves: sending the same game again finds them.
        if (!error.empty()) LOG_WARNING(Frontend, "Portal: {} not deleted: {}", game->info.name, error);
        return error;
    }
    if (removal.content.empty()) return RemoveGame(root, game->files);
    if (removal.destination.empty()) return Content::RemoveContent(removal.application, removal.content);
    const auto report = [&](std::uint64_t done, std::uint64_t total) {
        Progress(done, total);
        if (progress) progress(done, total);
    };
    return Content::MoveContent(removal.application, removal.content, removal.destination == "developer", stop, report);
}

std::optional<std::string> PortalLibrarySource::Cover(std::uint64_t application) {
    const auto found = Find(application);
    if (!found) return std::nullopt;
    const auto& game = *found;
    try {
        if (auto chosen = Overrides::Cover(Overrides::Folder(Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir)), game.launch_path))
            return chosen;
    } catch (...) {}
    if (game.info.native && !IsStoragePath(game.launch_path))
        if (auto icon = DumpIcon(root / game.relative_path)) return icon;
    if (game.info.ps2 || game.info.native || game.info.classic || (game.info.x360 && game.x360_title)) {
        LibraryEntry entry;
        if (game.info.x360) entry.disc_serial = X360::TitleHex(game.x360_title);
        entry.launch_path = game.launch_path;
        entry.relative_path = game.relative_path;
        if (const auto icon = ReadForeignCover(root, entry, cache, true, {}); !icon.empty())
            return std::string{icon.begin(), icon.end()};
        // The console reads a cover only when its card comes on screen, and never behind this page: it is
        // fetched here instead, one at a time and off the request. The browser asks again for what is missing.
        {
            std::lock_guard lock{cover_mutex};
            const auto now = std::chrono::steady_clock::now();
            if (!cover_busy && !(cover_retry.contains(game.launch_path) && now < cover_retry[game.launch_path])) {
                cover_retry[game.launch_path] = now + std::chrono::minutes{1};
                cover_busy = true;
                cover_worker = std::jthread{[this, entry](std::stop_token stop) {
                    const PortalApartment apartment;
                    try { ReadForeignCover(root, entry, cache, false, stop); } catch (...) { /* Asked again in a minute. */ }
                    cover_busy = false;
                }};
            }
        }
        if (!game.info.x360) return std::nullopt;
        // Until then, the picture the package itself carries, if it is one.
    }
    std::uint32_t game_language{};
    {
        std::lock_guard lock{mutex};
        game_language = language;
    }
    // The cover belongs to the dump: an update/DLC of the game does not invalidate it.
    const auto stamp = IsStoragePath(game.launch_path) ? 0 : LibraryCache::StampFor(root / game.relative_path);
    auto record = game.info.x360 ? cache.Load("x360:" + game.launch_path, stamp, game_language, true)
                                : cache.Load(game.launch_path, stamp, game_language, true);
    if (!record || record->icon.empty()) return std::nullopt;
    return std::string{record->icon.begin(), record->icon.end()};
}

} // namespace Jadyx
