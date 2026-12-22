// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "common/fs/path_util.h"
#include "jadyx/storage/atomic_file.h"
#include "jadyx/library/library_session.h"
#include "jadyx/app/native_ps2.h"
#include "jadyx/app/native_xenia.h"
#include "jadyx/app/native_classic.h"
#include "jadyx/app/native_gow3.h"

#include "core/core.h"
#include "core/hle/service/filesystem/filesystem.h"

namespace Jadyx {
using I18n::Tr;
namespace {
/// Background batches stay short so a page change never waits long behind them: games opened
/// through the loaders per fill batch, cache records read per names batch.
constexpr size_t FillBatch = 6;
constexpr size_t NamesBatch = 64;
} // namespace

void LibrarySession::RefreshSetup() {
    if (setup_future.valid()) return;
    std::packaged_task<FileSetupStatus()> task{[] {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
        return ReadFileSetupStatus();
    }};
    setup_future = task.get_future();
    setup_worker = std::jthread(std::move(task));
}

// Forget what the entries know and read it again (cache first): after the game language
// changed or the cache was cleared. Results in flight belong to the old generation.
void LibrarySession::ReloadMetadata() {
    ++generation;
    metadata_worker.request_stop();
    for (auto& entry : scan.entries) {
        entry.metadata_loaded = entry.title_loaded = false;
        entry.display_version.clear();
        std::vector<unsigned char>{}.swap(entry.icon);
    }
    metadata_dirty = true;
    retained_page = SIZE_MAX;
    names_cursor = fill_cursor = 0;
    dirty = true;
}

// A game's updates/DLC changed (0: any game's): only its entries read their metadata again.
// Its cache record no longer matches the catalog, so the fill rereads it from the files.
void LibrarySession::ForgetContent(std::uint64_t application) {
    metadata = {}; ++generation;
    for (auto& entry : scan.entries) {
        if (application && FileSys::GetBaseTitleID(entry.program_id) != application) continue;
        entry.title_loaded = entry.metadata_loaded = false;
        entry.build_id = {}; entry.display_version.clear();
    }
    metadata_dirty = true; names_cursor = fill_cursor = 0;
}

// Each game's play time and last play, and the library's order (play_history.h). `keep` stays
// selected where it lands; otherwise the first game (the last one played) is.
void LibrarySession::RefreshPlay(std::string_view keep) {
#ifdef ARARA_ACHIEVEMENTS_ENABLED
    profile_sync_at = std::chrono::steady_clock::now() + std::chrono::seconds{2};
#endif
    const auto history = LoadPlayHistory();
    for (auto& entry : scan.entries) {
        const auto found = history.find(entry.launch_path);
        entry.play_seconds = found == history.end() ? 0 : found->second.seconds;
        entry.last_played = found == history.end() ? 0 : found->second.last_played;
        entry.pinned = favorites.contains(entry.launch_path);
    }
    play_order = system_page.settings.track_play_time;
    OrderLibrary(scan.entries, history, play_order);
    // Pinned games lead, in the order the history gives them.
    std::stable_partition(scan.entries.begin(), scan.entries.end(), [](const auto& e) { return e.pinned; });
    selected = 0;
    for (size_t i = 0; i < scan.entries.size(); ++i)
        if (!keep.empty() && scan.entries[i].launch_path == keep) selected = i;
    // The last game played opens in the rail, where the played games are.
    rail = selected < LibraryLayout::RailCount(scan.entries);
    const bool import_focused = tab == LibraryTab::Library && !filter_focus &&
                                shelf_grid.import && shelf_focus == shelf.size();
    RebuildShelf();
    shelf_focus = 0;
    for (size_t i = 0; i < shelf.size(); ++i)
        if (shelf[i] == selected) shelf_focus = i;
    if (import_focused) shelf_focus = shelf.size();
    // Covers and background reads follow positions: start them over for the new order.
    metadata_dirty = true;
    retained_page = SIZE_MAX;
    names_cursor = fill_cursor = 0;
    dirty = true;
}

// The Pulse session each game keeps, as the tiles and the options show it.
void LibrarySession::RefreshPulse() {
    PulseSessions::Prune();
    for (auto& entry : scan.entries) {
        if (IsForeignMedia(ClassifyMediaPath(entry.launch_path))) {
            entry.pulse_saved.clear();
            entry.pulse_current = false;
            continue;
        }
        const auto kept = PulseSessions::Find(entry.launch_path);
        entry.pulse_saved = kept ? PulseSessions::FormatTime(kept->saved) : std::wstring{};
        entry.pulse_current = kept && kept->current;
    }
    dirty = true;
}

LibrarySession::Covers LibrarySession::CoversForTab() {
    Covers result;
    result.shown.assign(scan.entries.size(), false);
    const auto add = [&](size_t index) {
        if (index < scan.entries.size() && !result.shown[index]) {
            result.shown[index] = true;
            result.order.push_back(index);
        }
    };
    if (tab == LibraryTab::Online && online_page.nextendo) {
        // The Nextendo list's covers come from the same cache: its installed rows around the
        // focus (seven show), the focused one first, then the ones below, then above.
        const auto& page = online_page.nx;
        constexpr size_t Window = 8;
        const size_t focus = std::min(page.game, page.games.empty() ? 0 : page.games.size() - 1);
        const size_t first = focus > Window ? focus - Window : 0;
        const size_t end = std::min(page.games.size(), focus + Window);
        for (size_t row = focus; row < end; ++row) add(NextendoRowEntry(page, row, scan.entries));
        for (size_t row = first; row < focus; ++row) add(NextendoRowEntry(page, row, scan.entries));
        // Tagged apart from the other tabs' windows; new rows (another catalog) count as a move.
        result.key = ((first + end * 65536) * 16 + 4) ^ (static_cast<size_t>(page.games_version) << 40);
    } else if (tab == LibraryTab::Library) {
        // The focused row, the ones below, then the one above (rows restart at each platform).
        const auto& rows = shelf_grid.rows;
        const size_t row = shelf_grid.RowOf(std::min(shelf_focus, shelf.empty() ? 0 : shelf.size() - 1));
        const size_t focused_first = rows.empty() ? 0 : rows[row].first;
        const size_t first = rows.empty() ? 0 : rows[row > 0 ? row - 1 : 0].first;
        const size_t last_row = rows.empty() ? 0 : std::min(rows.size(), row + 3) - 1;
        const size_t end = rows.empty() ? 0 : std::min(shelf.size(), rows[last_row].first + rows[last_row].count);
        for (size_t i = focused_first; i < end; ++i) add(shelf[i]);
        for (size_t i = first; i < std::min(end, focused_first); ++i) add(shelf[i]);
        // A new search, platform or arrangement shows other covers in the same places.
        const size_t query = std::hash<std::wstring>{}(shelf_query.search + L'\n' + shelf_query.platform) ^
                             static_cast<size_t>(shelf_query.arrangement);
        result.key = ((first + end * 65536) * 16 + 8 + static_cast<size_t>(filter)) ^ (query << 24);
    } else {
        const auto around = LibraryLayout::CoversAround({selected, rail}, scan.entries.size(),
                                                        LibraryLayout::RailCount(scan.entries));
        const size_t row = rail ? 0 : selected / LibraryLayout::Columns * LibraryLayout::Columns;
        for (size_t i = row; i < std::min(row + LibraryLayout::Columns, around.end); ++i) add(i);
        for (size_t i = row + LibraryLayout::Columns; i < around.end; ++i) add(i);
        for (size_t i = 0; i < around.rail; ++i) add(i);
        for (size_t i = around.first; i < row; ++i) add(i);
        // Rows 0 and 1 share a first entry: the key is both ends of the window.
        result.key = (around.first + around.end * 65536) * 16;
    }
    return result;
}

void LibrarySession::StartScan(StorageFolder added) {
    loading = dirty = true;
    ++generation;
    metadata_dirty = true;
    retained_page = SIZE_MAX;
    names_cursor = fill_cursor = 0;
    metadata_worker.request_stop();
    canvas->InvalidateCovers();
    std::packaged_task<LibraryScan(std::stop_token)> task{[&, added](std::stop_token stop) {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
        struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
        seed();
        // Recover interrupted publication before a metadata worker constructs NCA readers.
        ReadFileSetupStatus();
        RefreshSystemVersions(stop);
        std::error_code ec;
        std::filesystem::create_directories(root, ec);
        auto result = ScanGameLibrary(root, stop);
        // The filesystem's own text is English whatever the interface language: log it only.
        if (!result.error.empty()) {
            LOG_WARNING(Frontend, "Library scan: internal folder: {}", result.error);
            result.error = I18n::ToUtf8(Tr(T::LibraryScanFailed));
        }
        const auto adopt = [&](std::span<LibraryEntry> entries, const std::wstring& source) {
            for (auto& entry : entries) {
                const auto path = (root / entry.relative_path).u8string();
                entry.launch_path.assign(reinterpret_cast<const char*>(path.data()), path.size());
                entry.source_name = source;
                // When the file arrived: copies keep the source's write time but not its creation.
                WIN32_FILE_ATTRIBUTE_DATA data{};
                if (GetFileAttributesExW((root / entry.relative_path).c_str(), GetFileExInfoStandard, &data)) {
                    const auto ticks = (static_cast<std::uint64_t>(data.ftCreationTime.dwHighDateTime) << 32) |
                                       data.ftCreationTime.dwLowDateTime;
                    // 100 ns ticks since 1601 to Unix seconds.
                    if (ticks > 116444736000000000ULL)
                        entry.added = static_cast<std::int64_t>((ticks - 116444736000000000ULL) / 10000000ULL);
                }
            }
        };
        adopt(result.entries, std::wstring{Tr(T::SourceInternal)});
        // Games Jadyx Portal sent to Dev Mode's storage. Their relative path is absolute, so
        // `root / relative_path` names them wherever the library resolves a dump.
        if (DeveloperStorageAvailable()) {
            auto developer = ScanGameLibrary(DeveloperGames(), stop);
            if (!developer.error.empty() && !developer.missing_root)
                LOG_WARNING(Frontend, "Library scan: developer folder: {}", developer.error);
            for (auto& entry : developer.entries) entry.relative_path = DeveloperGames() / entry.relative_path;
            adopt(developer.entries, std::wstring{Tr(T::SourceDeveloper)});
            result.limited |= developer.limited;
            result.entries.insert(result.entries.end(), std::make_move_iterator(developer.entries.begin()),
                                  std::make_move_iterator(developer.entries.end()));
        }
        try {
            const auto chosen = added ? RememberGameFolder(added) : std::string{};
            auto external = ScanExternalGameFolders(stop);
            if (added) {
                const auto here = MakeStoragePath(chosen) + "/";
                result.added.emplace(LibraryScan::Added{
                    static_cast<unsigned>(std::ranges::count_if(external.entries, [&](const LibraryEntry& entry) {
                        return entry.launch_path.starts_with(here);
                    })), DriveSaves::CountOn(chosen)});
            }
            if (!external.error.empty()) {
                if (!result.error.empty()) result.error += " | ";
                result.error += external.error;
            }
            result.limited |= external.limited;
            result.entries.insert(result.entries.end(),
                std::make_move_iterator(external.entries.begin()), std::make_move_iterator(external.entries.end()));
        } catch (const winrt::hresult_error& e) {
            result.error = I18n::ToUtf8(I18n::Format(T::FolderAuthFailed, {e.message()}));
        } catch (const std::exception& e) {
            LOG_WARNING(Frontend, "Library scan: external folders: {}", e.what());
            result.error = I18n::ToUtf8(Tr(T::LibraryScanFailed));
        }
        std::sort(result.entries.begin(), result.entries.end(), [](const auto& a, const auto& b) {
            return a.launch_path < b.launch_path;
        });
        return result;
    }};
    future = task.get_future();
    scanner = std::jthread(std::move(task));
}

void LibrarySession::PollSetup() {
    if (setup_future.valid() && setup_future.wait_for(std::chrono::seconds{0}) == std::future_status::ready) {
        try { configuration.status = setup_future.get(); }
        catch (...) { configuration.notice = Tr(T::SetupCheckFailed); }
        configuration.selected = std::min(configuration.selected, ConfigurationRowCount(configuration) - 1);
        dirty = true;
    }
}

/// What the folder just chosen brought, so a drive prepared on another console speaks for itself.
static std::wstring AddedFolderText(const LibraryScan::Added& added) {
    const auto tag = I18n::CurrentUiLanguage().tag;
    const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
    if (!added.games)
        return pt ? L"Nenhum jogo encontrado nessa pasta." : es ? L"No se encontraron juegos en esa carpeta." : L"No games found in that folder.";
    auto text = std::to_wstring(added.games);
    if (added.games == 1) text += pt ? L" jogo encontrado." : es ? L" juego encontrado." : L" game found.";
    else text += pt ? L" jogos encontrados." : es ? L" juegos encontrados." : L" games found.";
    if (added.saves)
        text += pt ? L" O pendrive também traz saves: ao abrir cada jogo, o Arara os encontra." :
                es ? L" El USB también trae partidas: Arara las encuentra al abrir cada juego." :
                     L" The drive brings saves too: Arara finds them as each game opens.";
    return text;
}

void LibrarySession::FinishScan() {
    if (loading && future.wait_for(std::chrono::seconds{0}) == std::future_status::ready) {
        // A rescan keeps the game the player was on; the first scan starts at the last one played.
        const auto kept = selected < scan.entries.size() ? scan.entries[selected].launch_path : std::string{initial_focus};
        try {
            auto rescanned = future.get();
            if (keep_titles) KeepKnownTitles(scan.entries, rescanned.entries);
            scan = std::move(rescanned);
            if (keep_titles && *keep_titles) ForgetContent(*keep_titles);
        }
        catch (const std::exception& e) {
            LOG_WARNING(Frontend, "Library scan failed: {}", e.what());
            scan.error = I18n::ToUtf8(Tr(T::LibraryScanFailed));
        } catch (const winrt::hresult_error& e) {
            LOG_WARNING(Frontend, "Library scan failed: {:08X} {}", static_cast<std::uint32_t>(e.code()),
                        winrt::to_string(e.message()));
            scan.error = I18n::ToUtf8(Tr(T::LibraryScanFailed));
        }
        loading = false;
        keep_titles.reset();
        RefreshPlay(kept);
        initial_focus = {};
        RefreshPulse();
        if (!configuration.busy) RefreshSetup();
        notice = Wide(scan.error);
        if (notice.empty() && !initial_notice.empty()) notice = Wide(initial_notice);
        initial_notice = {};
        if (notice.empty() && scan.added) notice = AddedFolderText(*scan.added);
        if (notice.empty()) notice = std::move(after_scan);
        after_scan.clear();
        if (scan.limited) notice = Tr(T::ScanLimit);
        // A folder just added asks, one at a time, the console of each disc that does not say it.
        if (scan.added && scan.error.empty()) console_folder = true;
        dirty = true;
    }
}

void LibrarySession::AutoPick() {
    if (!app_mode && !auto_pick.empty() && !configuration.open && !loading && !picker && !validation.valid()) {
        if (auto_pick_at == std::chrono::steady_clock::time_point{})
            auto_pick_at = std::chrono::steady_clock::now() + std::chrono::seconds{2};
        if (std::chrono::steady_clock::now() >= auto_pick_at) {
            for (size_t i = 0; i < scan.entries.size(); ++i) {
                const auto path = scan.entries[i].relative_path.u8string();
                if (scan.entries[i].launch_path == auto_pick ||
                    (!IsStoragePath(scan.entries[i].launch_path) &&
                     std::string_view{reinterpret_cast<const char*>(path.data()), path.size()} == auto_pick)) {
                    selected = i; settings = false; actions |= Play;
                }
            }
        }
    }
}

static std::filesystem::path MenuHintMarker() {
    return Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir) / L"arara-menu-hint-v1";
}

void LibrarySession::StartValidation(bool on_game) {
    if (actions & Play && on_game && !configuration.open && !settings &&
        !panel.BindingEditorOpen() && !loading && selected < scan.entries.size()) {
        const auto& path = scan.entries[selected].launch_path;
        const auto media = ClassifyMediaPath(path);
        const bool native_ready =
            (NativePs2Candidate(path) && NativePs2Staged()) ||
            (NativeXeniaCandidate(path) && NativeXeniaStaged()) ||
            (NativeGow3Candidate(path) && NativeGow3Staged()) ||
            (NativeClassicCandidate(path) && NativeClassicStaged(path));
        if (media == MediaKind::AmbiguousDisc && !console_rename.valid()) {
            // The file does not say its console: the player says it here, and its name keeps it.
            console_question = {true, path, scan.entries[selected].name, 0};
            notice.clear();
            actions &= ~Play;
            auto_pick = {};
            dirty = true;
            return;
        }
        if (IsForeignMedia(media) && !native_ready) {
            notice = Tr(media == MediaKind::AmbiguousDisc ? T::UniversalDiscUnassigned :
                                                           T::UniversalEngineUnavailable);
            actions &= ~Play;
            auto_pick = {};
            dirty = true;
            return;
        }
    }
    if (actions & Play && on_game && !configuration.open && !settings && !panel.BindingEditorOpen() && !loading &&
        !scan.entries.empty() && !network_portal.BlockForLocalOperation()) {
        notice=Tr(T::NetworkBusy); actions &= ~Play; dirty=true;
    }
    // Once, before the first game of all: the buttons that bring the player back. The game opens from it.
    if (actions & Play && on_game && !app_mode && auto_pick.empty() && !configuration.open && !settings &&
        !panel.BindingEditorOpen() && !loading && !scan.entries.empty()) {
        if (!menu_hint_known) {
            std::error_code ec;
            menu_hint_known = std::filesystem::exists(MenuHintMarker(), ec) || ec;
        }
        if (!*menu_hint_known) { menu_hint = true; actions = 0; dirty = true; return; }
    }
    if (actions & Play && on_game && !configuration.open && !settings && !panel.BindingEditorOpen() && !loading &&
        !scan.entries.empty()) {
        network_portal.Stop();
        selected_path = scan.entries[selected].launch_path;
        if (selected_program_id) *selected_program_id = scan.entries[selected].program_id;
        notice = Tr(T::CheckingGame);
        dirty = true;
        metadata_worker.request_stop();
        metadata = {};
        drive_launch = {selected_path, scan.entries[selected].program_id, Utf16ToUtf8(LibraryDisplayTitle(scan.entries[selected]))};
        *drive_question = {};
        std::packaged_task<std::string()> task{[path = selected_path, old_metadata = std::move(metadata_worker),
                                                drive = drive_launch, question = drive_question]() mutable {
            if (old_metadata.joinable()) old_metadata.join();
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
            const auto check = [&path]() -> std::string {
            if (NativeClassicCandidate(path)) {
                // A BIOS first: without one the PlayStation shows nothing, and the player can send it now.
                if (NativeClassicBiosMissingFor(path))
                    return I18n::ToUtf8(NativeClassicBiosText(path));
                const auto native = IsStoragePath(path) ? ResolveDirectExternalGame(path)
                                                        : std::wstring{winrt::to_hstring(path).c_str()};
                std::error_code ec;
                const auto file = std::filesystem::path{native};
                return !native.empty() && file.is_absolute() && std::filesystem::is_regular_file(file, ec) && !ec
                    ? std::string{} : I18n::ToUtf8(Tr(T::GameLoadFailed));
            }
            if (NativePs2Candidate(path) || NativeXeniaCandidate(path)) {
                // Both native engines require a directly accessible file,
                // not a Switch content provider or Switch encryption keys.
                // Resolve authorized USB identities on this MTA worker.
                const auto native = IsStoragePath(path)
                    ? ResolveDirectExternalGame(path)
                    : std::wstring{winrt::to_hstring(path).c_str()};
                if (native.empty()) return I18n::ToUtf8(Tr(T::GameLoadFailed));
                std::error_code ec;
                const auto file = std::filesystem::path{native};
                return file.is_absolute() && std::filesystem::is_regular_file(file, ec) && !ec
                    ? std::string{} : I18n::ToUtf8(Tr(T::GameLoadFailed));
            }
            if (NativeGow3Candidate(path)) {
                // The motor opens the dump folder itself: no Switch keys or content.
                return ResolveDirectGow3Dump(path).empty() ? I18n::ToUtf8(Tr(T::ContentUnavailable))
                                                           : std::string{};
            }
            if (!HasUsableHeaderKey() && !path.ends_with(".nro"))
                return I18n::ToUtf8(Tr(T::MissingKeys));
            if (IsStoragePath(path)) {
                if (const auto error = CheckExternalGame(path); !error.empty()) return error;
            }
            if (path.ends_with(".nro")) return std::string{};
            Core::System system;
            system.SetContentProvider(std::make_unique<FileSys::ContentProviderUnion>());
            system.SetFilesystem(MakeUwpFilesystem());
            system.GetFileSystemController().CreateFactories(*system.GetFilesystem());
            FileSys::ManualContentProvider provider;
            const auto resolved = Content::ResolveLaunchContent(*system.GetFilesystem(), path, provider);
            if (resolved.error == Content::Error::Unavailable) return std::string{"content-missing"};
            return resolved.error == Content::Error::None ? std::string{} : I18n::ToUtf8(Content::LaunchErrorText(resolved));
            };
            auto error = check();
            // Last, with the game known to open: it waits for a copy under way, whatever the game.
            if (error.empty() && DriveSaves::BeforeLaunch(drive, *question)) error = "drive-save";
            return error;
        }};
        validation = task.get_future();
        validation_worker = std::jthread(std::move(task));
        actions = 0;
    }
}

bool LibrarySession::HandleMissingContent() {
    if (missing_content) {
        if (actions & Quit) { missing_content = false; actions = 0; }
        else if (actions & Swap) { Content::AllowMissingForNextLaunch(selected_path); DriveSaves::Owe(drive_launch); launch = selected_path; return true; }
        else if (actions & Play) missing_content = false;
        else actions = 0;
        dirty = true;
    }
    return false;
}

/// The copy made as the library opened: said once, and only when a game just closed or one was made.
void LibrarySession::HandleDriveSaves(TimePoint now) {
    if (!drive_notice.empty() && now >= drive_notice_until) {
        if (notice == drive_notice) { notice.clear(); dirty = true; }
        drive_notice.clear();
    }
    if (!drive_copy.valid() || drive_copy.wait_for(std::chrono::seconds{0}) != std::future_status::ready) return;
    DriveSaves::Report report;
    try { report = drive_copy.get(); } catch (...) { report.failed = 1; }
    const auto tag = I18n::CurrentUiLanguage().tag;
    const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es"), played = !initial_focus.empty();
    if (report.failed || (report.missing && played))
        drive_notice = pt ? L"O save não foi copiado para o pendrive. Ele está guardado no console e a cópia será tentada de novo." :
                       es ? L"La partida no se copió al USB. Está guardada en la consola y la copia se intentará de nuevo." :
                            L"The save was not copied to the drive. It is kept on the console, and the copy will be tried again.";
    else if (report.copied)
        drive_notice = pt ? L"Save copiado para o pendrive." : es ? L"Partida copiada al USB." : L"Save copied to the drive.";
    if (drive_notice.empty()) return;
    if (!notice.empty()) { drive_notice.clear(); return; } // Why a game did not open matters more.
    notice = drive_notice;
    drive_notice_until = now + std::chrono::seconds{report.failed || report.missing ? 10 : 5};
    dirty = true;
}

void LibrarySession::HandleMenuHint() {
    if (!menu_hint) return;
    const bool play = actions & Play;
    if (play || actions & Quit) { menu_hint = false; dirty = true; }
    if (play) {
        menu_hint_known = true; // Read: kept even if the file cannot be written, for this run.
        (void)WriteFileAtomically(MenuHintMarker(), "1");
    }
    actions = play ? Play : 0;
    pressed_tab.reset();
}

void LibrarySession::HandleDriveQuestion() {
    if (!drive_question->open || validation.valid()) return;
    if (actions & (Left | Right | Up | Down)) drive_question->choice ^= 1u;
    if (actions & Quit) *drive_question = {};
    else if (actions & Play) {
        std::packaged_task<std::string()> task{[launch = drive_launch, question = *drive_question] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
            if (DriveSaves::Choose(launch, question)) return std::string{};
            const auto tag = I18n::CurrentUiLanguage().tag;
            return I18n::ToUtf8(tag.starts_with(L"pt") ? L"Não foi possível trazer o save do pendrive. O do console não mudou." :
                                tag.starts_with(L"es") ? L"No se pudo traer la partida del USB. La de la consola no cambió." :
                                                         L"The drive's save could not be brought over. The console's did not change.");
        }};
        *drive_question = {};
        notice = Tr(T::CheckingGame);
        validation = task.get_future();
        validation_worker = std::jthread(std::move(task));
    }
    if (actions) dirty = true;
    actions = 0;
    pressed_tab.reset();
}

void LibrarySession::HandleConsoleQuestion() {
    const auto tag = I18n::CurrentUiLanguage().tag;
    const bool pt = tag.starts_with(L"pt"), es = tag.starts_with(L"es");
    if (console_rename.valid()) {
        actions = 0;
        if (console_rename.wait_for(std::chrono::seconds{0}) != std::future_status::ready) return;
        std::string renamed;
        try { renamed = console_rename.get(); } catch (...) {}
        if (renamed.empty()) {
            console_folder = false;
            notice = pt ? L"Não foi possível renomear o arquivo. Confira se o pendrive aceita gravação e tente de novo." :
                     es ? L"No se pudo renombrar el archivo. Comprueba que el USB admite escritura y vuelve a intentarlo." :
                          L"The file could not be renamed. Check that the drive can be written to and try again.";
        } else {
            // The library finds it again under its new name, with the focus on it.
            for (auto& entry : scan.entries)
                if (entry.launch_path == console_renaming) entry.launch_path = renamed;
            after_scan = console_folder ? std::wstring{} :
                         pt ? L"Pronto. Aperte A para jogar." : es ? L"Listo. Pulsa A para jugar." : L"Done. Press A to play.";
            keep_titles = 0;
            StartScan();
        }
        console_renaming.clear();
        dirty = true;
        return;
    }
    if (console_folder && !console_question.open && !loading && !configuration.first_use.open && !validation.valid()) {
        // The next disc of that folder, until none is left or the player says to leave it.
        const auto ambiguous = std::ranges::find_if(scan.entries, [](const LibraryEntry& entry) {
            return ClassifyMediaPath(entry.launch_path) == MediaKind::AmbiguousDisc;
        });
        if (ambiguous == scan.entries.end()) console_folder = false;
        else {
            selected = static_cast<std::size_t>(ambiguous - scan.entries.begin());
            console_question = {true, ambiguous->launch_path, ambiguous->name, 0};
            dirty = true;
            actions = 0;  // The press that led here is not an answer.
            pressed_tab.reset();
            return;
        }
    }
    if (!console_question.open || validation.valid()) return;
    const auto count = static_cast<unsigned>(DiscConsoles.size());
    if (actions & (Left | Up)) console_question.choice = (console_question.choice + count - 1) % count;
    if (actions & (Right | Down)) console_question.choice = (console_question.choice + 1) % count;
    if (actions & Quit) { console_question = {}; console_folder = false; }
    else if (actions & Play) {
        const auto path = console_question.path;
        const auto slash = path.find_last_of("/\\");
        const auto name = TaggedDiscName(std::string_view{path}.substr(slash == std::string::npos ? 0 : slash + 1),
                                         DiscConsoles[console_question.choice % count].tag);
        console_question = {};
        console_renaming = path;
        notice = pt ? L"Renomeando o arquivo…" : es ? L"Renombrando el archivo…" : L"Renaming the file…";
        std::packaged_task<std::string()> task{[path, name] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
            return name.empty() ? std::string{} : RenameGameFile(path, name);
        }};
        console_rename = task.get_future();
        console_rename_worker = std::jthread(std::move(task));
    }
    if (actions) dirty = true;
    actions = 0;
    pressed_tab.reset();
}

bool LibrarySession::PollValidation() {
    if (validation.valid()) {
        actions = 0;
        if (validation.wait_for(std::chrono::seconds{0}) == std::future_status::ready) {
            try {
                const auto error = validation.get();
                if (error.empty()) { launch = selected_path; return true; }
                if (error == "content-missing") missing_content = true;
                else if (error == "drive-save") notice.clear(); // drive_question is open.
                else notice = Wide(error);
            } catch (const std::exception& e) {
                LOG_WARNING(Frontend, "Game check failed: {}", e.what());
                notice = Tr(T::GameLoadFailed);
            }
            dirty = true;
        }
    }
    return false;
}

void LibrarySession::MergeMetadata() {
    if (!configuration.busy && metadata.valid() && metadata.wait_for(std::chrono::seconds{0}) == std::future_status::ready) {
        try {
            auto batch = metadata.get();
            if (batch.generation == generation) {
                // Merge field by field: a names-only batch must not drop icons already shown.
                const auto covers = CoversForTab();
                for (auto& entry : batch.entries) {
                    auto found = std::find_if(scan.entries.begin(), scan.entries.end(), [&](const auto& e) {
                        return e.launch_path == entry.launch_path;
                    });
                    if (found == scan.entries.end()) continue;
                    const auto index = static_cast<size_t>(found - scan.entries.begin());
                    // An interrupted background batch is resumed from its first unread game.
                    if (batch.stopped && !batch.icons && !entry.title_loaded) {
                        names_cursor = std::min(names_cursor, index);
                        fill_cursor = std::min(fill_cursor, index);
                    }
                    found->name = std::move(entry.name);
                    found->developer = std::move(entry.developer);
                    if (entry.title_loaded) found->display_version = std::move(entry.display_version);
                    if (!entry.disc_serial.empty()) found->disc_serial = std::move(entry.disc_serial);
                    if (entry.title_loaded) {
                        found->program_id = entry.program_id;
                        found->build_id = entry.build_id;
                    }
                    found->title_loaded |= entry.title_loaded;
                    // The player may have paged on meanwhile: keep icons only inside the window.
                    if (batch.icons && covers.shown[index])
                        found->icon = std::move(entry.icon);
                }
#ifdef ARARA_ACHIEVEMENTS_ENABLED
                profile_sync_at = std::chrono::steady_clock::now() + std::chrono::seconds{2};
#endif
                dirty = true;
            }
        } catch (const std::exception&) { notice = Tr(T::MetadataFailed); }
    }
}

void LibrarySession::ScheduleMetadata() {
    // Metadata, one worker at a time and in priority order: the covers around the cursor, then
    // every title the cache already has, then the rest of the library into the cache.
    const auto covers = CoversForTab();
    const size_t page = covers.key;
    // The player moved to other rows: background work yields to its covers. Behind the file
    // manager no cover is shown, but titles still fill in (the portal lists them).
    const auto cover_now=std::chrono::steady_clock::now();
    if(!metadata.valid()&&!configuration.open&&cover_now>=ps2_cover_retry){
        ps2_cover_retry=cover_now+std::chrono::minutes(5);
        for(std::size_t i=0;i<scan.entries.size();++i){
            auto& entry=scan.entries[i];
            if(covers.shown[i]&&entry.platform==GamePlatform::PS2&&entry.metadata_loaded&&entry.icon.empty()){
                entry.metadata_loaded=false;metadata_dirty=true;
            }
        }
    }
    // A drive can answer late. Its game has nothing else to wait for, so it is asked again sooner.
    if(!metadata.valid()&&!configuration.open&&cover_now>=dump_cover_retry){
        dump_cover_retry=cover_now+std::chrono::seconds(20);
        for(std::size_t i=0;i<scan.entries.size();++i){
            auto& entry=scan.entries[i];
            if(covers.shown[i]&&entry.metadata_loaded&&entry.icon.empty()&&
               ClassifyMediaPath(entry.launch_path)==MediaKind::NativePortExecutable){
                entry.metadata_loaded=false;metadata_dirty=true;
            }
        }
    }
    const bool covers_due = !configuration.open && (metadata_dirty || retained_page != page);
    if (metadata.valid() && metadata_background && covers_due)
        metadata_worker.request_stop();
    if (!configuration.busy && !setup_future.valid() && !content_session && !validation.valid() && !missing_content && !drive_question->open && !menu_hint && !loading && !metadata.valid() && !scan.entries.empty()) {
        MetadataOptions request{title_language};
        std::vector<LibraryEntry> requested;
        if (covers_due) {
            metadata_dirty = false;
            retained_page = page;
            for (size_t i = 0; i < scan.entries.size(); ++i) {
                auto& entry = scan.entries[i];
                if (!covers.shown[i] && entry.metadata_loaded) {
                    std::vector<unsigned char>{}.swap(entry.icon);
                    entry.metadata_loaded = false;
                }
            }
            // The focused row first, then the next ones (where the player usually goes), the
            // rail, and the row above.
            for (const size_t i : covers.order) {
                auto& entry = scan.entries[i];
                if (entry.metadata_loaded) continue;
                entry.metadata_loaded = true;
                requested.push_back(entry);
            }
            request.icons = true;
        } else {
            // Titles without icons: what the grid and the cache need, never a cover's bytes.
            const auto take = [&](size_t& cursor, size_t batch) {
                while (cursor < scan.entries.size() && requested.size() < batch) {
                    const auto& entry = scan.entries[cursor++];
                    if (!entry.title_loaded)
                        requested.push_back({entry.relative_path, entry.name, {}, {}, false, false,
                                             entry.launch_path, entry.source_name});
                }
            };
            if (names_cursor < scan.entries.size()) {
                take(names_cursor, NamesBatch);
                request.cache_only = true;
            } else {
                take(fill_cursor, FillBatch);
            }
        }
        if (!requested.empty()) {
            if (!logging_ready) { Common::Log::Initialize(); logging_ready = true; }
            std::packaged_task<MetadataBatch(std::stop_token)> task{
                [library_root = root, &reader_cache = cache, requested = std::move(requested), batch_generation = generation,
                     request](std::stop_token stop) mutable {
                    winrt::init_apartment(winrt::apartment_type::multi_threaded);
                    struct Uninitialize { ~Uninitialize() { winrt::uninit_apartment(); } } guard;
                    ReadLibraryMetadata(library_root, requested, reader_cache, request, stop);
                    return MetadataBatch{std::move(requested), batch_generation, request.icons,
                                         stop.stop_requested()};
                }};
            metadata_background = !request.icons;
            metadata = task.get_future();
            metadata_worker = std::jthread(std::move(task));
        }
    }
}

} // namespace Jadyx
