// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later

// RetroAchievements' disc reader for the classic consoles: rcheevos reads a disc's sectors to hash it,
// and reads .cue, .gdi and .iso by itself; a compressed disc (.chd) is read here, through libchdr
// (externals/libchdr). Its tracks are laid out as the console sees them: a CD's one after another
// from sector 0, a GD-ROM's high density area from sector 45000.

#include "jadyx/classic/classic_chd_reader.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

extern "C" {
#include "rc_hash.h"
#include <libchdr/cdrom.h>
#include <libchdr/chd.h>
}

#ifdef _WIN32
#include <share.h>
#endif

namespace Jadyx::Classic {

namespace {

FILE* OpenUtf8(const char* path) {
#ifdef _WIN32
    const std::filesystem::path wide{std::u8string{reinterpret_cast<const char8_t*>(path)}};
    // Shared: the emulator has the same disc open.
    return _wfsopen(wide.c_str(), L"rb", _SH_DENYNO);
#else
    return std::fopen(path, "rb");
#endif
}

std::uint64_t FileSize(void* file) {
    auto* f = static_cast<FILE*>(file);
#ifdef _WIN32
    const auto at = _ftelli64(f);
    _fseeki64(f, 0, SEEK_END);
    const auto size = _ftelli64(f);
    _fseeki64(f, at, SEEK_SET);
#else
    const auto at = ftello(f);
    fseeko(f, 0, SEEK_END);
    const auto size = ftello(f);
    fseeko(f, at, SEEK_SET);
#endif
    return size < 0 ? ~std::uint64_t{0} : static_cast<std::uint64_t>(size);
}
std::size_t FileRead(void* buffer, std::size_t size, std::size_t count, void* file) { return std::fread(buffer, size, count, static_cast<FILE*>(file)); }
int FileClose(void* file) { return std::fclose(static_cast<FILE*>(file)); }
int FileSeek(void* file, std::int64_t offset, int origin) {
#ifdef _WIN32
    return _fseeki64(static_cast<FILE*>(file), offset, origin);
#else
    return fseeko(static_cast<FILE*>(file), offset, origin);
#endif
}
const core_file_callbacks Callbacks{FileSize, FileRead, FileClose, FileSeek};

bool EndsWithChd(const char* path) {
    const std::size_t n = std::strlen(path);
    if (n < 4) return false;
    const char* e = path + n - 4;
    return e[0] == '.' && (e[1] | 32) == 'c' && (e[2] | 32) == 'h' && (e[3] | 32) == 'd';
}

} // namespace

std::vector<ChdTrack> ChdTracks(const std::vector<std::string>& metadata, bool gdrom) {
    std::vector<ChdTrack> tracks;
    std::uint32_t lba = 0, frame = 0;
    for (const auto& text : metadata) {
        ChdTrack t;
        char type[32]{}, subtype[32]{}, pgtype[32]{}, pgsub[32]{};
        int number = 0, frames = 0, pregap = 0, postgap = 0, pad = 0;
        if (gdrom) {
            if (std::sscanf(text.c_str(), GDROM_TRACK_METADATA_FORMAT, &number, type, subtype, &frames, &pad, &pregap, pgtype, pgsub, &postgap) < 4)
                continue;
        } else if (std::sscanf(text.c_str(), CDROM_TRACK_METADATA2_FORMAT, &number, type, subtype, &frames, &pregap, pgtype, pgsub, &postgap) < 4 &&
                   std::sscanf(text.c_str(), CDROM_TRACK_METADATA_FORMAT, &number, type, subtype, &frames) < 4) {
            continue;
        }
        t.number = static_cast<std::uint32_t>(number);
        t.audio = std::strcmp(type, "AUDIO") == 0;
        // Where the console reads the track's data: a pregap kept in the file ("V..." types) comes first.
        const bool stored_pregap = pgtype[0] == 'V';
        const auto data_frames = static_cast<std::uint32_t>(frames) - (stored_pregap ? static_cast<std::uint32_t>(pregap) : 0);
        t.chd_frame = frame + (stored_pregap ? static_cast<std::uint32_t>(pregap) : 0);
        if (gdrom && number == 3 && lba < 45000) lba = 45000; // the high density area
        t.first_sector = lba;
        t.frames = data_frames;
        if (std::strcmp(type, "MODE1_RAW") == 0) { t.header = 16; t.data = 2048; }
        else if (std::strcmp(type, "MODE2_RAW") == 0) { t.header = 24; t.data = 2048; }
        else if (std::strcmp(type, "MODE2") == 0) { t.header = 8; t.data = 2048; }
        else if (std::strcmp(type, "MODE1") == 0 || std::strcmp(type, "MODE2_FORM1") == 0) { t.header = 0; t.data = 2048; }
        else { t.header = 0; t.data = 2352; } // audio and the rest: the whole sector
        tracks.push_back(t);
        lba += data_frames + (gdrom ? 0 : static_cast<std::uint32_t>(postgap));
        // Each track's frames in the file are padded to a multiple of four.
        frame += static_cast<std::uint32_t>(frames + ((4 - frames % 4) % 4));
    }
    return tracks;
}

const ChdTrack* PickTrack(const std::vector<ChdTrack>& tracks, std::uint32_t track, bool gdrom) {
    const ChdTrack* best = nullptr;
    for (const auto& t : tracks) {
        switch (track) {
        case RC_HASH_CDTRACK_FIRST_DATA: if (!t.audio) return &t; break;
        case RC_HASH_CDTRACK_LAST: best = &t; break;
        case RC_HASH_CDTRACK_LARGEST: if (!best || t.frames > best->frames) best = &t; break;
        case RC_HASH_CDTRACK_FIRST_OF_SECOND_SESSION: if (gdrom && t.number == 3) return &t; break;
        default: if (t.number == track) return &t;
        }
    }
    return best;
}

namespace {

struct Track {
    bool chd{};
    void* plain{};          ///< The default reader's handle, for any other disc.
    chd_file* file{};
    ChdTrack track;
    std::uint32_t hunk_bytes{}, frames_per_hunk{};
    std::vector<std::uint8_t> hunk;
    std::uint32_t hunk_number{~0u};
};

rc_hash_cdreader plain{};

void* OpenTrack(const char* path, std::uint32_t track) {
    if (!EndsWithChd(path)) {
        if (!plain.open_track) return nullptr;
        void* handle = plain.open_track(path, track);
        if (!handle) return nullptr;
        auto* t = new Track;
        t->plain = handle;
        return t;
    }
    FILE* stream = OpenUtf8(path);
    if (!stream) return nullptr;
    chd_file* file = nullptr;
    if (chd_open_core_file_callbacks(&Callbacks, stream, CHD_OPEN_READ, nullptr, &file) != CHDERR_NONE || !file) return nullptr;
    // The tracks' metadata: CD (CHT2, or the older CHTR) or GD-ROM (CHGD).
    std::vector<std::string> metadata;
    bool gdrom = false;
    char text[512];
    for (const auto tag : {CDROM_TRACK_METADATA2_TAG, CDROM_TRACK_METADATA_TAG, GDROM_TRACK_METADATA_TAG}) {
        for (std::uint32_t i = 0;; ++i) {
            std::uint32_t length = 0;
            std::memset(text, 0, sizeof(text));
            if (chd_get_metadata(file, tag, i, text, sizeof(text) - 1, &length, nullptr, nullptr) != CHDERR_NONE) break;
            metadata.emplace_back(text);
        }
        if (!metadata.empty()) { gdrom = tag == GDROM_TRACK_METADATA_TAG; break; }
    }
    const auto tracks = ChdTracks(metadata, gdrom);
    const auto* chosen = PickTrack(tracks, track, gdrom);
    const auto* header = chd_get_header(file);
    if (!chosen || !header || header->hunkbytes < CD_FRAME_SIZE) { chd_close(file); return nullptr; }
    auto* t = new Track;
    t->chd = true;
    t->file = file;
    t->track = *chosen;
    t->hunk_bytes = header->hunkbytes;
    t->frames_per_hunk = header->hunkbytes / CD_FRAME_SIZE;
    t->hunk.resize(header->hunkbytes);
    return t;
}

size_t ReadSector(void* handle, std::uint32_t sector, void* buffer, size_t requested) {
    auto* t = static_cast<Track*>(handle);
    if (!t) return 0;
    if (!t->chd) return plain.read_sector ? plain.read_sector(t->plain, sector, buffer, requested) : 0;
    if (sector < t->track.first_sector) return 0;
    auto* out = static_cast<std::uint8_t*>(buffer);
    size_t done = 0;
    while (done < requested) {
        const std::uint32_t index = sector - t->track.first_sector;
        if (index >= t->track.frames) break;
        const std::uint32_t frame = t->track.chd_frame + index;
        const std::uint32_t hunk = frame / t->frames_per_hunk;
        if (hunk != t->hunk_number) {
            if (chd_read(t->file, hunk, t->hunk.data()) != CHDERR_NONE) break;
            t->hunk_number = hunk;
        }
        const std::size_t at = std::size_t{frame % t->frames_per_hunk} * CD_FRAME_SIZE + t->track.header;
        const std::size_t take = std::min<std::size_t>(requested - done, t->track.data);
        std::memcpy(out + done, t->hunk.data() + at, take);
        done += take;
        ++sector;
    }
    return done;
}

void CloseTrack(void* handle) {
    auto* t = static_cast<Track*>(handle);
    if (!t) return;
    if (t->chd) chd_close(t->file);
    else if (plain.close_track) plain.close_track(t->plain);
    delete t;
}

std::uint32_t FirstSector(void* handle) {
    auto* t = static_cast<Track*>(handle);
    if (!t) return 0;
    if (!t->chd) return plain.first_track_sector ? plain.first_track_sector(t->plain) : 0;
    return t->track.first_sector;
}

} // namespace

void UseClassicDiscReader() {
    static std::once_flag once;
    std::call_once(once, [] {
        rc_hash_get_default_cdreader(&plain);
        static rc_hash_cdreader reader{OpenTrack, ReadSector, CloseTrack, FirstSector};
        rc_hash_init_custom_cdreader(&reader);
    });
}

} // namespace Jadyx::Classic
