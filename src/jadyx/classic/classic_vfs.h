// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The files a core opens itself (a PlayStation CUE and its tracks), through the host: libretro's
// VFS interface, version 1. In a UWP app the C runtime only reaches the app's own folders; a game
// on a USB drive is opened here with CreateFile2FromApp, which the drive's access allows. Elsewhere
// it is the C library's FILE.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "jadyx/classic/libretro.h"

#ifdef _WIN32
#include <windows.h>
#if defined(WINAPI_FAMILY) && WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
#include <fileapifromapp.h>
#define CLASSIC_VFS_FROM_APP 1
#endif
#endif

struct retro_vfs_file_handle {
    std::string path;
#ifdef _WIN32
    HANDLE file{INVALID_HANDLE_VALUE};
#else
    std::FILE* file{};
#endif
};

namespace Jadyx::Classic::Vfs {

#ifdef _WIN32
inline std::wstring Wide(const char* utf8) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, nullptr, 0);
    std::wstring out(n > 0 ? static_cast<std::size_t>(n - 1) : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, utf8, -1, out.data(), n);
    for (auto& c : out) if (c == L'/') c = L'\\';
    return out;
}
#endif

inline const char* GetPath(retro_vfs_file_handle* stream) { return stream ? stream->path.c_str() : nullptr; }

inline retro_vfs_file_handle* Open(const char* path, unsigned mode, unsigned hints) {
    (void)hints;
    if (!path || !*path) return nullptr;
    auto handle = new retro_vfs_file_handle{path};
    const bool read = mode & RETRO_VFS_FILE_ACCESS_READ, write = mode & RETRO_VFS_FILE_ACCESS_WRITE;
    const bool keep = mode & RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING;
#ifdef _WIN32
    const DWORD access = (read ? GENERIC_READ : 0) | (write ? GENERIC_WRITE : 0);
    const DWORD disposition = !write ? OPEN_EXISTING : keep ? OPEN_ALWAYS : CREATE_ALWAYS;
    const auto wide = Wide(path);
#ifdef CLASSIC_VFS_FROM_APP
    handle->file = CreateFile2FromAppW(wide.c_str(), access, FILE_SHARE_READ, disposition, nullptr);
#else
    handle->file = CreateFileW(wide.c_str(), access, FILE_SHARE_READ, nullptr, disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
#endif
    if (handle->file == INVALID_HANDLE_VALUE) { delete handle; return nullptr; }
#else
    const char* fmode = !write ? "rb" : read ? (keep ? "r+b" : "w+b") : (keep ? "r+b" : "wb");
    handle->file = std::fopen(path, fmode);
    if (!handle->file && write && keep) handle->file = std::fopen(path, "w+b");
    if (!handle->file) { delete handle; return nullptr; }
#endif
    return handle;
}

inline int Close(retro_vfs_file_handle* stream) {
    if (!stream) return -1;
#ifdef _WIN32
    const bool ok = CloseHandle(stream->file);
#else
    const bool ok = std::fclose(stream->file) == 0;
#endif
    delete stream;
    return ok ? 0 : -1;
}

inline int64_t Size(retro_vfs_file_handle* stream) {
    if (!stream) return -1;
#ifdef _WIN32
    LARGE_INTEGER size{};
    return GetFileSizeEx(stream->file, &size) ? size.QuadPart : -1;
#else
    const long at = std::ftell(stream->file);
    if (at < 0 || std::fseek(stream->file, 0, SEEK_END)) return -1;
    const long end = std::ftell(stream->file);
    std::fseek(stream->file, at, SEEK_SET);
    return end;
#endif
}

inline int64_t Tell(retro_vfs_file_handle* stream) {
    if (!stream) return -1;
#ifdef _WIN32
    LARGE_INTEGER at{};
    return SetFilePointerEx(stream->file, {}, &at, FILE_CURRENT) ? at.QuadPart : -1;
#else
    return std::ftell(stream->file);
#endif
}

inline int64_t Seek(retro_vfs_file_handle* stream, int64_t offset, int position) {
    if (!stream) return -1;
#ifdef _WIN32
    const DWORD from = position == RETRO_VFS_SEEK_POSITION_CURRENT ? FILE_CURRENT
                     : position == RETRO_VFS_SEEK_POSITION_END     ? FILE_END
                                                                   : FILE_BEGIN;
    LARGE_INTEGER distance{}, at{};
    distance.QuadPart = offset;
    return SetFilePointerEx(stream->file, distance, &at, from) ? at.QuadPart : -1;
#else
    const int from = position == RETRO_VFS_SEEK_POSITION_CURRENT ? SEEK_CUR
                   : position == RETRO_VFS_SEEK_POSITION_END     ? SEEK_END
                                                                 : SEEK_SET;
    return std::fseek(stream->file, static_cast<long>(offset), from) ? -1 : std::ftell(stream->file);
#endif
}

inline int64_t Read(retro_vfs_file_handle* stream, void* buffer, uint64_t length) {
    if (!stream) return -1;
#ifdef _WIN32
    uint64_t total = 0;
    auto* out = static_cast<unsigned char*>(buffer);
    while (total < length) {
        const DWORD chunk = static_cast<DWORD>(std::min<uint64_t>(length - total, 1u << 30));
        DWORD got = 0;
        if (!ReadFile(stream->file, out + total, chunk, &got, nullptr)) return total ? static_cast<int64_t>(total) : -1;
        if (got == 0) break;
        total += got;
    }
    return static_cast<int64_t>(total);
#else
    return static_cast<int64_t>(std::fread(buffer, 1, length, stream->file));
#endif
}

inline int64_t Write(retro_vfs_file_handle* stream, const void* buffer, uint64_t length) {
    if (!stream) return -1;
#ifdef _WIN32
    uint64_t total = 0;
    const auto* in = static_cast<const unsigned char*>(buffer);
    while (total < length) {
        const DWORD chunk = static_cast<DWORD>(std::min<uint64_t>(length - total, 1u << 30));
        DWORD put = 0;
        if (!WriteFile(stream->file, in + total, chunk, &put, nullptr) || put == 0) return total ? static_cast<int64_t>(total) : -1;
        total += put;
    }
    return static_cast<int64_t>(total);
#else
    return static_cast<int64_t>(std::fwrite(buffer, 1, length, stream->file));
#endif
}

inline int Flush(retro_vfs_file_handle* stream) {
    if (!stream) return -1;
#ifdef _WIN32
    return FlushFileBuffers(stream->file) ? 0 : -1;
#else
    return std::fflush(stream->file) ? -1 : 0;
#endif
}

inline int Remove(const char* path) {
    if (!path) return -1;
#ifdef CLASSIC_VFS_FROM_APP
    return DeleteFileFromAppW(Wide(path).c_str()) ? 0 : -1;
#elif defined(_WIN32)
    return DeleteFileW(Wide(path).c_str()) ? 0 : -1;
#else
    return std::remove(path) ? -1 : 0;
#endif
}

inline int Rename(const char* old_path, const char* new_path) {
    if (!old_path || !new_path) return -1;
#ifdef CLASSIC_VFS_FROM_APP
    return MoveFileFromAppW(Wide(old_path).c_str(), Wide(new_path).c_str()) ? 0 : -1;
#elif defined(_WIN32)
    return MoveFileExW(Wide(old_path).c_str(), Wide(new_path).c_str(), MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
#else
    return std::rename(old_path, new_path) ? -1 : 0;
#endif
}

/// Version 1: the file functions.
inline retro_vfs_interface* Interface() {
    static retro_vfs_interface vfs = [] {
        retro_vfs_interface v{};
        v.get_path = GetPath; v.open = Open; v.close = Close; v.size = Size; v.tell = Tell; v.seek = Seek;
        v.read = Read; v.write = Write; v.flush = Flush; v.remove = Remove; v.rename = Rename;
        return v;
    }();
    return &vfs;
}

} // namespace Jadyx::Classic::Vfs
