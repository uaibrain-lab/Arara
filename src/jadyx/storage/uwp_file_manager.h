// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <functional>
#include <stop_token>
#include <string>
#include <vector>
#include <winrt/Windows.Storage.h>
#include "jadyx/storage/network_portal.h"
#include "jadyx/storage/system_import.h"
#include "jadyx/library/engine_settings.h"
#include <mutex>

namespace Jadyx {
struct GameFolderSource { std::string token; std::wstring name; };
struct FileSetupStatus {
    bool keys_ready{};
    unsigned firmware_files{};
    InstalledSystemVersions versions;
    std::vector<GameFolderSource> sources;
};
// Onboarding is independent of any emulator and never gates the library.
struct FirstUsePage {
    bool open{};
    unsigned step{}, choice{};
    bool bios_present{};
    bool checking{};
    bool persist_failed{};
    unsigned Count() const { return step==1||step==2?3:2; }
};
struct ConfigurationPanel {
    FirstUsePage first_use;
    bool open{};
    bool files{};
    EngineSettingsPage engines;
    bool busy{};
    size_t selected{};
    FileSetupStatus status;
    std::wstring notice;
    unsigned completed{}, total{};
    PortalStatus network;
    bool network_screen{};
    bool network_update{}; ///< The screen guides the app update instead of the file portal.
    size_t network_action{};
    std::vector<PortalAddress> network_addresses;
    size_t network_selected{};
    bool confirm_import{};
    std::wstring review_text;
};
/// Rows of the settings home, in order.
enum ConfigurationHomeRow : size_t { HomeSystem, HomeGraphics, HomeControllers, HomeFiles, HomeRowCount };
enum FileManagerNetworkRow : size_t { FilesNetwork = 5, FilesNetworkAddress, FilesNetworkCode, FilesSources };
// Global storage rows exclude Switch-specific imports (actions 1 through 4).
inline constexpr size_t GeneralFilesAction(size_t row) { return row == 0 ? 0 : row + 4; }
inline constexpr size_t GeneralFilesNetworkRow = FilesNetwork - 4;
static_assert(GeneralFilesAction(0)==0 && GeneralFilesAction(1)==FilesNetwork &&
              GeneralFilesAction(2)==FilesNetworkAddress && GeneralFilesAction(3)==FilesNetworkCode &&
              GeneralFilesAction(4)==FilesSources && GeneralFilesAction(5)==FilesSources+1);
static_assert(EngineSettingsCount(EngineSettingsPane::Switch)==5);
inline size_t ConfigurationRowCount(const ConfigurationPanel& panel) {
    return panel.files ? FilesSources - 4 + panel.status.sources.size() : HomeRowCount;
}
// The underlying file actions retain their established indices. Only the Switch
// submenu shows Switch keys, firmware, updates and DLC.
inline bool SwitchFiles(const ConfigurationPanel& panel){
    return panel.engines.pane==EngineSettingsPane::Switch;
}
inline size_t VisibleFileRow(const ConfigurationPanel& panel,size_t actual){
    return SwitchFiles(panel)||actual==0?actual:actual<FilesNetwork?0:actual-4;
}
inline size_t ActualFileRow(const ConfigurationPanel& panel,size_t visible){
    return SwitchFiles(panel)||visible==0?visible:visible+4;
}
inline size_t VisibleFileCount(const ConfigurationPanel& panel){
    return FilesSources+panel.status.sources.size()-(SwitchFiles(panel)?0:4);
}
inline size_t ConfigurationFirstRow(const ConfigurationPanel& panel) {
    return (panel.selected / 5) * 5;
}
struct FileImportProgress {
    std::atomic<unsigned> completed{};
    std::atomic<unsigned> total{};
    std::atomic<int> decision{}; // 0=pending, 1=install, 2=cancel
    std::atomic<bool> confirmation{};
    std::mutex review_mutex;
    std::wstring review_text;
};
// These operations run on an MTA worker while the guest is stopped.
FileSetupStatus ReadFileSetupStatus();
void ForgetGameFolder(std::string_view token);
std::string ImportSystemFiles(const winrt::Windows::Storage::StorageFolder& source,
                             FileImport kind, FileImportProgress& progress, std::stop_token stop);
bool HasUsableHeaderKey();
bool RunFileManagerGate(const std::function<void(std::string)>& diagnostic);
} // namespace Jadyx
