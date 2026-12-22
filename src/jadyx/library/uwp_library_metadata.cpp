// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/uwp_library_metadata.h"
#include "jadyx/app/boot_diag.h"
#include "jadyx/library/classic_cover_lookup.h"
#include "jadyx/library/cover_picture.h"
#include "jadyx/library/library_overrides.h"
#include "common/fs/path_util.h"
#include "jadyx/library/ps2_cover_lookup.h"
#include "jadyx/library/x360_cover_lookup.h"
#include "jadyx/library/x360_player.h"
#include "jadyx/network/http.h"
#include "jadyx/storage/utf8.h"
#include <windows.h>
#include "jadyx/settings/nacp_language.h"
#include "jadyx/storage/storage_path.h"
#include "jadyx/storage/uwp_rom_storage.h"
#include "jadyx/content/content_service.h"
#include "jadyx/storage/uwp_file_manager.h"
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <winrt/base.h>
#include "common/logging.h"
#include "common/settings.h"
#include "core/core.h"
#include "core/file_sys/common_funcs.h"
#include "core/file_sys/content_archive.h"
#include "core/file_sys/control_metadata.h"
#include "core/file_sys/registered_cache.h"
#include "core/file_sys/vfs/vfs_real.h"
#include "core/hle/service/filesystem/filesystem.h"
#include "core/loader/loader.h"
#include "core/loader/nso.h"
#include <windows.h>
#include <fileapifromapp.h>

namespace Jadyx {
// native_classic.h: the moment a classic game was left, as its cover (kept out of this file's includes).
std::string NativeClassicCover(std::string_view path);
}

namespace Jadyx {
namespace {
void Apply(LibraryEntry& entry, LibraryCacheRecord&& record, bool icons) {
    if (!record.name.empty()) entry.name = std::move(record.name);
    entry.developer = std::move(record.developer);
    entry.display_version = std::move(record.display_version);
    if (icons) entry.icon = std::move(record.icon);
    entry.program_id = record.program_id;
    entry.build_id = record.build_id;
    entry.title_loaded = true;
}

/// A picture file, also from a drive the player authorized.
std::vector<unsigned char> ReadPicture(const std::filesystem::path& file) {
    const HANDLE handle = CreateFile2FromAppW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return {};
    struct Close { HANDLE handle; ~Close() { CloseHandle(handle); } } close{handle};
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(handle, &size) || size.QuadPart < 8 || size.QuadPart > static_cast<LONGLONG>(CoverPicture::MaxFile)) return {};
    std::vector<unsigned char> bytes(static_cast<std::size_t>(size.QuadPart));
    DWORD read = 0;
    if (!ReadFile(handle, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) || read != bytes.size()) return {};
    return bytes;
}

std::string ReadNativePs2Serial(const std::filesystem::path& path) {
    // Keep the packaged DLL loaded, as the native launcher does. No VM is started.
    static HMODULE module=LoadPackagedLibrary(L"uaibrain_ps2_embedded.dll",0);
    if(!module)return {};
    using ReadSerial=int (*)(const char*,char*,unsigned);
    const auto read=reinterpret_cast<ReadSerial>(GetProcAddress(module,"uaibrain_ps2_core_disc_serial_v2"));
    if(!read)return {};
    const auto utf8=path.u8string();
    std::array<char,11> serial{};
    if(!read(reinterpret_cast<const char*>(utf8.c_str()),serial.data(),static_cast<unsigned>(serial.size())))return {};
    if(serial.back()!='\0')return {};
    return Ps2Cover::SerialFromText(std::string_view(serial.data(),10));
}

std::uint64_t ContentStamp(const Content::Catalog& catalog, std::uint64_t program_id) {
    return program_id ? Content::ApplicationStamp(catalog, FileSys::GetBaseTitleID(program_id)) : 0;
}
} // namespace

std::string ReadPs2DiscSerial(const std::filesystem::path& disc) {
    if (disc.empty()) return {};
    auto serial = ReadNativePs2Serial(disc);
    if (serial.empty() && disc.extension() == L".iso") serial = Ps2Cover::IsoSerial(disc);
    if (!serial.empty()) return serial;
    const auto name = disc.filename().u8string();
    return Ps2Cover::SerialFromText({reinterpret_cast<const char*>(name.data()), name.size()});
}

namespace {
void ReadPs2Cover(const std::filesystem::path& root,LibraryEntry& entry,const LibraryCache& cache,
                  const MetadataOptions& options,std::stop_token stop){
    entry.developer=L"PlayStation 2";
    entry.title_loaded=true;
    const auto stamp=IsStoragePath(entry.launch_path)?0:LibraryCache::StampFor(root/entry.relative_path);
    // Separate key space; no Switch metadata or program IDs are reused. The record keeps the
    // disc's serial where a Switch game keeps its version.
    const auto key="ps2-cover:"+entry.launch_path;
    auto record=cache.Load(key,stamp,0,options.icons);
    if(record)entry.disc_serial=Ps2Cover::SerialFromText(Utf16ToUtf8(record->display_version));
    if(!options.icons)return;
    const bool covered=record&&!record->icon.empty();
    if(covered&&!entry.disc_serial.empty()){entry.icon=std::move(record->icon);return;}
    if(options.cache_only||stop.stop_requested()){if(covered)entry.icon=std::move(record->icon);return;}
    try{
        if(entry.disc_serial.empty()){
            const auto disc=IsStoragePath(entry.launch_path)?std::filesystem::path{ResolveDirectExternalGame(entry.launch_path)}:root/entry.relative_path;
            entry.disc_serial=ReadPs2DiscSerial(disc);
            if(entry.disc_serial.empty())entry.disc_serial=ReadPs2DiscSerial(entry.relative_path.filename());
        }
        const auto& serial=entry.disc_serial;
        if(covered){
            record->display_version=Utf8ToUtf16(serial);
            if(!serial.empty())cache.Store(key,stamp,0,*record);
            entry.icon=std::move(record->icon);return;
        }
        const auto url=Ps2Cover::CoverUrl(serial);
        if(url.empty()||stop.stop_requested())return;
        auto bytes=Http::Get(url,stop,LibraryCache::MaxIcon);
        if(!bytes||stop.stop_requested()||!Ps2Cover::IsJpeg(*bytes))return;
        LibraryCacheRecord fresh;
        fresh.display_version=Utf8ToUtf16(serial);
        fresh.icon.assign(bytes->begin(),bytes->end());
        cache.Store(key,stamp,0,fresh);
        entry.icon=std::move(fresh.icon);
    }catch(...){ /* Missing cover is nonfatal and never cached as success. */ }
}

/// The box art of a title, kept once for every copy of the game, and its name when `named`. nullopt while
/// it is not known; asked again next time.
std::optional<LibraryCacheRecord> ReadX360Cover(const std::string& title, bool named, const LibraryCache& cache,
                                                const MetadataOptions& options, std::stop_token stop) {
    const auto url = X360Cover::BoxArtUrl(title);
    if (url.empty()) return std::nullopt;
    const auto key = "x360-cover:" + title;
    auto record = cache.Load(key, 0, 0, true);
    if (options.cache_only || (record && !record->icon.empty() && (!named || !record->name.empty())) || stop.stop_requested())
        return record;
    try {
        auto fresh = record.value_or(LibraryCacheRecord{});
        if (fresh.icon.empty())
            if (const auto bytes = Http::Get(url, stop, LibraryCache::MaxIcon); bytes && Ps2Cover::IsJpeg(*bytes))
                fresh.icon.assign(bytes->begin(), bytes->end());
        if (named && fresh.name.empty())
            if (const auto info = Http::Get(X360Cover::InfoUrl(title), stop, 256 * 1024)) {
                const auto json = nlohmann::json::parse(*info, nullptr, false);
                if (json.is_object() && json.contains("title") && json["title"].is_object() && json["title"].contains("full") &&
                    json["title"]["full"].is_string())
                    fresh.name = Utf8ToUtf16(X360Cover::CleanName(json["title"]["full"].get<std::string>()));
            }
        if (stop.stop_requested() || (fresh.icon.empty() && fresh.name.empty())) return record;
        fresh.display_version = Utf8ToUtf16(title);
        cache.Store(key, 0, 0, fresh);
        return fresh;
    } catch (...) { return record; }
}

std::optional<LibraryCacheRecord> ReadGow3Cover(const std::filesystem::path& root, const LibraryEntry& entry,
                                                const LibraryCache& cache, const MetadataOptions& options) {
    // The picture the dump carries for the PS4's own menu, kept so a drive that is out still has one.
    const auto stamp = IsStoragePath(entry.launch_path) ? 0 : LibraryCache::StampFor(root / entry.relative_path);
    const auto key = "gow3-cover:" + entry.launch_path;
    auto record = cache.Load(key, stamp, 0, true);
    if (!record && !options.cache_only) {
        try {
            if (const auto dump = ResolveDirectGow3Dump(IsStoragePath(entry.launch_path) ? entry.launch_path :
                    Utf16ToUtf8((root / entry.relative_path).wstring())); !dump.empty()) {
                LibraryCacheRecord fresh;
                fresh.name = entry.name;
                const wchar_t* from = nullptr;
                for (const auto* name : CoverPicture::Candidates) {
                    const auto file = (std::filesystem::path{dump} / name).lexically_normal().make_preferred();
                    fresh.icon = CoverPicture::Fit(ReadPicture(file), LibraryCache::MaxIcon);
                    if (!fresh.icon.empty()) { from = name; break; }
                }
                static std::atomic<int> reported{};
                if (from || reported.fetch_add(1) < 3)
                    WriteDiag(std::string{"GoW3: cover "} + (from ? "read from " + Utf16ToUtf8(from) + ", " +
                          std::to_string(fresh.icon.size()) + " bytes" : std::string{"not found in the game folder"}));
                if (from) {
                    cache.Store(key, stamp, 0, fresh);
                    record = std::move(fresh);
                }
            } else {
                static std::atomic<int> silent{};
                if (silent.fetch_add(1) < 3) WriteDiag("GoW3: cover, the game folder did not answer");
            }
        } catch (...) { /* No cover; asked again next time. */ }
    }
    return record;
}

/// A console's box art names (classic_cover_lookup.h), read once a session and kept for a week on disk.
/// Null without a connection or an answer; asked again next time.
std::shared_ptr<const std::vector<std::string>> ClassicCoverIndex(std::string_view repository, std::stop_token stop) {
    static std::mutex mutex;
    static std::map<std::string, std::shared_ptr<const std::vector<std::string>>, std::less<>> indexes;
    std::lock_guard lock{mutex};
    if (const auto found = indexes.find(repository); found != indexes.end()) return found->second;
    const auto folder = Http::CacheFolder() / L"classic-covers";
    std::error_code ec;
    std::filesystem::create_directories(folder, ec);
    const std::string name{repository};
    constexpr int week = 7 * 24 * 60;
    const auto top = Http::GetCached(ClassicCover::RootTreeUrl(repository), folder / (name + ".root.json"), week, stop);
    if (!top || stop.stop_requested()) return nullptr;
    const auto sha = ClassicCover::FolderSha(*top);
    if (sha.empty()) return nullptr;
    const auto tree = Http::GetCached(ClassicCover::TreeUrl(repository, sha), folder / (name + ".boxarts.json"), week, stop);
    if (!tree || stop.stop_requested()) return nullptr;
    auto names = std::make_shared<const std::vector<std::string>>(ClassicCover::PictureNames(*tree));
    if (names->empty()) return nullptr;
    indexes.emplace(name, names);
    return names;
}

/// A classic game's cover: its box art from libretro's thumbnails, found by its file's name and kept;
/// without one, the moment it was left (the state saved on exit), read fresh every time.
void ReadClassicCover(const std::filesystem::path& root, LibraryEntry& entry, const LibraryCache& cache,
                      const MetadataOptions& options, std::stop_token stop) {
    if (!options.icons) return;
    const auto* info = Classic::ForMediaPath(entry.launch_path.empty() ? entry.relative_path.generic_string() : entry.launch_path);
    if (!info) return;
    const auto key = "classic-cover:" + entry.launch_path;
    const auto stamp = IsStoragePath(entry.launch_path) ? 0 : LibraryCache::StampFor(root / entry.relative_path);
    if (auto record = cache.Load(key, stamp, 0, true); record && !record->icon.empty()) {
        entry.icon = std::move(record->icon);
        return;
    }
    if (!options.cache_only && !stop.stop_requested()) try {
        // The game's name as its file gives it, without the console a name may carry (".gc", ".ps1").
        const auto encoded = entry.relative_path.filename().stem().u8string();
        std::string stem{encoded.begin(), encoded.end()};
        for (const std::string_view tag : {".gc", ".wii", ".psp", ".ps1", ".psx", ".dc"})
            if (stem.size() > tag.size() && Classic::Lower(stem).ends_with(tag)) { stem.resize(stem.size() - tag.size()); break; }
        std::vector<std::string_view> repositories{ClassicCover::Repository(info->system)};
        if (info->system == Classic::System::GameCube) {
            // A GameCube / Wii file names its console only sometimes: the one it names, else both.
            const auto path = Classic::Lower(entry.launch_path);
            const bool wii = Classic::IsWiiDisc(entry.launch_path, {});
            if (wii) repositories = {ClassicCover::Repository(info->system, true)};
            else if (!path.ends_with(".gc.iso")) repositories.push_back(ClassicCover::Repository(info->system, true));
        }
        for (const auto repository : repositories) {
            if (stop.stop_requested()) break;
            const auto names = ClassicCoverIndex(repository, stop);
            if (!names) continue;
            const auto picture = ClassicCover::BestPicture(*names, stem);
            if (picture.empty()) continue;
            auto bytes = Http::Get(ClassicCover::PictureUrl(repository, picture), stop, LibraryCache::MaxIcon);
            if (!bytes || stop.stop_requested() || !ClassicCover::IsPng(*bytes)) continue;
            LibraryCacheRecord fresh;
            fresh.icon.assign(bytes->begin(), bytes->end());
            cache.Store(key, stamp, 0, fresh);
            entry.icon = std::move(fresh.icon);
            return;
        }
    } catch (...) { /* A missing cover is no error, and is asked for again next time. */ }
    if (const auto cover = NativeClassicCover(entry.launch_path); !cover.empty()) entry.icon.assign(cover.begin(), cover.end());
}
} // namespace

namespace {
/// The repositories a classic game's box art may be in: its console's, both for a GameCube disc that
/// does not say which.
std::vector<std::string_view> CoverRepositories(const Classic::SystemInfo& info, std::string_view launch_path) {
    std::vector<std::string_view> repositories{ClassicCover::Repository(info.system)};
    if (info.system == Classic::System::GameCube) {
        if (Classic::IsWiiDisc(launch_path, {})) repositories = {ClassicCover::Repository(info.system, true)};
        else if (!Classic::Lower(std::string{launch_path}).ends_with(".gc.iso")) repositories.push_back(ClassicCover::Repository(info.system, true));
    }
    return repositories;
}
std::vector<std::pair<std::string_view, std::string>> CoverChoiceList(std::string_view launch_path, std::string_view query, std::stop_token stop) {
    std::vector<std::pair<std::string_view, std::string>> list;
    const auto* info = Classic::ForMediaPath(launch_path);
    if (!info) return list;
    for (const auto repository : CoverRepositories(*info, launch_path)) {
        const auto names = ClassicCoverIndex(repository, stop);
        if (!names) continue;
        for (auto& name : ClassicCover::Candidates(*names, query)) list.emplace_back(repository, std::move(name));
    }
    if (list.size() > 12) list.resize(12);
    return list;
}
} // namespace

std::vector<std::string> ClassicCoverChoices(std::string_view launch_path, std::string_view query, std::stop_token stop) {
    std::vector<std::string> names;
    try { for (auto& [repository, name] : CoverChoiceList(launch_path, query, stop)) names.push_back(std::move(name)); } catch (...) {}
    return names;
}

std::optional<std::string> ClassicCoverChoice(std::string_view launch_path, std::string_view query, std::size_t index, std::stop_token stop) {
    try {
        const auto list = CoverChoiceList(launch_path, query, stop);
        if (index >= list.size()) return std::nullopt;
        auto bytes = Http::Get(ClassicCover::PictureUrl(list[index].first, list[index].second), stop, LibraryCache::MaxIcon);
        if (!bytes || !ClassicCover::IsPng(*bytes)) return std::nullopt;
        return std::string{bytes->begin(), bytes->end()};
    } catch (...) { return std::nullopt; }
}

std::vector<unsigned char> ReadForeignCover(const std::filesystem::path& root, LibraryEntry entry,
                                            const LibraryCache& cache, bool cache_only, std::stop_token stop) {
    const MetadataOptions options{.icons = true, .cache_only = cache_only};
    const auto media = ClassifyMediaPath(entry.launch_path);
    if (media == MediaKind::PS2Disc) { ReadPs2Cover(root, entry, cache, options, stop); return std::move(entry.icon); }
    if (IsXbox360Media(media)) {
        auto art = ReadX360Cover(entry.disc_serial, false, cache, options, stop);
        return art ? std::move(art->icon) : std::vector<unsigned char>{};
    }
    if (media == MediaKind::ClassicRom) { ReadClassicCover(root, entry, cache, options, stop); return std::move(entry.icon); }
    if (media != MediaKind::NativePortExecutable) return {};
    auto record = ReadGow3Cover(root, entry, cache, options);
    return record ? std::move(record->icon) : std::vector<unsigned char>{};
}

void ReadLibraryMetadata(const std::filesystem::path& root, std::vector<LibraryEntry>& entries,
                         const LibraryCache& cache, MetadataOptions options, std::stop_token stop) {
    Content::Catalog catalog; Content::DefaultStore().Load(catalog);
    const auto language = static_cast<std::uint32_t>(options.language);
    // NACP::GetLanguageEntry reads the title in Eden's system language, so each title is read in
    // the language its game will run in (PickNacpLanguage, as the boot does). Only one metadata
    // worker runs at a time and the guest is not running, so setting it here races with nothing.
    Settings::values.language_index = options.language;
    // Core construction provides the loader's filesystem services. Initialize would reserve
    // guest DRAM and start timing; metadata does not need either.
    std::unique_ptr<Core::System> system;
    bool have_keys = false;
    for (auto& entry : entries) {
        if (stop.stop_requested()) break;
        const auto media = ClassifyMediaPath(entry.launch_path);
        if(media==MediaKind::PS2Disc){
            ReadPs2Cover(root,entry,cache,options,stop);
            continue;
        }
        if (IsXbox360Media(media)) {
            entry.developer = L"Xbox 360";
            const auto stamp = IsStoragePath(entry.launch_path) ? 0 : LibraryCache::StampFor(root / entry.relative_path);
            const auto key = "x360:" + entry.launch_path;
            // A package says its own name and picture. Of a disc or a .xex only the title id is readable:
            // ReadX360Cover looks the rest up.
            auto record = cache.Load(key, stamp, language, options.icons);
            if (!record && !options.cache_only) {
                try {
                    const auto file = IsStoragePath(entry.launch_path) ?
                        std::filesystem::path{ResolveDirectExternalGame(entry.launch_path)} : root / entry.relative_path;
                    LibraryCacheRecord fresh;
                    if (const auto package = file.empty() ? std::nullopt : X360::ReadPackage(file, X360::ContentLanguage())) {
                        fresh.name = Utf8ToUtf16(package->name.empty() ? package->game : package->name);
                        fresh.icon.assign(package->icon.begin(), package->icon.end());
                        fresh.display_version = Utf8ToUtf16(X360::TitleHex(package->title.id));
                    } else if (const auto title = file.empty() ? std::nullopt : X360::ReadTitle(file)) {
                        fresh.display_version = Utf8ToUtf16(X360::TitleHex(title->id));
                    }
                    if (!fresh.display_version.empty()) {
                        cache.Store(key, stamp, language, fresh);
                        record = std::move(fresh);
                    }
                } catch (...) { /* The file name stays; asked again next time. */ }
                entry.title_loaded = true;
            }
            if (record) {
                entry.disc_serial = Utf16ToUtf8(record->display_version);
                if (options.icons) {
                    // The box art is larger than the picture a package carries, which stays for a game
                    // the archive does not have. Only a disc or a .xex needs the name.
                    const bool named = record->name.empty();
                    if (auto art = ReadX360Cover(entry.disc_serial, named, cache, options, stop)) {
                        if (!art->icon.empty()) record->icon = std::move(art->icon);
                        if (named && !art->name.empty()) {
                            record->name = std::move(art->name);
                            if (!options.cache_only) {
                                auto kept = *record;
                                kept.icon.clear(); // Its own record has it.
                                cache.Store(key, stamp, language, kept);
                            }
                        }
                    }
                }
                if (!record->name.empty()) entry.name = std::move(record->name);
                if (options.icons) entry.icon = std::move(record->icon);
                entry.title_loaded = true;
            }
            continue;
        }
        if (IsForeignMedia(media)) {
            entry.program_id = 0;
            entry.build_id = {};
            entry.display_version.clear();
            entry.icon.clear();
            if (media == MediaKind::NativePortExecutable) {
                SetCatalogPlatform(entry, media);
                if (!options.icons) continue;
                auto record = ReadGow3Cover(root, entry, cache, options);
                if (record) entry.icon = std::move(record->icon);
                continue;
            }
            if (media == MediaKind::ClassicRom) {
                SetCatalogPlatform(entry, media); // The console's name; the file's is the game's.
                ReadClassicCover(root, entry, cache, options, stop); // Its box art, or where it was left.
                continue;
            }
            entry.developer.clear();
            entry.title_loaded = true;
            continue; // Never open a foreign image in the Eden loader or its metadata cache.
        }
        const auto stamp = IsStoragePath(entry.launch_path) ? 0 : LibraryCache::StampFor(root / entry.relative_path);
        // A record stays valid until its own game's updates/DLC change, not anyone else's.
        if (auto record = cache.Load(entry.launch_path, stamp, language, options.icons);
            record && record->content == ContentStamp(catalog, record->program_id)) {
            Apply(entry, std::move(*record), options.icons);
            continue;
        }
        if (options.cache_only) continue;
        if (!system) {
            system = std::make_unique<Core::System>();
            system->SetContentProvider(std::make_unique<FileSys::ContentProviderUnion>());
            system->SetFilesystem(MakeUwpFilesystem());
            have_keys = HasUsableHeaderKey();
            if (have_keys) system->GetFileSystemController().CreateFactories(*system->GetFilesystem());
        }
        // A clean install has no user keys yet. Keep placeholders until the file manager imports
        // them, rather than constructing NCA readers with a zero XTS key.
        if (!have_keys && entry.relative_path.extension() != L".nro") continue;
        // From here on a failure is final for this session: the background fill must move on.
        entry.title_loaded = true;
        try {
            const auto path = (root / entry.relative_path).u8string();
            const auto file = system->GetFilesystem()->OpenFile(entry.launch_path.empty() ?
                std::string{reinterpret_cast<const char*>(path.data()), path.size()} : entry.launch_path,
                FileSys::OpenMode::Read);
            auto loader = Loader::GetLoader(*system, file);
            if (!loader) continue;
            LibraryCacheRecord record;
            FileSys::NACP control;
            const bool have_control = loader->ReadControlData(control) == Loader::ResultStatus::Success;
            Settings::values.language_index =
                have_control ? PickNacpLanguage(options.language, control) : options.language;
            std::string title;
            if (loader->ReadTitle(title) == Loader::ResultStatus::Success && !title.empty())
                record.name = winrt::to_hstring(title).c_str();
            if (have_control) {
                record.developer = winrt::to_hstring(control.GetDeveloperName()).c_str();
                record.display_version = winrt::to_hstring(control.GetVersionString()).c_str();
            }
            if (loader->ReadIcon(record.icon) != Loader::ResultStatus::Success ||
                record.icon.size() > LibraryCache::MaxIcon)
                record.icon.clear();
            bool cacheable = true;
            if (loader->ReadProgramId(record.program_id) == Loader::ResultStatus::Success &&
                entry.relative_path.extension() != L".nro")
            {
                FileSys::ManualContentProvider selected;
                const auto resolved = Content::ResolveLaunchContent(*system->GetFilesystem(), entry.launch_path, selected, false, stop);
                // A refusal (a USB unplugged, a cancelled fill, requirements) can clear without the
                // game's content stamp changing, so it is shown but read again next time.
                cacheable = resolved.error == Content::Error::None;
                if (resolved.error == Content::Error::None) {
                    record.build_id = resolved.build_id;
                    if (resolved.application) record.display_version = winrt::to_hstring(resolved.display_version).c_str();
                } else record.display_version.clear();
            }
            else
                record.program_id = 0;
            record.content = ContentStamp(catalog, record.program_id);
            LOG_INFO(Frontend, "Library metadata: title '{}', icon {} bytes", title, record.icon.size());
            if (cacheable) cache.Store(entry.launch_path, stamp, language, record);
            Apply(entry, std::move(record), options.icons);
        } catch (const std::exception&) {
            // Missing keys/control data or an unreadable dump keeps filename
            // and placeholder; one entry must not take down the whole library.
        } catch (const winrt::hresult_error&) {}
    }
    // The name and cover the player chose in the Portal win over the game's own.
    try {
        const auto folder = Overrides::Folder(Common::FS::GetEdenPath(Common::FS::EdenPath::EdenDir));
        if (std::error_code ec; std::filesystem::is_directory(folder, ec))
            for (auto& entry : entries) {
                if (const auto name = Overrides::Name(folder, entry.launch_path)) {
                    entry.name = Utf8ToUtf16(*name);
                    entry.title_loaded = true;
                }
                if (options.icons)
                    if (const auto cover = Overrides::Cover(folder, entry.launch_path)) entry.icon.assign(cover->begin(), cover->end());
            }
    } catch (...) {}
    Settings::values.language_index = options.language;
}
}
