// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/classic/classic_systems.h"
#include "jadyx/library/x360_content.h"
#include "jadyx/storage/nsp_import.h"
#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <string_view>
#include "common/logging.h"
#include "core/file_sys/common_funcs.h"
#include "core/file_sys/content_archive.h"
#include "core/file_sys/nca_metadata.h"
#include "core/file_sys/partition_filesystem.h"
#include "core/file_sys/registered_cache.h"
#include "core/file_sys/vfs/vfs_offset.h"
#include "core/file_sys/vfs/vfs_real.h"
#include "core/file_sys/fssystem/fssystem_crypto_configuration.h"
#include "core/file_sys/fssystem/fssystem_compression_configuration.h"
#include "core/file_sys/fssystem/fssystem_nca_file_system_driver.h"
#include "core/crypto/ncz_decompressor.h"
#include "core/loader/loader.h"

namespace Jadyx {
namespace {
using namespace FileSys;

VirtualFile OpenUpload(const std::filesystem::path& path) {
    // Its files refer back to it, so it must outlive every validation; it locks its own state.
    static RealVfsFilesystem vfs;
    const auto encoded=path.u8string();
    return vfs.OpenFile(std::string{encoded.begin(), encoded.end()}, OpenMode::Read);
}

bool Magic(const VirtualFile& file, std::size_t offset, std::string_view magic) {
    const auto bytes=file->ReadBytes(magic.size(), offset);
    return bytes.size() == magic.size() && std::equal(bytes.begin(), bytes.end(), magic.begin());
}

/// The files of a partition (PFS0 or HFS0) at the start of `file`, its entry count bounded before
/// the shared reader allocates for it. Empty when it is not one.
std::vector<VirtualFile> PartitionFiles(const VirtualFile& file, std::string_view magic) {
    const auto header=file->ReadBytes(8);
    if (header.size() != 8 || !std::equal(magic.begin(), magic.end(), header.begin())) return {};
    const auto count=u32{header[4]} | (u32{header[5]} << 8) | (u32{header[6]} << 16) | (u32{header[7]} << 24);
    if (!count || count>4096) return {};
    PartitionFilesystem partition{file};
    if (partition.GetStatus() != Loader::ResultStatus::Success) return {};
    auto files=partition.GetFiles();
    if (files.size() > 4096) return {};
    return files;
}

/// The checks an NSP and a cartridge image's secure partition share: one base application, its
/// CNMT readable with the console's keys, and every NCA it lists present and complete.
std::string ValidateBaseContents(const std::vector<VirtualFile>& files, std::stop_token stop) {
    if (files.empty()) return "nsp";
    struct Entry { VirtualFile file; u64 title; NCAContentType type; };
    std::map<std::string, Entry> entries;
    std::set<std::string> metadata_xml;
    for (auto item : files) {
        if (stop.stop_requested()) return "interrupted";
        const auto name=item->GetName();
        if (name.size() == 41 && name.ends_with(".cnmt.xml")) {
            const auto id = name.substr(0, 32);
            if (id.find_first_not_of("0123456789abcdef") != std::string::npos ||
                item->GetSize() > 4 * 1024 * 1024 || !metadata_xml.insert(id).second) return "nsp";
            continue; // Optional exporter description; the encrypted CNMT remains authoritative.
        }
        if (name.ends_with(".tik") || name.ends_with(".cert")) {
            if (item->GetSize() > 16384) return "nsp";
            continue; // Loading the installed NSP handles its tickets; never mutate KeyManager here.
        }
        // NSZ/XCZ store NCAs block-compressed as .ncz; the loader opens them the same way.
        const bool compressed=name.size() == 36 && name.ends_with(".ncz");
        if (!compressed && (!name.ends_with(".nca") || (name.size() != 36 && !name.ends_with(".cnmt.nca")) || name.size() > 41))
            return "nsp";
        const auto id=name.substr(0,32);
        if (id.size() != 32 || id.find_first_not_of("0123456789abcdef") != std::string::npos) return "nsp";
        if (compressed) {
            // Solid NCZ has no random access: the game could not be read, so refuse it here.
            if (!Core::Crypto::IsBlockCompressedNCZ(item)) return "solid";
            item=Core::Crypto::DecompressNCZ(item, id + ".nca");
            if (!item) return "solid";
        }
        NcaReader reader;
        if (R_FAILED(reader.Initialize(item, GetCryptoConfiguration(), GetNcaCompressionConfiguration()))) return "keys";
        if (reader.GetContentSize() != item->GetSize()) {
            LOG_WARNING(Frontend, "Network import: NCA length mismatch, stored={} header={}",
                        item->GetSize(), reader.GetContentSize());
            return "incomplete";
        }
        const auto type=static_cast<NCAContentType>(reader.GetContentType());
        if (static_cast<unsigned>(type) > static_cast<unsigned>(NCAContentType::PublicData)) return "nsp";
        if (!entries.emplace(id, Entry{item, reader.GetProgramId(), type}).second) return "nsp";
    }
    for (const auto& id : metadata_xml) {
        const auto entry = entries.find(id);
        if (entry == entries.end() || entry->second.type != NCAContentType::Meta) return "nsp";
    }
    std::set<std::string> referenced;
    bool application=false, program=false;
    for (const auto& [id, entry] : entries) {
        if (entry.type != NCAContentType::Meta) continue;
        if (stop.stop_requested()) return "interrupted";
        NCA meta{entry.file};
        if (meta.GetStatus() != Loader::ResultStatus::Success) return "keys";
        referenced.insert(id);
        bool found=false;
        for (const auto& directory : meta.GetSubdirectories()) for (const auto& item : directory->GetFiles()) {
            if (item->GetExtension() != "cnmt") continue;
            if (item->GetSize() > 4 * 1024 * 1024) return "nsp";
            CNMT cnmt{item};
            if (!cnmt.IsValid()) return "nsp";
            if (cnmt.GetContentRecords().empty() || cnmt.GetContentRecords().size()>entries.size()) return "nsp";
            if (cnmt.GetType() != TitleType::Application || GetBaseTitleID(cnmt.GetTitleID()) != cnmt.GetTitleID()) return "base";
            if (cnmt.GetTitleID() != entry.title) return "nsp";
            found=application=true;
            bool app_program=false;
            std::set<std::string> records;
            for (const auto& record : cnmt.GetContentRecords()) {
                if (stop.stop_requested()) return "interrupted";
                std::string record_id;
                constexpr char hex[]="0123456789abcdef";
                for (const auto byte : record.nca_id) { record_id+=hex[byte >> 4]; record_id+=hex[byte & 15]; }
                if (!records.insert(record_id).second) return "nsp";
                const auto found_entry=entries.find(record_id);
                if (found_entry == entries.end() || found_entry->second.file->GetSize() != record.GetSize()) return "incomplete";
                const auto& content=found_entry->second;
                if (GetBaseTitleID(content.title) != cnmt.GetTitleID() ||
                    (GetCRTypeFromNCAType(content.type) != record.type &&
                     !(content.type == NCAContentType::Manual && record.type == ContentRecordType::LegalInformation))) return "base";
                referenced.insert(record_id);
                app_program |= record.type == ContentRecordType::Program;
            }
            if (!app_program) return "incomplete";
            program |= app_program;
        }
        if (!found) return "nsp";
    }
    // Unreferenced NCAs can hide update/DLC content in a mixed NSP. Reject rather than drop it.
    if (!application || !program || referenced.size() != entries.size()) return "base";
    return {};
}

/// A cartridge image: the gamecard header, then a root HFS0 whose "secure" partition holds the
/// game's NCAs. Read here directly so validation never imports tickets into KeyManager.
std::string ValidateXci(const VirtualFile& file, std::stop_token stop) {
    const auto field=file->ReadBytes(8, 0x130);
    if (field.size() != 8) return "nsp";
    u64 hfs_offset{};
    for (std::size_t i=0; i < 8; ++i) hfs_offset |= u64{field[i]} << (8 * i);
    if (hfs_offset < 0x200 || hfs_offset >= file->GetSize()) return "nsp";
    const auto root=PartitionFiles(std::make_shared<OffsetVfsFile>(file, file->GetSize() - hfs_offset, hfs_offset), "HFS0");
    const auto secure=std::find_if(root.begin(), root.end(), [](const VirtualFile& item) { return item->GetName() == "secure"; });
    if (secure == root.end()) return "nsp";
    return ValidateBaseContents(PartitionFiles(*secure, "HFS0"), stop);
}
/// A loose NCA boots only when it is a base game's program with its own executable.
std::string ValidateLooseNca(const VirtualFile& file) {
    NcaReader reader;
    if (R_FAILED(reader.Initialize(file, GetCryptoConfiguration(), GetNcaCompressionConfiguration()))) return "keys";
    if (reader.GetContentSize() != file->GetSize()) return "incomplete";
    const auto program=reader.GetProgramId();
    if (static_cast<NCAContentType>(reader.GetContentType()) != NCAContentType::Program ||
        GetBaseTitleID(program) != program) return "base";
    NCA nca{file};
    if (nca.GetStatus() != Loader::ResultStatus::Success) return "keys";
    if (!nca.GetExeFS()) return "base"; // An update's program needs its base to run.
    return {};
}
} // namespace

std::string ValidateUploadedNsp(const std::filesystem::path& path, std::stop_token stop) {
    const auto file=OpenUpload(path);
    if (!file) return "disk";
    // Reject HFS0 too: it is supported by the shared reader but is not a base NSP.
    return ValidateBaseContents(PartitionFiles(file, "PFS0"), stop);
}

std::string ValidateUploadedGame(const std::filesystem::path& path, const std::string& name, std::stop_token stop) {
    const auto file=OpenUpload(path);
    if (!file) return "disk";
    auto lower=name;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (stop.stop_requested()) return "interrupted";
    // Foreign media is catalogued, not declared playable. Validate bounded headers
    // before publication; the engine performs full media validation at launch.
    if (lower.ends_with(".x360")) {
        const auto package = X360::ReadPackage(path);
        if (!package) return "x360_package";
        if (package->kind != X360::Kind::Game) return package->kind == X360::Kind::Other ? "x360_kind" : "x360_is_content";
        if (package->split) return "x360_folder"; // Only the header of a game whose data is beside it.
        return package->complete ? std::string{} : "incomplete";
    }
    if (lower.ends_with(".iso")) {
        const auto size = file->GetSize();
        // A DVD ISO9660 primary volume descriptor: reject truncated/misaligned
        // images. This is structural screening, not proof of a PS2 title.
        if (lower.size() > 8 && lower.ends_with(".ps2.iso")) {
            if (size < 17 * 2048 || size % 2048) return "file";
            const auto pvd = file->ReadBytes(7, 16 * 2048);
            return pvd.size() == 7 && pvd[0] == 1 && pvd[6] == 1 &&
                   Magic(file, 16 * 2048 + 1, "CD001") ? std::string{} : "file";
        }
        if (lower.size() > 8 && lower.ends_with(".psp.iso")) {
            // A UMD image is ISO9660 too: the same primary volume descriptor.
            if (size < 17 * 2048 || size % 2048) return "file";
            const auto pvd = file->ReadBytes(7, 16 * 2048);
            return pvd.size() == 7 && pvd[0] == 1 && pvd[6] == 1 &&
                   Magic(file, 16 * 2048 + 1, "CD001") ? std::string{} : "file";
        }
        if ((lower.size() > 7 && lower.ends_with(".gc.iso")) || (lower.size() > 8 && lower.ends_with(".wii.iso"))) {
            // The disc header's magic word: 0xC2339F3D at 0x1C on a GameCube disc, 0x5D1C9EA3 at 0x18 on a Wii disc.
            if (size < 0x440) return "file";
            const auto header = file->ReadBytes(8, 0x18);
            if (header.size() != 8) return "incomplete";
            const bool wii = header[0] == 0x5D && header[1] == 0x1C && header[2] == 0x9E && header[3] == 0xA3;
            const bool gamecube = header[4] == 0xC2 && header[5] == 0x33 && header[6] == 0x9F && header[7] == 0x3D;
            return wii || gamecube ? std::string{} : "file";
        }
        if (lower.size() > 9 && lower.ends_with(".x360.iso")) {
            // Same candidate partition offsets as Xenia DiscImageDevice::Verify.
            constexpr std::size_t bases[] = {0, 0xFB20, 0x20600, 0x02080000, 0x0FD90000};
            for (const auto base : bases) {
                if (stop.stop_requested()) return "interrupted";
                const auto offset = base + 32 * 2048;
                if (size < offset + 28 || !Magic(file, offset, "MICROSOFT*XBOX*MEDIA")) continue;
                const auto bytes = file->ReadBytes(8, offset + 20);
                if (bytes.size() != 8) continue;
                const auto le32 = [&](std::size_t i) {
                    return u32{bytes[i]} | (u32{bytes[i+1]} << 8) |
                           (u32{bytes[i+2]} << 16) | (u32{bytes[i+3]} << 24);
                };
                const u64 root = u64{base} + u64{le32(0)} * 2048;
                const u64 length = le32(4);
                if (length >= 13 && length <= 32 * 1024 * 1024 &&
                    root <= size && length <= size - root) return {};
            }
        }
        return "file";
    }
    if (Classic::IsPlayStationBin(lower)) {
        // One raw CD image: whole 2352-byte sectors, a sync pattern at the start, and in sector 16 the
        // disc's ISO 9660 volume with "PLAYSTATION" as its system (mode 1 or mode 2 sectors).
        constexpr std::size_t sector = 2352;
        const auto size = file->GetSize();
        if (size < 17 * sector) return "incomplete";
        if (size % sector) return "psx_bin";
        if (!Magic(file, 0, std::string_view{"\0\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\0", 12})) return "psx_bin";
        const auto mode = file->ReadBytes(1, 16 * sector + 15);
        if (mode.size() != 1 || (mode[0] != 1 && mode[0] != 2)) return "psx_bin";
        const std::size_t data = 16 * sector + (mode[0] == 2 ? 24 : 16);
        if (!Magic(file, data, "\x01" "CD001") || !Magic(file, data + 8, "PLAYSTATION")) return "psx_bin";
        return {};
    }
    if (const auto* classic = Classic::ForPath(lower)) {
        // A cartridge or a PlayStation program: catalogued by its name, the core checks the rest.
        const auto size = file->GetSize();
        if (!size) return "file";
        if (classic->system == Classic::System::PlayStation) {
            if (lower.ends_with(".pbp")) return Magic(file, 0, std::string_view{"\0PBP", 4}) ? std::string{} : "file";
            // A .cue or .m3u names its other files, which one upload cannot bring.
            return "psx_single_file";
        }
        // A compressed disc (.cso, .rvz, .wbfs...): the whole game, however large.
        if (classic->system == Classic::System::Psp || classic->system == Classic::System::GameCube) return {};
        if (classic->system == Classic::System::Dreamcast) {
            // A DiscJuggler image is the whole disc; a .gdi lists its tracks, which one upload cannot bring.
            return lower.ends_with(".cdi") ? std::string{} : "disc_single_file";
        }
        return size <= 128ull * 1024 * 1024 ? std::string{} : "file";
    }
    if (lower.ends_with(".chd") || lower.ends_with(".xex")) {
        const auto header = file->ReadBytes(24);
        if (header.size() != 24) return "incomplete";
        const auto be32 = [&](std::size_t i) {
            return (u32{header[i]} << 24) | (u32{header[i+1]} << 16) |
                   (u32{header[i+2]} << 8) | u32{header[i+3]};
        };
        const auto size = file->GetSize();
        if (lower.ends_with(".chd")) {
            if (!Magic(file, 0, "MComprHD")) return "file";
            const auto length = be32(8), version = be32(12);
            if (!((version == 3 && length == 120) || (version == 4 && length == 108) ||
                  (version == 5 && length == 124))) return "file";
            return size > length ? std::string{} : "incomplete";
        }
        if (!Magic(file, 0, "XEX2")) return "file";
        const auto image = be32(8), security = be32(16), count = be32(20);
        const u64 table_end = 24 + u64{count} * 8;
        if (count > 4096 || table_end > security || security >= image || image >= size)
            return "file";
        return {};
    }
    // The loader tells the format from the contents and refuses a file whose extension names
    // another one, so the name has to agree with what the header says.
    // NSZ is an NSP with compressed NCAs; XCZ is the same for a cartridge image, or a PFS0 the
    // loader also reads as one.
    const bool xcz=lower.ends_with(".xcz");
    if (Magic(file, 0, "PFS0"))
        return lower.ends_with(".nsp") || lower.ends_with(".nsz") || xcz ? ValidateBaseContents(PartitionFiles(file, "PFS0"), stop) : "file";
    if (Magic(file, 0x100, "HEAD")) return lower.ends_with(".xci") || xcz ? ValidateXci(file, stop) : "file";
    if (Magic(file, 0x10, "NRO0")) return lower.ends_with(".nro") ? std::string{} : "file";
    // An NCA is encrypted from its first byte: only its name and the console's keys tell it.
    if (lower.ends_with(".nca")) return ValidateLooseNca(file);
    return "nsp";
}
} // namespace Jadyx
