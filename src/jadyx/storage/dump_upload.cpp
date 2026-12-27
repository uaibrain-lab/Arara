// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/storage/dump_upload.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <fstream>
#include <iterator>
#include <mutex>
#include <set>
#include <stdexcept>
#include <nlohmann/json.hpp>
#include <openssl/rand.h>
#include "jadyx/library/gow3_dump.h"
#include "jadyx/library/x360_content.h"
#include "jadyx/storage/storage_location.h"
#ifdef _WIN32
#include <windows.h>
#include <fileapifromapp.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace Jadyx {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;
using Clock = std::chrono::steady_clock;
/// A browser that vanished stops holding the other uploads after this long.
constexpr auto IdleLimit = std::chrono::seconds{60};
/// Between two writes of the progress while whole small files arrive; a file left part way is always
/// recorded. A restart asks again for those
/// after the last one, which are thousands in a dump and were costing more than their own bytes.
constexpr auto CheckpointEvery = std::chrono::seconds{1};
constexpr std::uint64_t CheckpointBytes = 1u << 20;

fs::path Native(const std::string& path) { return fs::path{std::u8string{path.begin(), path.end()}}; }

std::string Lower(std::string text) {
    for (auto& c : text) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return text;
}

/// Writes through to the disk: what a checkpoint confirms is really there.
class Output {
public:
#ifdef _WIN32
    Output(const fs::path& path, bool truncate) {
        CREATEFILE2_EXTENDED_PARAMETERS parameters{};
        parameters.dwSize = sizeof(parameters);
        parameters.dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
        handle = CreateFile2FromAppW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, truncate ? CREATE_ALWAYS : OPEN_ALWAYS, &parameters);
        if (handle == INVALID_HANDLE_VALUE) throw std::runtime_error{"disk"};
    }
    ~Output() { CloseHandle(handle); }
    /// Drops whatever an interrupted request left past the confirmed offset.
    void Continue(std::uint64_t offset) {
        LARGE_INTEGER size{}, position{};
        position.QuadPart = static_cast<LONGLONG>(offset);
        if (!GetFileSizeEx(handle, &size) || static_cast<std::uint64_t>(size.QuadPart) < offset ||
            !SetFilePointerEx(handle, position, nullptr, FILE_BEGIN) || !SetEndOfFile(handle)) throw std::runtime_error{"disk"};
    }
    void Write(const char* bytes, std::size_t length) {
        while (length) {
            DWORD written{};
            const auto count = static_cast<DWORD>((std::min)(length, std::size_t{1} << 20));
            if (!WriteFile(handle, bytes, count, &written, nullptr) || !written) throw std::runtime_error{"disk"};
            bytes += written; length -= written;
        }
    }
    void Flush() { if (!FlushFileBuffers(handle)) throw std::runtime_error{"disk"}; }
private:
    HANDLE handle{INVALID_HANDLE_VALUE};
#else
    Output(const fs::path& path, bool truncate) {
        handle = ::open(path.c_str(), O_WRONLY | O_CREAT | (truncate ? O_TRUNC : 0), 0644);
        if (handle < 0) throw std::runtime_error{"disk"};
    }
    ~Output() { ::close(handle); }
    void Continue(std::uint64_t offset) {
        const auto size = ::lseek(handle, 0, SEEK_END);
        if (size < 0 || static_cast<std::uint64_t>(size) < offset || ::ftruncate(handle, static_cast<off_t>(offset)) ||
            ::lseek(handle, static_cast<off_t>(offset), SEEK_SET) < 0) throw std::runtime_error{"disk"};
    }
    void Write(const char* bytes, std::size_t length) {
        while (length) {
            const auto written = ::write(handle, bytes, length);
            if (written <= 0) throw std::runtime_error{"disk"};
            bytes += written; length -= static_cast<std::size_t>(written);
        }
    }
    void Flush() { if (::fsync(handle)) throw std::runtime_error{"disk"}; }
private:
    int handle{-1};
#endif
public:
    Output(const Output&) = delete;
    Output& operator=(const Output&) = delete;
};

/// Replaces `target` in one step: a crash leaves the old text or the new one.
void Replace(const fs::path& target, const std::string& text) {
    auto temporary = target;
    temporary += ".tmp";
    { Output out{temporary, true}; out.Write(text.data(), text.size()); out.Flush(); }
#ifdef _WIN32
    if (!ReplaceFileFromAppW(target.c_str(), temporary.c_str(), nullptr, 0, nullptr, nullptr) &&
        !MoveFileFromAppW(temporary.c_str(), target.c_str())) throw std::runtime_error{"disk"};
#else
    fs::rename(temporary, target);
#endif
}

/// Moves the finished folder; never over one that is already there.
bool MoveFolder(const fs::path& from, const fs::path& to) {
#ifdef _WIN32
    return MoveFileFromAppW(from.c_str(), to.c_str()) != 0;
#else
    std::error_code ec;
    if (fs::exists(to, ec)) return false;
    fs::rename(from, to, ec);
    return !ec;
#endif
}

std::string Id() {
    std::array<unsigned char, 16> bytes{};
    if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1) throw std::runtime_error{"random"};
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    for (const auto byte : bytes) { result += hex[byte >> 4]; result += hex[byte & 15]; }
    return result;
}

std::uint64_t Free(const fs::path& path) {
    std::error_code ec;
    const auto space = fs::space(path, ec);
    return ec ? 0 : space.available;
}

bool ValidComponent(const std::string& name) {
    if (name.empty() || name.size() > 120 || name == "." || name == ".." || name.back() == '.' || name.back() == ' ') return false;
    for (const unsigned char c : name)
        if (c < 32 || std::string_view{"\\:<>\"|?*"}.find(static_cast<char>(c)) != std::string_view::npos) return false;
    const auto lower = Lower(name);
    const auto stem = lower.substr(0, lower.find('.'));
    return !(stem == "con" || stem == "prn" || stem == "aux" || stem == "nul" ||
             (stem.size() == 4 && (stem.starts_with("com") || stem.starts_with("lpt")) && stem[3] >= '0' && stem[3] <= '9'));
}

/// The engine reads plain ELF files and decrypted SELF files (gow3_xboxteste prepare_game.cpp).
bool ReadableExecutable(const fs::path& path) {
    std::ifstream in{path, std::ios::binary};
    std::array<unsigned char, 32> header{};
    if (!in.read(reinterpret_cast<char*>(header.data()), header.size())) return false;
    if (std::equal(header.begin(), header.begin() + 4, "\x7f" "ELF")) return true;
    constexpr std::array<unsigned char, 4> self{0x4f, 0x15, 0x3d, 0x1d};
    if (!std::equal(self.begin(), self.end(), header.begin())) return false;
    const unsigned count = header[24] | header[25] << 8;
    bool blocks = false;
    for (unsigned i = 0; i < count; ++i) {
        std::array<unsigned char, 32> segment{};
        if (!in.read(reinterpret_cast<char*>(segment.data()), segment.size())) return false;
        const unsigned flags = segment[0] | segment[1] << 8;
        if (!(flags & 0x800)) continue;
        if (flags & 10) return false; // Encrypted or compressed.
        blocks = true;
    }
    return blocks;
}

constexpr std::array<std::string_view, 4> Required{"sce_sys/param.sfo", "eboot.bin", "sce_module/libc.prx",
                                                   "sce_module/libSceFios2.prx"};
} // namespace

bool IsPackageDump(const std::vector<DumpFile>& files) {
    const DumpFile* package{};
    for (const auto& file : files)
        if (file.path.find('/') == std::string::npos) {
            if (package || !file.length) return false;
            package = &file;
        }
    return package && files.size() > 1 && std::all_of(files.begin(), files.end(), [&](const DumpFile& file) {
        return &file == package || (file.path.starts_with(package->path + ".data/Data") && file.length &&
                                    file.path.find('/', package->path.size() + 6) == std::string::npos);
    });
}

namespace {
/// The console folders a disc in several files goes to, as the library tells them apart.
constexpr std::array<std::string_view, 4> DiscConsoles{"ps1", "dreamcast", "saturn", "pcecd"};
/// A disc's list of its files is small: a .cue of 99 tracks is a few kilobytes.
constexpr std::uint64_t DiscListMax = 1u << 20;

std::string_view Extension(std::string_view lower) {
    const auto dot = lower.rfind('.');
    return dot == std::string_view::npos ? std::string_view{} : lower.substr(dot);
}
bool DiscList(std::string_view lower) {
    const auto ext = Extension(lower);
    return ext == ".cue" || ext == ".gdi" || ext == ".m3u" || ext == ".ccd";
}
bool DiscTrack(std::string_view lower) {
    const auto ext = Extension(lower);
    return ext == ".bin" || ext == ".img" || ext == ".sub" || ext == ".iso" || ext == ".raw" || ext == ".wav";
}
/// "<console>/<game>/<file>": the three parts, or false.
bool DiscParts(const std::string& path, std::string& console, std::string& game, std::string& name) {
    const auto first = path.find('/');
    if (first == std::string::npos) return false;
    const auto second = path.find('/', first + 1);
    if (second == std::string::npos || path.find('/', second + 1) != std::string::npos) return false;
    console = path.substr(0, first);
    game = path.substr(first + 1, second - first - 1);
    name = path.substr(second + 1);
    return true;
}
/// Each list of the disc, read back from the folder, names only files that came with it.
bool DiscSetWhole(const fs::path& data, const std::vector<DumpFile>& files) {
    std::set<std::string> names;
    std::string console, game, name;
    for (const auto& file : files)
        if (DiscParts(file.path, console, game, name)) names.insert(Lower(name));
    for (const auto& file : files) {
        if (!DiscParts(file.path, console, game, name) || !DiscList(Lower(name))) continue;
        std::ifstream in{data / Native(file.path), std::ios::binary};
        const std::string text{std::istreambuf_iterator<char>{in}, std::istreambuf_iterator<char>{}};
        if (!in.eof() && in.fail()) return false;
        if (!DiscListMissing(name, text, names).empty()) return false;
    }
    return true;
}
} // namespace

bool IsDiscSet(const std::vector<DumpFile>& files) {
    if (files.empty()) return false;
    std::string console, game, name, first_console, first_game;
    bool list = false, gdi = false;
    for (const auto& file : files) {
        if (!DiscParts(file.path, console, game, name) || !file.length) return false;
        if (first_console.empty()) { first_console = console; first_game = game; }
        else if (console != first_console || game != first_game) return false;
        const auto lower = Lower(name);
        if (DiscList(lower)) {
            if (file.length > DiscListMax) return false;
            list = true;
            gdi = gdi || Extension(lower) == ".gdi";
        } else if (!DiscTrack(lower)) return false;
    }
    if (std::find(DiscConsoles.begin(), DiscConsoles.end(), first_console) == DiscConsoles.end()) return false;
    // A .gdi is the Dreamcast's own list.
    return list && (!gdi || first_console == "dreamcast");
}

std::vector<std::string> DiscListMissing(std::string_view list_name, std::string_view text,
                                         const std::set<std::string>& names) {
    std::vector<std::string> wanted;
    const auto lower_name = Lower(std::string{list_name});
    const auto ext = Extension(lower_name);
    const auto trim = [](std::string_view line) {
        while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) line.remove_prefix(1);
        while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) line.remove_suffix(1);
        return line;
    };
    // A name in quotes, or the first word of what is left.
    const auto take = [](std::string_view rest) {
        if (!rest.empty() && rest.front() == '"') {
            const auto end = rest.find('"', 1);
            return std::string{end == std::string_view::npos ? rest.substr(1) : rest.substr(1, end - 1)};
        }
        return std::string{rest.substr(0, rest.find_first_of(" \t"))};
    };
    if (ext == ".ccd") {
        const auto stem = std::string{list_name.substr(0, list_name.rfind('.'))};
        wanted.push_back(stem + ".img");
    } else {
        std::size_t line_number = 0;
        for (std::size_t start = 0; start <= text.size();) {
            const auto end = text.find('\n', start);
            auto line = trim(text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start));
            start = end == std::string_view::npos ? text.size() + 1 : end + 1;
            if (line.empty()) continue;
            ++line_number;
            if (ext == ".m3u") {
                if (line.front() != '#') wanted.push_back(std::string{line});
            } else if (ext == ".cue") {
                const auto upper = [](std::string_view word) { std::string out{word}; for (auto& c : out) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A'); return out; };
                if (line.size() > 5 && upper(line.substr(0, 5)) == "FILE " ) wanted.push_back(take(trim(line.substr(5))));
            } else if (ext == ".gdi" && line_number > 1) {
                // "<track> <lba> <type> <sector size> <file> <offset>": the file is the fifth field.
                for (int field = 0; field < 4 && !line.empty(); ++field) {
                    line = trim(line.substr(std::min(line.size(), line.find_first_of(" \t"))));
                }
                if (!line.empty()) wanted.push_back(take(line));
            }
        }
        if (ext != ".gdi" && wanted.empty()) wanted.push_back(std::string{list_name}); // Names nothing: not a list.
    }
    std::vector<std::string> missing;
    for (auto& file : wanted) {
        // Beside the list only: a name with a folder in it, or one not sent, is missing.
        if (file.empty() || file.find_first_of("/\\") != std::string::npos || !names.contains(Lower(file)))
            missing.push_back(file);
    }
    return missing;
}

std::string PlanDump(std::vector<DumpFile>& files) {
    if (files.empty()) return "dump_files";
    if (files.size() > DumpUpload::MaxFiles) return "dump_limit";
    std::set<std::string> names, folders;
    std::uint64_t total{};
    for (const auto& file : files) {
        if (file.path.empty() || file.path.size() > 400) return "dump_path";
        try { if (Native(file.path).native().size() > 110) return "dump_path"; } catch (...) { return "dump_path"; }
        for (std::size_t begin = 0;;) {
            const auto slash = file.path.find('/', begin);
            if (!ValidComponent(file.path.substr(begin, slash == std::string::npos ? slash : slash - begin))) return "dump_path";
            if (slash == std::string::npos) break;
            folders.insert(Lower(file.path.substr(0, slash)));
            begin = slash + 1;
        }
        if (!names.insert(Lower(file.path)).second) return "dump_path";
        if (file.length > NspUpload::MaxLength || (total += file.length) > NspUpload::MaxLength) return "dump_limit";
    }
    // "data" cannot be a file and a folder.
    for (const auto& folder : folders) if (names.contains(folder)) return "dump_path";
    if (IsDiscSet(files)) { // The lists first: what they name is checked as soon as they are whole.
        std::stable_sort(files.begin(), files.end(), [](const auto& a, const auto& b) {
            const bool left = DiscList(Lower(a.path)), right = DiscList(Lower(b.path));
            return left != right ? left : a.path < b.path;
        });
        return {};
    }
    if (IsPackageDump(files)) { // The package first: it says what the game is and how much data it has.
        std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return a.path < b.path; });
        return {};
    }
    const auto rank = [](const DumpFile& file) {
        const auto lower = Lower(file.path);
        for (std::size_t i = 0; i < Required.size(); ++i) if (lower == Lower(std::string{Required[i]})) return i;
        return Required.size();
    };
    std::stable_sort(files.begin(), files.end(), [&](const auto& a, const auto& b) {
        const auto left = rank(a), right = rank(b);
        return left != right ? left < right : a.path < b.path;
    });
    if (files.size() < Required.size()) return "dump_files";
    for (std::size_t i = 0; i < Required.size(); ++i) if (rank(files[i]) != i || !files[i].length) return "dump_files";
    if (files[0].length > 65536) return "dump_files";
    return {};
}

struct DumpUpload::Impl {
    fs::path games, folder; ///< The manifest and the progress always stay in internal storage.
    mutable std::mutex mutex;
    std::mutex operation;
    std::vector<DumpFile> files;
    std::vector<std::uint64_t> before; ///< Bytes of the files that come first.
    std::string id, phase{"idle"}, error;
    bool developer{}, available{}, writing{};
    std::uint64_t index{}, offset{}, total{}, live{};
    Clock::time_point touched{}, checkpoint{};
    bool unsaved{}; ///< The progress on disk is behind what arrived.
    std::stop_source cancellation;

    fs::path Games() const { return developer ? DeveloperGames() : games; }
    fs::path Data() const {
        return (developer ? DeveloperFiles() / L"Jadyx" / L"transfers" / L"dump" : folder) / L"data";
    }
    bool Package() const { return IsPackageDump(files); }
    bool Disc() const { return IsDiscSet(files); }
    /// "<console>/<game>", where a disc in several files goes under the games.
    fs::path DiscFolder() const {
        const auto& path = files.front().path;
        return Native(path.substr(0, path.rfind('/')));
    }
    /// Where the console keeps such a game: "<title>/<type>" under the games.
    fs::path PackageFolder(const X360::Package& package) const {
        constexpr char hex[] = "0123456789ABCDEF";
        std::string type(8, '0');
        for (int i = 7, value = static_cast<int>(package.type); i >= 0; --i, value >>= 4) type[static_cast<std::size_t>(i)] = hex[value & 15];
        return Games() / X360::TitleHex(package.title.id) / type;
    }
    bool Pending() const { return !id.empty() && phase != "complete"; }
    bool Active() const {
        return writing || phase == "ready" || phase == "validating" ||
               (phase == "receiving" && Clock::now() - touched < IdleLimit);
    }
    void Adopt(std::vector<DumpFile> next) {
        files = std::move(next);
        before.assign(1, 0);
        for (const auto& file : files) before.push_back(before.back() + file.length);
        total = before.back();
    }
    void SaveProgress() {
        Replace(folder / L"progress.json", Json{{"id", id}, {"index", index}, {"offset", offset}}.dump());
        checkpoint = Clock::now();
        unsaved = false;
    }
    /// When the upload stops for a while. Failing only means more to send again.
    void KeepProgress() { if (unsaved) try { SaveProgress(); } catch (...) {} }
    void Clear() {
        files.clear(); before.clear();
        id.clear(); error.clear(); phase = "idle";
        index = offset = total = live = 0;
        unsaved = false;
    }
    void Forget() {
        std::error_code ec;
        fs::remove(folder / L"manifest.json", ec);
        fs::remove(folder / L"progress.json", ec);
        fs::remove_all(Data(), ec);
    }
    /// Empty files need no request of their own.
    void SkipEmpty() {
        while (index < files.size() && !files[index].length) {
            const auto path = Data() / Native(files[index].path);
            fs::create_directories(path.parent_path());
            Output{path, true}.Flush();
            ++index;
        }
    }
    void Recover() {
        std::error_code ec;
        fs::create_directories(folder, ec);
        try {
            std::ifstream in{folder / L"manifest.json", std::ios::binary};
            if (!in) return;
            const auto json = Json::parse(in);
            std::vector<DumpFile> saved;
            for (const auto& file : json.at("files")) saved.push_back({file.at(0).get<std::string>(), file.at(1).get<std::uint64_t>()});
            if (json.at("version") != 1 || !PlanDump(saved).empty()) throw std::runtime_error{"manifest"};
            developer = json.at("destination") == "developer";
            Adopt(std::move(saved));
            id = json.at("id").get<std::string>();
            phase = "paused";
            // D: is erased when its size changes; the dump then starts over.
            if (!fs::is_directory(Data(), ec)) throw std::runtime_error{"data"};
            try {
                std::ifstream progress{folder / L"progress.json", std::ios::binary};
                const auto at = Json::parse(progress);
                const auto i = at.at("index").get<std::uint64_t>(), o = at.at("offset").get<std::uint64_t>();
                if (at.at("id") == id && i <= files.size() && (i == files.size() ? !o : o <= files[i].length)) { index = i; offset = o; }
            } catch (...) {} // Unreadable: ask for everything again rather than trust the sizes on disk.
            live = index < files.size() ? before[index] + offset : total;
        } catch (...) { Forget(); Clear(); developer = false; }
    }
};

DumpUpload::DumpUpload(fs::path games) : impl{std::make_unique<Impl>()} {
    impl->folder = games.parent_path() / "jadyx" / "transfers" / "dump";
    impl->games = std::move(games);
    impl->Recover();
}
DumpUpload::~DumpUpload() { Cancel(); }

DumpUploadStatus DumpUpload::Snapshot() const {
    DumpUploadStatus result;
    {
        std::lock_guard lock{impl->mutex};
        result = {.id = impl->id, .phase = impl->phase, .error = impl->error,
                  .destination = impl->developer ? "developer" : "internal", .index = impl->index, .offset = impl->offset,
                  .files = impl->files.size(), .length = impl->total, .received = impl->live,
                  .busy = impl->Active(), .available = impl->available};
        if (impl->index < impl->files.size()) result.path = impl->files[impl->index].path;
    }
    result.free_bytes = Free(impl->games);
    if (DeveloperStorageAvailable()) {
        result.developer_available = true;
        const auto space = Free(DeveloperFiles()), reserve = StorageReserveFor(DeveloperFiles());
        result.developer_free_bytes = space > reserve ? space - reserve : 0;
    }
    return result;
}
void DumpUpload::SetAvailable(bool enabled) { std::lock_guard lock{impl->mutex}; impl->available = enabled; }
bool DumpUpload::BlockForLocalOperation() {
    std::lock_guard lock{impl->mutex};
    if (impl->Active()) return false;
    impl->available = false;
    if (impl->phase == "receiving") impl->phase = "paused";
    return true;
}
void DumpUpload::Cancel() { impl->cancellation.request_stop(); }
void DumpUpload::Suspend() {
    Cancel();
    std::lock_guard operation{impl->operation};
    std::lock_guard lock{impl->mutex};
    impl->available = false;
    if (impl->Pending()) { impl->KeepProgress(); impl->phase = "paused"; }
}
void DumpUpload::Resume() {
    std::lock_guard operation{impl->operation};
    std::lock_guard lock{impl->mutex};
    impl->cancellation = std::stop_source{};
}

UploadResult DumpUpload::Create(std::vector<DumpFile> files, bool developer) {
    if (const auto error = PlanDump(files); !error.empty()) return {400, error};
    std::unique_lock operation{impl->operation, std::try_to_lock};
    if (!operation.owns_lock()) return {409, "busy"};
    std::lock_guard lock{impl->mutex};
    if (!impl->available || impl->cancellation.stop_requested() || impl->phase == "ready" || impl->phase == "validating") return {409, "busy"};
    try {
        if (impl->Pending()) {
            if (impl->files != files) return {409, "dump_other"};
            // A refused title or executable stays refused: the files are the same.
            if (impl->error.starts_with("dump_")) return {409, impl->error};
            impl->error.clear();
            impl->phase = impl->index == impl->files.size() ? "ready" : "receiving";
            impl->touched = Clock::now();
            return {200, {}};
        }
        if (developer && !DeveloperStorageAvailable()) return {409, "destination"};
        impl->Clear();
        impl->developer = developer;
        const auto games = impl->Games();
        fs::create_directories(games);
        if (IsDiscSet(files)) {
            const auto& path = files.front().path;
            if (fs::exists(games / Native(path.substr(0, path.rfind('/'))))) return {409, "dump_exists"};
        } else if (!IsPackageDump(files) && fs::exists(games / FolderName)) return {409, "exists"};
        impl->Forget(); // Nothing of an older upload may end up in this one.
        impl->Adopt(std::move(files));
        if (Free(games) < impl->total + StorageReserveFor(games)) { impl->Clear(); return {507, "space"}; }
        fs::create_directories(impl->Data());
        impl->id = Id();
        Json list = Json::array();
        for (const auto& file : impl->files) list.push_back({file.path, file.length});
        Replace(impl->folder / L"manifest.json", Json{{"version", 1}, {"id", impl->id},
            {"destination", developer ? "developer" : "internal"}, {"files", std::move(list)}}.dump());
        impl->SaveProgress();
        impl->phase = "receiving";
        impl->touched = Clock::now();
        return {201, {}};
    } catch (...) { impl->Forget(); impl->Clear(); return {507, "disk"}; }
}

UploadResult DumpUpload::Append(const std::string& id, std::uint64_t index, std::uint64_t offset, std::uint64_t length,
                                const UploadReader& reader) {
    std::unique_lock operation{impl->operation, std::try_to_lock};
    if (!operation.owns_lock()) return {409, "busy"};
    fs::path path;
    std::uint64_t size{};
    {
        std::lock_guard lock{impl->mutex};
        if (id.empty() || id != impl->id) return {404, "upload"};
        if (impl->phase != "receiving" || impl->cancellation.stop_requested()) return {409, "paused"};
        if (index != impl->index || offset != impl->offset) return {409, "offset"};
        size = impl->files[index].length;
        if (!length || length > NspUpload::MaxChunk || length > size - offset) return {400, "length"};
        path = impl->Data() / Native(impl->files[index].path);
        impl->writing = true;
    }
    const auto stop = impl->cancellation.get_token();
    std::string error;
    std::uint64_t written{};
    try {
        fs::create_directories(path.parent_path());
        Output out{path, offset == 0};
        out.Continue(offset);
        const bool complete = reader([&](const char* bytes, std::size_t count) {
            if (stop.stop_requested() || count > length - written) return false;
            out.Write(bytes, count);
            written += count;
            std::lock_guard lock{impl->mutex};
            impl->live += count;
            return true;
        });
        if (!complete || written != length) error = "interrupted";
        else out.Flush();
    } catch (...) { error = "disk"; }
    // The two files that decide everything are read as soon as they are whole.
    if (error.empty() && offset + length == size) {
        if (impl->Disc()) {
            // A list, once whole: everything it names must be among the files sent.
            std::string console, game, name;
            if (DiscParts(impl->files[index].path, console, game, name) && DiscList(Lower(name))) {
                std::set<std::string> names;
                for (const auto& file : impl->files) if (DiscParts(file.path, console, game, name)) names.insert(Lower(name));
                DiscParts(impl->files[index].path, console, game, name);
                std::ifstream in{path, std::ios::binary};
                const std::string text{std::istreambuf_iterator<char>{in}, std::istreambuf_iterator<char>{}};
                if (!DiscListMissing(name, text, names).empty()) error = "dump_disc";
            }
        } else if (index == 0 && impl->Package()) {
            const auto package = X360::ReadPackage(path);
            std::error_code ec;
            if (!package || package->kind != X360::Kind::Game || !package->split || package->data_files != impl->files.size() - 1) error = "dump_package";
            else if (fs::exists(impl->PackageFolder(*package) / Native(impl->files[0].path), ec)) error = "dump_exists";
        } else if (impl->Package()) {
        } else if (index == 0) {
            std::ifstream in{path, std::ios::binary};
            std::vector<unsigned char> sfo(static_cast<std::size_t>(size));
            if (!in.read(reinterpret_cast<char*>(sfo.data()), static_cast<std::streamsize>(size)) || !IsGow3TitleSfo(sfo)) error = "dump_title";
        } else if (index == 1 && !ReadableExecutable(path)) error = "dump_encrypted";
    }
    std::lock_guard lock{impl->mutex};
    impl->writing = false;
    impl->touched = Clock::now();
    if (error.empty()) {
        const auto old_index = impl->index, old_offset = impl->offset;
        try {
            impl->offset += length;
            if (impl->offset == size) { ++impl->index; impl->offset = 0; impl->SkipEmpty(); }
            impl->unsaved = true;
            if (impl->offset || length >= CheckpointBytes || impl->index == impl->files.size() || Clock::now() - impl->checkpoint >= CheckpointEvery)
                impl->SaveProgress();
        } catch (...) { impl->index = old_index; impl->offset = old_offset; error = "disk"; }
    }
    impl->live = impl->index < impl->files.size() ? impl->before[impl->index] + impl->offset : impl->total;
    if (!error.empty()) {
        // A dropped connection keeps the upload open for the retry; the rest waits for the player.
        if (error != "interrupted") { impl->phase = "paused"; impl->error = error; }
        return {error == "disk" ? 507 : error == "interrupted" ? 408 : 409, error};
    }
    if (impl->index == impl->files.size()) impl->phase = "ready";
    return {};
}

UploadResult DumpUpload::Pause(const std::string& id) {
    std::unique_lock operation{impl->operation, std::try_to_lock};
    if (!operation.owns_lock()) return {409, "busy"};
    std::lock_guard lock{impl->mutex};
    if (id.empty() || id != impl->id) return {404, "upload"};
    if (impl->phase == "ready" || impl->phase == "validating") return {409, "busy"};
    if (impl->phase == "receiving") { impl->KeepProgress(); impl->phase = "paused"; }
    return {};
}
UploadResult DumpUpload::Discard(const std::string& id) {
    std::unique_lock operation{impl->operation, std::try_to_lock};
    if (!operation.owns_lock()) return {409, "busy"};
    std::lock_guard lock{impl->mutex};
    if (id.empty() || id != impl->id) return {404, "upload"};
    if (impl->phase == "ready" || impl->phase == "validating") return {409, "busy"};
    if (impl->phase != "complete") impl->Forget();
    impl->Clear();
    return {};
}

std::string DumpUpload::Finalize() {
    std::lock_guard operation{impl->operation};
    fs::path data, target;
    {
        std::lock_guard lock{impl->mutex};
        if (impl->phase != "ready") return "interrupted";
        impl->phase = "validating";
        data = impl->Data();
        target = impl->Games() / FolderName;
    }
    std::string error;
    try {
        // Every file, not only the four: a size that differs means the disk lost something.
        for (const auto& file : impl->files) {
            if (impl->cancellation.stop_requested()) { error = "interrupted"; break; }
            std::error_code ec;
            if (fs::file_size(data / Native(file.path), ec) != file.length || ec) { error = "dump_damaged"; break; }
        }
        std::error_code ec;
        if (impl->Disc()) {
            if (error.empty() && !DiscSetWhole(data, impl->files)) error = "dump_disc";
            if (error.empty()) {
                const auto folder = impl->DiscFolder();
                target = impl->Games() / folder;
                fs::create_directories(target.parent_path(), ec);
                if (fs::exists(target, ec)) error = "dump_exists";
                else if (!MoveFolder(data / folder, target)) error = "disk";
            }
            std::lock_guard lock{impl->mutex};
            impl->error = error;
            impl->phase = error.empty() ? "complete" : "paused";
            if (error.empty()) impl->Forget();
            return error;
        }
        if (impl->Package()) {
            const auto name = Native(impl->files[0].path);
            const auto package = X360::ReadPackage(data / name);
            if (error.empty() && (!package || !package->complete)) error = "dump_damaged";
            if (error.empty()) {
                // The data first: the library lists the game once its file is there.
                target = impl->PackageFolder(*package);
                auto extra = name;
                extra += ".data";
                fs::create_directories(target, ec);
                if (fs::exists(target / name, ec)) error = "dump_exists";
                else if (!MoveFolder(data / extra, target / extra)) error = "disk";
                else if (!MoveFolder(data / name, target / name)) {
                    MoveFolder(target / extra, data / extra);
                    error = "disk";
                }
            }
            std::lock_guard lock{impl->mutex};
            impl->error = error;
            impl->phase = error.empty() ? "complete" : "paused";
            if (error.empty()) impl->Forget();
            return error;
        }
        if (error.empty() && !IsGow3Dump(data / "eboot.bin")) error = "dump_files";
        if (error.empty() && fs::exists(target, ec)) error = "exists";
        if (error.empty() && !MoveFolder(data, target)) error = "disk";
    } catch (...) { error = "disk"; }
    std::lock_guard lock{impl->mutex};
    impl->error = error;
    impl->phase = error.empty() ? "complete" : "paused";
    if (error.empty()) impl->Forget(); // Only the manifest and the progress are left.
    return error;
}

} // namespace Jadyx
