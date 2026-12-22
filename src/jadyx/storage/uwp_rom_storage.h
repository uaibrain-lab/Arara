// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <memory>
#include <functional>
#include <stop_token>
#include <string>
#include <vector>
#include <winrt/Windows.Storage.h>
#include "core/file_sys/vfs/vfs_types.h"
#include "jadyx/library/game_library.h"

namespace Jadyx {
// FutureAccessList is the persisted source catalog. Unavailable tokens remain
// there so reconnecting a USB does not silently forget the user's library.
std::string RememberGameFolder(const winrt::Windows::Storage::StorageFolder& folder);
std::string RememberContentFolder(const winrt::Windows::Storage::StorageFolder& folder);
LibraryScan ScanExternalGameFolders(std::stop_token stop);
FileSys::VirtualFilesystem MakeUwpFilesystem();
struct StorageBrowserEntry { std::string path; std::wstring name; bool folder{}; std::uint64_t size{}; };
std::vector<StorageBrowserEntry> ContentFolderSources();
std::vector<StorageBrowserEntry> BrowseStorageFolder(std::string_view path, std::stop_token stop);
/// The folders in `path`, and the files `keep` accepts (by their UTF-8 name).
std::vector<StorageBrowserEntry> BrowseStorageFolder(std::string_view path, std::stop_token stop,
                                                     const std::function<bool(std::string_view)>& keep);
std::uint64_t StorageFileStamp(std::string_view path);
bool ConsumeStorageReadFailure();
// Bounded preflight, run on an MTA worker before starting the guest. Reports
// access/removal errors in the library instead of closing the application.
std::string CheckExternalGame(std::string_view path);
// MTA worker only. Resolve a game-folder token to a native path only if
// the same AppContainer can open it read-only via FromApp. Empty on failure.
std::wstring ResolveDirectExternalGame(std::string_view path);
/// The same for any authorized folder, not only those with games.
std::wstring ResolveAuthorizedFile(std::string_view path);
/// MTA worker only. Renames a game's file where it is (the console's folder or a drive's) and gives
/// its new path; empty when it could not, or a file of that name is already there.
std::string RenameGameFile(std::string_view path, std::string_view new_name);
// MTA worker only; validates the selected GoW III dump and resolves its native
// directory for the existing loader. Empty for invalid or broker-only paths.
std::wstring ResolveDirectGow3Dump(std::string_view path);
// Opt-in AppContainer gate against a sparse fixture prepared by rom-storage-gate.ps1.
bool RunRomStorageGate(bool restore, const std::function<void(std::string)>& diagnostic);
} // namespace Jadyx
