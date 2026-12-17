// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/x360_content.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <fstream>
#include <set>
#include <system_error>
#include <utility>
#ifdef _WIN32
#include <windows.h>
#include <fileapifromapp.h>
#endif

namespace Jadyx::X360 {
namespace {
namespace fs = std::filesystem;

// XContentHeader and XContentMetadata (Xenia: kernel/xam/xcontent/xcontent.h), big endian.
constexpr std::size_t HeaderBytes = 0x971A;
constexpr std::size_t ContentIdAt = 0x32C, HeaderSizeAt = 0x340, TypeAt = 0x344, ExecutionAt = 0x354, PlayerAt = 0x371,
                      VolumeAt = 0x379, DataFilesAt = 0x39D, VolumeTypeAt = 0x3A9, NamesAt = 0x411, GameNameAt = 0x1691,
                      IconSizeAt = 0x1712, GameIconSizeAt = 0x1716, IconAt = 0x171A, GameIconAt = 0x571A;
constexpr std::size_t NameBytes = 256, FirstLanguages = 9, IconLimit = 0x3D00;
constexpr std::uint32_t TypeSave = 0x1, TypeDlc = 0x2, TypeInstalled = 0x4000, TypeGod = 0x7000, TypeDemo = 0x80000,
                        TypeUpdate = 0xB0000, TypeArcade = 0xD0000;
constexpr std::string_view Common = "0000000000000000";
constexpr std::uint64_t SpaceMargin = 64ull << 20;

std::uint32_t Be32(const unsigned char* p) {
    return std::uint32_t{p[0]} << 24 | std::uint32_t{p[1]} << 16 | std::uint32_t{p[2]} << 8 | p[3];
}
std::uint32_t Le32(const unsigned char* p) {
    return std::uint32_t{p[3]} << 24 | std::uint32_t{p[2]} << 16 | std::uint32_t{p[1]} << 8 | p[0];
}

#ifdef _WIN32
// Games may be on a drive the player authorized, which only the *FromApp calls can open.
class Reader {
public:
    explicit Reader(const fs::path& path)
        : handle{CreateFile2FromAppW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, nullptr)} {
        LARGE_INTEGER length{};
        if (handle != INVALID_HANDLE_VALUE && GetFileSizeEx(handle, &length)) size = static_cast<std::uint64_t>(length.QuadPart);
    }
    ~Reader() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;
    bool At(std::uint64_t offset, void* out, std::size_t length) {
        if (offset > size || length > size - offset) return false;
        LARGE_INTEGER position{};
        position.QuadPart = static_cast<LONGLONG>(offset);
        DWORD read{};
        return SetFilePointerEx(handle, position, nullptr, FILE_BEGIN) &&
               ReadFile(handle, out, static_cast<DWORD>(length), &read, nullptr) && read == length;
    }
    std::uint64_t size{};

private:
    HANDLE handle;
};
struct Part { fs::path name; std::uint64_t bytes{}; };
/// The files right inside a folder.
std::vector<Part> FilesIn(const fs::path& folder) {
    std::vector<Part> found;
    WIN32_FIND_DATAW data{};
    const auto find = FindFirstFileExFromAppW((folder / L"*").c_str(), FindExInfoBasic, &data, FindExSearchNameMatch, nullptr, 0);
    if (find == INVALID_HANDLE_VALUE) return found;
    do {
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        found.push_back({data.cFileName, std::uint64_t{data.nFileSizeHigh} << 32 | data.nFileSizeLow});
    } while (FindNextFileW(find, &data));
    FindClose(find);
    return found;
}
#else
class Reader {
public:
    explicit Reader(const fs::path& path) : in{path, std::ios::binary} {
        std::error_code ec;
        size = fs::file_size(path, ec);
        if (ec) size = 0;
    }
    bool At(std::uint64_t offset, void* out, std::size_t length) {
        if (!in || offset > size || length > size - offset) return false;
        in.seekg(static_cast<std::streamoff>(offset));
        return static_cast<bool>(in.read(static_cast<char*>(out), static_cast<std::streamsize>(length)));
    }
    std::uint64_t size{};

private:
    std::ifstream in;
};
struct Part { fs::path name; std::uint64_t bytes{}; };
std::vector<Part> FilesIn(const fs::path& folder) {
    std::vector<Part> found;
    std::error_code ec;
    for (fs::directory_iterator it{folder, ec}, end; !ec && it != end; it.increment(ec)) {
        std::error_code none;
        if (it->is_regular_file(none)) found.push_back({it->path().filename(), it->file_size(none)});
    }
    return found;
}
#endif

/// "<file>.data": where a split package keeps its contents.
fs::path DataOf(fs::path file) { file += ".data"; return file; }

void Append(std::string& out, char32_t c) {
    if (c < 0x80) out += static_cast<char>(c);
    else if (c < 0x800) { out += static_cast<char>(0xC0 | c >> 6); out += static_cast<char>(0x80 | (c & 63)); }
    else if (c < 0x10000) {
        out += static_cast<char>(0xE0 | c >> 12);
        out += static_cast<char>(0x80 | (c >> 6 & 63));
        out += static_cast<char>(0x80 | (c & 63));
    } else {
        out += static_cast<char>(0xF0 | c >> 18);
        out += static_cast<char>(0x80 | (c >> 12 & 63));
        out += static_cast<char>(0x80 | (c >> 6 & 63));
        out += static_cast<char>(0x80 | (c & 63));
    }
}
/// Big endian UTF-16 in a fixed field, without control characters or the spaces around it.
std::string Text(const unsigned char* p, std::size_t bytes) {
    std::string out;
    for (std::size_t i = 0; i + 1 < bytes; i += 2) {
        char32_t c = static_cast<char32_t>(p[i] << 8 | p[i + 1]);
        if (!c) break;
        if (c >= 0xD800 && c < 0xDC00 && i + 3 < bytes) {
            const char32_t low = static_cast<char32_t>(p[i + 2] << 8 | p[i + 3]);
            if (low < 0xDC00 || low >= 0xE000) continue;
            c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
            i += 2;
        } else if (c >= 0xD800 && c < 0xE000) continue;
        Append(out, c < 0x20 || c == 0x7F ? U' ' : c);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    out.erase(0, out.find_first_not_of(' ') == std::string::npos ? out.size() : out.find_first_not_of(' '));
    return out;
}

std::string Hex(const unsigned char* p, std::size_t count) {
    constexpr char digits[] = "0123456789ABCDEF";
    std::string out;
    for (std::size_t i = 0; i < count; ++i) { out += digits[p[i] >> 4]; out += digits[p[i] & 15]; }
    return out;
}
std::string Hex(std::uint64_t value, int digits) {
    std::string out(static_cast<std::size_t>(digits), '0');
    for (int i = digits - 1; i >= 0; --i, value >>= 4) out[static_cast<std::size_t>(i)] = "0123456789ABCDEF"[value & 15];
    return out;
}

Title ExecutionInfo(const unsigned char* p) { return {Be32(p + 12), Be32(p), Be32(p + 4), Be32(p + 8)}; }

Kind KindOf(std::uint32_t type) {
    switch (type) {
    case TypeUpdate: return Kind::Update;
    case TypeDlc: return Kind::Dlc;
    case TypeGod:
    case TypeArcade:
    case TypeDemo:
    case TypeInstalled: return Kind::Game;
    default: return Kind::Other;
    }
}

/// A file name Windows and Xenia both keep: Xenia holds 42 bytes of it.
bool UsableName(std::string_view name) {
    if (name.empty() || name.size() > 42 || name.back() == '.' || name.back() == ' ' || name.front() == ' ') return false;
    return std::all_of(name.begin(), name.end(), [](unsigned char c) {
        return c > 32 && c < 127 && std::string_view{"<>:\"|?*\\/"}.find(static_cast<char>(c)) == std::string_view::npos;
    }) && name.find('.') == std::string_view::npos;
}

std::optional<Title> ReadXex(Reader& file, std::uint64_t base, std::uint64_t length) {
    std::array<unsigned char, 24> head{};
    if (length < head.size() || !file.At(base, head.data(), head.size())) return std::nullopt;
    if (!std::equal(head.begin(), head.begin() + 4, "XEX2")) return std::nullopt;
    const auto count = Be32(head.data() + 20);
    if (count > 4096) return std::nullopt;
    for (std::uint32_t i = 0; i < count; ++i) {
        std::array<unsigned char, 8> item{};
        if (!file.At(base + 24 + std::uint64_t{i} * 8, item.data(), item.size())) return std::nullopt;
        if (Be32(item.data()) != 0x00040006) continue; // Execution info; its value is where it is.
        std::array<unsigned char, 24> info{};
        const auto at = Be32(item.data() + 4);
        if (at > length || info.size() > length - at || !file.At(base + at, info.data(), info.size())) return std::nullopt;
        const auto title = ExecutionInfo(info.data());
        return title.id ? std::optional{title} : std::nullopt;
    }
    return std::nullopt;
}

/// default.xex in the root of an Xbox disc image (the same partition offsets as Xenia's reader).
std::optional<Title> ReadDisc(Reader& file) {
    constexpr std::uint64_t Sector = 2048;
    for (const std::uint64_t base : {0ull, 0xFB20ull, 0x20600ull, 0x02080000ull, 0x0FD90000ull}) {
        std::array<unsigned char, 28> volume{};
        if (!file.At(base + 32 * Sector, volume.data(), volume.size()) ||
            !std::equal(volume.begin(), volume.begin() + 20, "MICROSOFT*XBOX*MEDIA")) continue;
        const auto root = base + Le32(volume.data() + 20) * Sector;
        const auto length = Le32(volume.data() + 24);
        if (length < 13 || length > (32u << 20)) return std::nullopt;
        std::vector<std::uint32_t> next{0};
        std::set<std::uint32_t> seen;
        while (!next.empty() && seen.size() < 20000) {
            const auto at = next.back();
            next.pop_back();
            if (at + 14 > length || !seen.insert(at).second) continue;
            std::array<unsigned char, 14> entry{};
            if (!file.At(root + at, entry.data(), entry.size())) return std::nullopt;
            const auto left = std::uint32_t{entry[0]} | std::uint32_t{entry[1]} << 8;
            const auto right = std::uint32_t{entry[2]} | std::uint32_t{entry[3]} << 8;
            if (left == 0xFFFF) continue; // Padding.
            if (left) next.push_back(left * 4);
            if (right) next.push_back(right * 4);
            if (entry[13] != 11) continue;
            std::string name(11, '\0');
            if (!file.At(root + at + 14, name.data(), name.size())) return std::nullopt;
            std::transform(name.begin(), name.end(), name.begin(),
                           [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; });
            if (name == "default.xex") return ReadXex(file, base + Le32(entry.data() + 4) * Sector, Le32(entry.data() + 8));
        }
        return std::nullopt;
    }
    return std::nullopt;
}

std::string InstalledId(const Package& package, const fs::path& file) {
    // FNV-1a over what names it, four times with different seeds: an identity to compare, not a proof.
    const auto name = file.filename().u8string();
    const auto key = Hex(package.type, 8) + package.content_id + std::string{name.begin(), name.end()};
    std::string id;
    for (std::uint64_t seed = 1; seed <= 4; ++seed) {
        std::uint64_t hash = 14695981039346656037ull * seed;
        for (const unsigned char c : key) { hash ^= c; hash *= 1099511628211ull; }
        id += Hex(hash, 16);
    }
    std::transform(id.begin(), id.end(), id.begin(), [](char c) { return c >= 'A' && c <= 'F' ? static_cast<char>(c + 32) : c; });
    return id;
}
} // namespace

std::string TitleHex(std::uint32_t id) { return Hex(id, 8); }
std::string PlayerHex(std::uint64_t player) { return Hex(player, 16); }

std::optional<std::uint32_t> ParseTitleHex(std::string_view text) {
    std::uint32_t id{};
    if (text.size() != 8) return std::nullopt;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), id, 16);
    return error == std::errc{} && end == text.data() + text.size() && id ? std::optional{id} : std::nullopt;
}

unsigned UpdateNumber(const Title& title) {
    // xex2_version: major 4 bits, minor 4, build 16, quality fix 8. Title updates count in the last one,
    // or in the build when it stays at zero.
    const unsigned fix = title.version & 0xFF, build = title.version >> 8 & 0xFFFF;
    const unsigned base = title.base_version >> 8 & 0xFFFF;
    return fix ? fix : build > base ? build - base : 0;
}

std::optional<Package> ReadPackage(const fs::path& path, unsigned language) {
    Reader file{path};
    std::vector<unsigned char> bytes(HeaderBytes);
    if (!file.At(0, bytes.data(), bytes.size())) return std::nullopt;
    const auto* p = bytes.data();
    const std::string_view magic{reinterpret_cast<const char*>(p), 4};
    if (magic != "LIVE" && magic != "PIRS" && magic != "CON ") return std::nullopt;

    Package package;
    package.type = Be32(p + TypeAt);
    package.kind = KindOf(package.type);
    package.title = ExecutionInfo(p + ExecutionAt);
    package.content_id = Hex(p + ContentIdAt, 20);
    package.game = Text(p + GameNameAt, 128);
    if (language >= 1 && language <= FirstLanguages) package.name = Text(p + NamesAt + (language - 1) * NameBytes, NameBytes);
    for (std::size_t i = 0; package.name.empty() && i < FirstLanguages; ++i)
        package.name = Text(p + NamesAt + i * NameBytes, NameBytes);
    const auto icon = [&](std::size_t size_at, std::size_t at) {
        const auto size = Be32(p + size_at);
        if (size > 8 && size <= IconLimit && at + size <= bytes.size() && p[at] == 0x89 && p[at + 1] == 'P')
            package.icon.assign(reinterpret_cast<const char*>(p + at), size);
    };
    icon(GameIconSizeAt, GameIconAt);
    if (package.icon.empty()) icon(IconSizeAt, IconAt);

    package.bytes = file.size;
    package.split = Be32(p + VolumeTypeAt) == 1;
    if (package.split) {
        package.data_files = Be32(p + DataFilesAt);
        // Xenia opens it only with exactly these files beside it.
        const auto parts = FilesIn(DataOf(path));
        for (const auto& part : parts) package.bytes += part.bytes;
        package.complete = package.data_files && parts.size() == package.data_files;
    } else {
        // Blocks in use, without the hash tables between them: the file can only be larger.
        const auto total = Be32(p + VolumeAt + 0x1C), free = Be32(p + VolumeAt + 0x20);
        const auto blocks = total > free ? total - free : 0;
        const auto data = (std::uint64_t{Be32(p + HeaderSizeAt)} + 0xFFF) & ~0xFFFull;
        package.complete = blocks && data < file.size && file.size - data >= std::uint64_t{blocks} * 0x1000;
    }
    return package;
}

std::optional<Title> ReadTitle(const fs::path& path) {
    Reader file{path};
    std::array<char, 4> magic{};
    if (!file.At(0, magic.data(), magic.size())) return std::nullopt;
    const std::string_view word{magic.data(), magic.size()};
    if (word == "XEX2") return ReadXex(file, 0, file.size);
    if (word == "LIVE" || word == "PIRS" || word == "CON ") {
        const auto package = ReadPackage(path);
        return package && package->title.id ? std::optional{package->title} : std::nullopt;
    }
    return ReadDisc(file);
}

std::string CheckContent(const std::optional<Package>& package, const Title& game) {
    if (!package) return "x360_package";
    if (package->kind == Kind::Game) return "x360_is_game";
    if (package->kind != Kind::Update && package->kind != Kind::Dlc) return "x360_kind";
    if (package->title.id != game.id)
        return "x360_other:" + (!package->game.empty() ? package->game : !package->name.empty() ? package->name : TitleHex(package->title.id));
    if (package->split && (package->kind != Kind::Dlc || !package->complete)) return "x360_split";
    if (!package->complete) return "x360_incomplete";
    return {};
}

bool SameEdition(const Package& package, const Title& game) {
    return package.kind != Kind::Update || !package.title.media || !game.media || package.title.media == game.media;
}

ContentStore::ContentStore(fs::path content_, fs::path staging_) : content{std::move(content_)}, staging{std::move(staging_)} {}

fs::path ContentStore::SaveFolder(std::uint64_t player, std::uint32_t title) const {
    return content / PlayerHex(player) / TitleHex(title);
}

std::vector<Installed> ContentStore::List(std::uint32_t title, unsigned language) const {
    std::vector<Installed> list;
    for (const auto type : {TypeUpdate, TypeDlc}) {
        std::error_code ec;
        for (fs::directory_iterator it{content / Common / TitleHex(title) / TitleHex(type), ec}, end; !ec && it != end; it.increment(ec)) {
            std::error_code none;
            if (!it->is_regular_file(none)) continue;
            auto package = ReadPackage(it->path(), language);
            if (!package) continue;
            auto id = InstalledId(*package, it->path());
            list.push_back({std::move(id), it->path(), std::move(*package)});
        }
    }
    std::stable_sort(list.begin(), list.end(), [](const Installed& a, const Installed& b) {
        if (a.package.kind != b.package.kind) return a.package.kind == Kind::Update;
        return a.package.name < b.package.name;
    });
    return list;
}

std::string ContentStore::Install(const fs::path& file, const std::string& name, const Title& game, std::stop_token stop,
                                  const Progress& progress) {
    const auto package = ReadPackage(file);
    if (auto error = CheckContent(package, game); !error.empty()) return error;
    const auto folder = content / Common / TitleHex(game.id) / TitleHex(package->type);
    std::error_code ec;
    fs::create_directories(folder, ec);
    fs::create_directories(staging, ec);
    const auto space = fs::space(staging, ec);
    if (!ec && space.available < package->bytes + SpaceMargin) return "space";

    const auto partial = staging / "x360-package.part", partial_data = DataOf(partial), replaced = staging / "x360-package.old";
    const auto give_up = [&](const char* why) {
        std::error_code ignored;
        fs::remove(partial, ignored);
        fs::remove_all(partial_data, ignored);
        return stop.stop_requested() ? std::string{"interrupted"} : std::string{why};
    };
    fs::remove(partial, ec);
    fs::remove_all(partial_data, ec);
    fs::remove_all(replaced, ec);
    std::uint64_t done{};
    const auto copy_file = [&](const fs::path& from, const fs::path& to) {
        Reader in{from};
        std::ofstream out{to, std::ios::binary | std::ios::trunc};
        std::vector<char> buffer(1u << 20);
        std::uint64_t at{};
        while (out && at < in.size && !stop.stop_requested()) {
            const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(buffer.size(), in.size - at));
            if (!in.At(at, buffer.data(), count)) break;
            out.write(buffer.data(), static_cast<std::streamsize>(count));
            at += count;
            done += count;
            if (progress) progress(done, package->bytes);
        }
        out.flush();
        return out.good() && at == in.size;
    };
    if (!copy_file(file, partial)) return give_up("disk");
    if (package->split) {
        fs::create_directories(partial_data, ec);
        for (const auto& part : FilesIn(DataOf(file)))
            if (!copy_file(DataOf(file) / part.name, partial_data / part.name)) return give_up("disk");
    }
    const auto copy = ReadPackage(partial);
    if (stop.stop_requested() || !copy || copy->content_id != package->content_id || copy->bytes != package->bytes || !copy->complete)
        return give_up("disk");
    const auto before = List(game.id);
    const auto target = folder / (UsableName(name) ? name : package->content_id), target_data = DataOf(target);
    // The contents first: until its file is there too, nothing lists them.
    const bool had_data = fs::exists(target_data, ec);
    if (had_data) {
        fs::rename(target_data, replaced, ec);
        if (ec) return give_up("disk");
    }
    if (package->split) fs::rename(partial_data, target_data, ec);
    if (!ec) fs::rename(partial, target, ec); // Replaces a file of the same name in one step.
    if (ec) {
        std::error_code again;
        if (package->split) fs::remove_all(target_data, again);
        if (had_data) fs::rename(replaced, target_data, again);
        return give_up("disk");
    }
    fs::remove_all(replaced, ec);
    // The same DLC under another name, and any earlier title update: Xenia applies the first it finds.
    for (const auto& old : before) {
        if (old.package.type != package->type || old.file == target) continue;
        if (package->kind == Kind::Dlc && old.package.content_id != package->content_id) continue;
        fs::remove(old.file, ec);
        if (ec) return "disk";
        fs::remove_all(DataOf(old.file), ec);
    }
    return {};
}

std::string ContentStore::Remove(std::uint32_t title, const std::string& id) {
    for (const auto& item : List(title)) {
        if (item.id != id) continue;
        std::error_code ec;
        if (!fs::remove(item.file, ec) || ec) return "disk";
        fs::remove_all(DataOf(item.file), ec);
        // Only folders left empty go, and never above the shared one.
        for (auto folder = item.file.parent_path(); folder.filename() != fs::path{Common}; folder = folder.parent_path())
            if (!fs::remove(folder, ec) || ec) break;
        return {};
    }
    return "missing";
}

std::uint64_t PlayerFor(std::string_view profile) {
    std::uint64_t hash = 14695981039346656037ull;
    for (const unsigned char c : profile) { hash ^= c; hash *= 1099511628211ull; }
    hash ^= hash >> 32;
    // The form of an offline account: E03 and a number of 31 bits that is never zero.
    return std::uint64_t{0xE03} << 52 | (hash & 0x7FFFFFFF) | 1;
}

bool OwnSaves(const fs::path& folder, std::uint64_t player) {
    bool ok = true;
    std::array<char, 8> owner{};
    for (int i = 0; i < 8; ++i) owner[static_cast<std::size_t>(i)] = static_cast<char>(player >> (56 - 8 * i));
    std::error_code ec;
    for (fs::recursive_directory_iterator it{folder / "Headers", ec}, end; !ec && it != end; it.increment(ec)) {
        std::error_code none;
        if (!it->is_regular_file(none) || it->path().extension() != ".header" || it->file_size(none) < PlayerAt + owner.size()) continue;
        std::fstream file{it->path(), std::ios::binary | std::ios::in | std::ios::out};
        std::array<char, 8> held{};
        file.seekg(PlayerAt);
        if (!file.read(held.data(), held.size())) { ok = false; continue; }
        if (held == owner || std::all_of(held.begin(), held.end(), [](char c) { return c == 0; })) continue;
        file.seekp(PlayerAt);
        ok &= static_cast<bool>(file.write(owner.data(), owner.size()).flush());
    }
    return ok;
}

std::string AdoptSaves(const fs::path& incoming, const fs::path& target, std::uint32_t title, std::uint64_t player,
                       const fs::path& backups) {
    std::error_code ec;
    if (!fs::is_directory(incoming / "00000001", ec)) return "x360_save";
    for (fs::recursive_directory_iterator it{incoming / "Headers", ec}, end; !ec && it != end; it.increment(ec)) {
        std::error_code none;
        if (!it->is_regular_file(none) || it->path().extension() != ".header") continue;
        std::ifstream in{it->path(), std::ios::binary};
        std::array<unsigned char, 24> info{};
        in.seekg(ExecutionAt);
        if (!in.read(reinterpret_cast<char*>(info.data()), info.size())) return "x360_save";
        if (const auto other = ExecutionInfo(info.data()).id; other && other != title) return "x360_save_other";
    }
    if (!OwnSaves(incoming, player)) return "disk";
    fs::create_directories(target.parent_path(), ec);
    fs::path kept;
    if (fs::exists(target, ec)) {
        fs::create_directories(backups, ec);
        for (unsigned i = 1; i < 10000; ++i) {
            kept = backups / (TitleHex(title) + "-" + std::to_string(i));
            if (!fs::exists(kept, ec)) break;
        }
        fs::rename(target, kept, ec);
        if (ec) return "disk";
    }
    fs::rename(incoming, target, ec);
    if (!ec) return {};
    std::error_code again;
    if (!kept.empty()) fs::rename(kept, target, again);
    return "disk";
}

bool WholeGameFile(const fs::path& file) {
    const auto extension = file.extension();
    if (extension != ".xex" && extension != ".XEX") return true;
    std::error_code ec;
    std::size_t entries{};
    for (fs::directory_iterator it{file.parent_path(), ec}, end; !ec && it != end && entries < 2; it.increment(ec)) ++entries;
    return !ec && entries == 1;
}

std::string RemoveGameFile(const fs::path& root, const fs::path& relative) {
    const auto inside = relative.lexically_normal();
    if (inside.empty() || !inside.is_relative() || inside.has_root_name() || *inside.begin() == "..") return "game";
    const auto file = root / inside;
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(file, ec)) || ec || !WholeGameFile(file)) return "game";
    // The file first: without it the library no longer lists the rest.
    if (!fs::remove(file, ec) || ec) return "game";
    fs::remove_all(DataOf(file), ec);
    for (auto folder = file.parent_path(); folder != root && folder != folder.parent_path(); folder = folder.parent_path())
        if (!fs::remove(folder, ec) || ec) break;
    return {};
}

} // namespace Jadyx::X360
