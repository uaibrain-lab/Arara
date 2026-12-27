// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// A game that is a folder, sent by Jadyx Portal: the God of War III dump (eboot.bin, sce_sys,
// sce_module and the data), an Xbox 360 game on demand ("<package>" and "<package>.data/Data0000"...),
// or a classic console's disc in several files (a .cue, .gdi or .m3u with its tracks). One file at a time, resumable, staged outside the games folder so the
// library never lists half a game, and moved into it whole once every file is there. What decides
// whether the dump can run at all (its title and its executable) is asked for and checked first.

#include <cstdint>
#include <filesystem>
#include <memory>
#include <set>
#include <stop_token>
#include <string>
#include <string_view>
#include <vector>
#include "jadyx/storage/nsp_upload.h"

namespace Jadyx {

struct DumpFile {
    std::string path; ///< '/'-separated UTF-8, relative to the folder that holds eboot.bin.
    std::uint64_t length{};
    bool operator==(const DumpFile&) const = default;
};

struct DumpUploadStatus {
    std::string id, phase{"idle"}, error; ///< idle, receiving, paused, ready, validating, complete.
    std::string destination{"internal"};
    std::string path;       ///< The file wanted next, and where it continues.
    std::uint64_t index{}, offset{};
    std::uint64_t files{}, length{}, received{};
    std::uint64_t free_bytes{}, developer_free_bytes{};
    bool busy{}, available{}, developer_available{};
};

/// The order the files are asked for in, or an error word: "dump_files" (not a dump: one of the
/// four files every GoW III dump has is missing), "dump_path" (a name the console cannot hold) or
/// "dump_limit". Pure, so it is tested without a disk.
std::string PlanDump(std::vector<DumpFile>& files);
/// Those files are an Xbox 360 package with its data: one file, and the rest right inside "<file>.data".
bool IsPackageDump(const std::vector<DumpFile>& files);
/// Those files are a classic console's disc in several files: "<console>/<game>/<file>" for one console
/// folder (ps1, dreamcast, saturn, pcecd) and one game, with at least one list of the disc's files
/// (.cue, .gdi, .m3u, .ccd) and only the kinds of file such a list names (tracks, images, subchannels).
bool IsDiscSet(const std::vector<DumpFile>& files);
/// The files a disc's list (its text) names that are not among `names` (lower-case, beside it), by
/// their name as written. A .ccd names none: its image and subchannel files share its name.
std::vector<std::string> DiscListMissing(std::string_view list_name, std::string_view text,
                                         const std::set<std::string>& names);

class DumpUpload {
public:
    /// A whole dump has about 1200 voice files for each of its languages: well over 10000.
    static constexpr std::size_t MaxFiles = 60000;
    static constexpr const char* FolderName = "God of War III Remastered";
    explicit DumpUpload(std::filesystem::path games);
    ~DumpUpload();
    DumpUploadStatus Snapshot() const;
    void SetAvailable(bool enabled);
    bool BlockForLocalOperation(); ///< False while bytes are arriving or the folder is published.
    void Cancel();
    void Suspend();
    void Resume();
    /// Starts an upload, or continues the pending one when it is the same folder.
    UploadResult Create(std::vector<DumpFile> files, bool developer);
    UploadResult Append(const std::string& id, std::uint64_t index, std::uint64_t offset, std::uint64_t length,
                        const UploadReader& reader);
    UploadResult Pause(const std::string& id);
    UploadResult Discard(const std::string& id);
    /// Only the library coordinator calls this, once the phase is "ready".
    std::string Finalize();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

} // namespace Jadyx
