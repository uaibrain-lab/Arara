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
/// What each emulator that needs the player's own files has, for the assistant's checklist. Read on
/// any thread: it only looks at local folders.
struct SetupChecklist {
    bool switch_files{}; ///< prod.keys and the firmware.
    bool ps2_bios{};
    bool psx_bios{};     ///< The PlayStation's, for SwanStation.
    bool AllReady() const { return switch_files && ps2_bios && psx_bios; }
    friend bool operator==(const SetupChecklist&, const SetupChecklist&) = default;
};
SetupChecklist ReadSetupChecklist();
// Onboarding is independent of any emulator and never gates the library. Three steps: welcome, what
// is ready (files by the Portal, a drive, or later), then the games (the Portal, a drive, or later).
struct FirstUsePage {
    static constexpr unsigned Steps = 3;
    bool open{};
    unsigned step{}, choice{};
    SetupChecklist ready;  ///< As last seen by step 1.
    bool has_games{};      ///< As last seen by step 2.
    bool checking{};
    bool persist_failed{};
    /// Step 0: start or later. Steps 1 and 2: the portal, a USB drive, then on.
    unsigned Count() const { return step==0?2:3; }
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
// ConfigurationPanel::selected always holds the action (0 to 4, then FileManagerNetworkRow), never
// the row on screen: only drawing and moving convert. The global page leaves out Switch's imports,
// actions 1 to 4.
inline constexpr size_t FileRowOf(bool switch_files, size_t action) {
    return switch_files || action == 0 ? action : action < FilesNetwork ? 0 : action - 4;
}
inline constexpr size_t FileActionOf(bool switch_files, size_t row) {
    return switch_files || row == 0 ? row : row + 4;
}
static_assert([] {
    for (size_t action = 0; action < FilesSources + 4; ++action) {
        if (FileActionOf(true, FileRowOf(true, action)) != action) return false;
        if ((action == 0 || action >= FilesNetwork) && FileActionOf(false, FileRowOf(false, action)) != action) return false;
    }
    return FileActionOf(false, 1) == FilesNetwork;
}());
static_assert(EngineSettingsCount(EngineSettingsPane::Switch)==4);
inline size_t ConfigurationRowCount(const ConfigurationPanel& panel) {
    return panel.files ? FilesSources - 4 + panel.status.sources.size() : HomeRowCount;
}
// The underlying file actions retain their established indices. Only the Switch
// submenu shows Switch keys, firmware, updates and DLC.
inline bool SwitchFiles(const ConfigurationPanel& panel){
    return panel.engines.pane==EngineSettingsPane::Switch;
}
inline size_t VisibleFileRow(const ConfigurationPanel& panel,size_t actual){
    return FileRowOf(SwitchFiles(panel),actual);
}
inline size_t ActualFileRow(const ConfigurationPanel& panel,size_t visible){
    return FileActionOf(SwitchFiles(panel),visible);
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
/// The player's one folder (a drive's root too, or a folder right inside it): prod.keys and then the
/// firmware, whichever are there. Same return as ImportSystemFiles.
std::string ImportSwitchFolder(const winrt::Windows::Storage::StorageFolder& chosen,
                              FileImportProgress& progress, std::stop_token stop);
/// The PS2 BIOS files of a folder, checked and copied; the first becomes the active one.
std::string ImportPs2BiosFolder(const winrt::Windows::Storage::StorageFolder& chosen,
                               FileImportProgress& progress, std::stop_token stop);
/// Everything the emulators need from one folder or drive: Switch keys and firmware, then the PS2's
/// and the PlayStation's BIOS. Empty when something came; otherwise what was missing or failed.
std::string ImportSetupFolder(const winrt::Windows::Storage::StorageFolder& chosen,
                              FileImportProgress& progress, std::stop_token stop);
bool HasUsableHeaderKey();
bool RunFileManagerGate(const std::function<void(std::string)>& diagnostic);
} // namespace Jadyx
