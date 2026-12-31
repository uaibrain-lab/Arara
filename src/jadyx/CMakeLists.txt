# SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
# SPDX-License-Identifier: GPL-3.0-or-later

# jadyx: the headless GATE-2 boot frontend for the Xbox/UWP AppContainer.
# A CoreApplication IFrameworkView that brings up Core::System with the Null renderer and runs a
# homebrew NRO through the JIT. Only built for the WindowsStore (UWP) target.

add_executable(jadyx WIN32
    app/boot_config.cpp
    app/boot_config.h
    app/boot_crash.cpp
    app/boot_crash.h
    app/engine_recovery.cpp
    app/engine_recovery.h
    app/boot_diag.cpp
    app/boot_diag.h
    app/boot_renderer_decls.h
    app/boot_session.cpp
    app/boot_session.h
    app/boot_settings.cpp
    app/boot_settings.h
    app/boot_state.h
    app/freeze_watch.cpp
    app/freeze_watch.h
    app/headless_emu_window.h
    app/session_memory.cpp
    app/session_memory.h
    app/session_menu.cpp
    app/session_menu.h
    app/user_data_seed.cpp
    app/user_data_seed.h
    app/uwp_boot.cpp
    app/native_classic.cpp
    app/native_classic.h
    classic/classic_achievements.cpp
    classic/classic_achievements.h
    classic/classic_chd_reader.cpp
    classic/classic_chd_reader.h
    classic/classic_audio.h
    classic/classic_core.cpp
    classic/classic_core.h
    classic/classic_netplay.h
    classic/classic_netplay_options.h
    classic/classic_netplay_room.cpp
    classic/classic_netplay_room.h
    classic/classic_netplay_socket.h
    classic/classic_menu.h
    classic/classic_states.h
    classic/classic_systems.h
    classic/classic_vfs.h
    classic/libretro.h
    pulse/pulse_gate.cpp
    pulse/pulse_gate.h
    pulse/pulse_sessions.cpp
    pulse/pulse_sessions.h
    library/favorites.cpp
    library/favorites.h
    library/foreign_game_files.h
    library/game_removal.cpp
    library/game_removal.h
    library/play_history.cpp
    library/play_history.h
    library/portal_library.cpp
    library/portal_library.h
    library/save_transfer.cpp
    library/save_transfer.h
    library/x360_content.cpp
    library/x360_content.h
    library/x360_content_page.cpp
    library/x360_content_page.h
    library/x360_player.cpp
    library/x360_player.h
    pulse/pulse_screen.cpp
    pulse/pulse_screen.h
    pulse/pulse_store_gate.cpp
    pulse/pulse_store_gate.h
    app/alloc_watch.cpp
    app/alloc_watch.h
    app/cpu_probe.cpp
    app/cpu_probe.h
    input/uwp_input.cpp
    input/uwp_input.h
    library/library_session.cpp
    library/library_session.h
    library/library_session_game_options.cpp
    library/library_session_input.cpp
    library/library_session_network.cpp
    library/library_session_pages.cpp
    library/library_session_scan.cpp
    library/uwp_library.cpp
    library/uwp_library_canvas.cpp
    library/uwp_library_canvas.h
    library/uwp_library.h
    library/game_library.h
    library/controller_sections.h
    library/library_layout.h
    library/uwp_library_metadata.cpp
    library/uwp_library_metadata.h
    storage/uwp_rom_storage.cpp
    storage/uwp_rom_storage.h
    storage/uwp_file_manager.cpp
    storage/uwp_file_manager.h
    storage/storage_location.h
    storage/network_portal.cpp
    storage/network_portal.h
    storage/log_export.cpp
    storage/log_export.h
    storage/network_portal_logo.h
    storage/network_portal_page.h
    storage/portal_fault_log.cpp
    storage/portal_fault_log.h
    storage/drive_saves.cpp
    storage/drive_saves.h
    storage/uwp_drive_saves.cpp
    storage/uwp_drive_saves.h
    storage/dump_upload.cpp
    storage/dump_upload.h
    storage/nsp_upload.cpp
    storage/nsp_upload.h
    storage/nsp_import.cpp
    storage/nsp_import.h
    storage/system_import.cpp
    storage/system_import.h
    storage/system_upload.cpp
    storage/system_upload.h
    storage/network_import_gate.cpp
    storage/network_import_gate.h
    storage/storage_path.h
    input/uwp_pro_controller.cpp
    input/uwp_controllers.cpp
    input/uwp_controllers.h
    # Interface languages: one catalog per language under locales/ (localization.h).
    i18n/localization.cpp
    i18n/localization.h
    i18n/locales/catalogs.h
    i18n/locales/registry.cpp
    i18n/locales/en.cpp
    i18n/locales/es.cpp
    i18n/locales/pt_br.cpp
    ui/ui_text.h
    # Settings > System and the library's on-disk metadata cache.
    settings/system_settings.h
    settings/nacp_language.h
    settings/system_page.h
    settings/upscaling.h
    # Settings > Graphics and each game's own.
    settings/graphics_settings.h
    settings/graphics_page.h
    settings/online_page.h
    ui/text_entry.h
    ui/text_entry_panel.cpp
    ui/text_entry_panel.h
    # The keyboard games open to ask for text, over the running game.
    game/game_keyboard.h
    game/uwp_software_keyboard.cpp
    game/uwp_software_keyboard.h
    settings/uwp_system_settings.cpp
    settings/uwp_system_settings.h
    library/library_cache.cpp
    library/library_cache.h
    storage/atomic_file.h
    storage/utf8.h
    # Drawing shared by the library and the in-game menu (real text over the paused game).
    ui/qr_code.cpp
    ui/qr_code.h
    ui/ui_icon.h
    ui/ui_fonts.cpp
    ui/ui_fonts.h
    ui/launch_splash.cpp
    ui/launch_splash.h
    ui/ps2_pad.cpp
    ui/ui_painter.cpp
    ui/ui_painter.h
    ui/tween.h
    game/motion_view.cpp
    game/motion_view.h
    input/motion_emu.h
    input/dsu_protocol.h
    input/dsu_client.cpp
    input/dsu_client.h
    input/dsu_status.h
    input/dsu_text.h
    input/rumble_settings.h
    input/controller_basics.h
    game/game_menu_surface.cpp
    game/game_menu_surface.h
    game/engine_menu_view.h
    game/game_screenshot.cpp
    game/game_screenshot.h
    # Per-game options and cheats: local files, the online database, hot changes in game.
    content/content_model.h
    content/content_inspector.cpp
    content/content_store.cpp
    content/content_actions.cpp
    content/content_actions.h
    content/content_service.cpp
    content/content_session.cpp
    content/content_view.cpp
    library/app_mode.h
    library/game_options_page.h
    amiibo/amiibo_store.cpp
    amiibo/amiibo_store.h
    game/amiibo_page.h
    cheats/cheat_catalog.h
    cheats/cheat_db.cpp
    cheats/cheat_db.h
    cheats/cheat_fetcher.cpp
    cheats/cheat_fetcher.h
    cheats/cheat_session.cpp
    cheats/cheat_session.h
    cheats/cheat_store.cpp
    cheats/cheat_store.h
    cheats/cheats_page.h
    cheats/cheats_view.cpp
    cheats/cheats_view.h
    # Memory Edit: search and change a value the player sees, without moving the guest's memory.
    memory_edit/jme_guest_memory.cpp
    memory_edit/jme_guest_memory.h
    memory_edit/jme_matcher.cpp
    memory_edit/jme_matcher.h
    memory_edit/jme_page.h
    memory_edit/jme_results.cpp
    memory_edit/jme_results.h
    memory_edit/jme_scanner.cpp
    memory_edit/jme_scanner.h
    memory_edit/jme_screen.cpp
    memory_edit/jme_screen.h
    memory_edit/jme_session.cpp
    memory_edit/jme_session.h
    memory_edit/jme_value.h
    # Per-game mods: archives (zip, 7z, rar) read through libarchive, installed into load/, with
    # their order, conflicts and on/off state handed to the loader at boot; and the store
    # (GameBanana, the CNX index) that downloads them, resuming and checking each file.
    mods/archive_volumes.h
    mods/cnx_index.cpp
    mods/cnx_index.h
    mods/game_romfs.cpp
    mods/game_romfs.h
    mods/gamebanana.cpp
    mods/gamebanana.h
    mods/mod_analysis.h
    mods/mod_archive.cpp
    mods/mod_archive.h
    mods/mod_downloads.cpp
    mods/mod_downloads.h
    mods/mod_inspect.cpp
    mods/mod_inspect.h
    mods/mod_installer.cpp
    mods/mod_installer.h
    mods/mod_layout.cpp
    mods/mod_layout.h
    mods/mod_manifest.cpp
    mods/mod_manifest.h
    mods/mod_model.h
    mods/mod_session.cpp
    mods/mod_session.h
    mods/mod_settings.cpp
    mods/mod_settings.h
    mods/mod_store.cpp
    mods/mod_store.h
    mods/mod_thumbnails.cpp
    mods/mod_thumbnails.h
    network/http.cpp
    network/retroachievements_http.h
    network/icmp_echo.cpp
    network/icmp_echo.h
    network/nextendo/api_types.cpp
    network/nextendo/api_types.h
    network/nextendo/bcat_package.cpp
    network/nextendo/bcat_package.h
    network/nextendo/bcat_sync.cpp
    network/nextendo/bcat_sync.h
    network/nextendo/catalog_rows.cpp
    network/nextendo/catalog_rows.h
    network/nextendo/link_monitor.cpp
    network/nextendo/link_monitor.h
    network/nextendo/link_stats.cpp
    network/nextendo/link_stats.h
    network/nextendo/network_mode.h
    network/nextendo/pkce.cpp
    network/nextendo/pkce.h
    network/nextendo/preferences.cpp
    network/nextendo/preferences.h
    network/nextendo/service.cpp
    network/nextendo/service.h
    network/nextendo/session.cpp
    network/nextendo/session.h
    network/error_report.cpp
    network/error_report.h
    network/online_rooms.cpp
    network/online_rooms.h
    network/room_ping.h
    updates/package_validation.cpp
    updates/package_deployment.cpp
    updates/update_storage.cpp
    updates/update_policy.cpp
    updates/updater.cpp
    mods/mod_web.cpp
    mods/mod_web.h
    mods/mods_page.h
    mods/mods_view.cpp
    mods/mods_view.h
    mods/work_queue.h
)

# The Vulkan Memory Allocator implementation, for the Vulkan renderer when it is built.
if (ENABLE_VULKAN)
    target_sources(jadyx PRIVATE app/vma_impl.cpp)
endif()

# core transitively pulls common/video_core/audio_core/hid_core/dynarmic etc.; name the ones we touch
# directly so the dependency graph is explicit. frontend_common provides PlayTimeManager (pulled by
# core's NS query service); input_common the virtual_gamepad engine that uwp_input.cpp feeds;
# dynarmic the JIT's committed code size for the diag's memory split.
target_link_libraries(jadyx PRIVATE common core network video_core audio_core frontend_common hid_core
                                        input_common SDL3::SDL3 dynarmic::dynarmic LibArchive::Read
                                        OpenSSL::Crypto zstd::zstd)

# WinRT (CoreApplication, IFrameworkView, ApplicationData) comes from the Store umbrella import lib.
target_link_libraries(jadyx PRIVATE WindowsApp.lib)
target_link_libraries(jadyx PRIVATE d3d11 d3d12 d3dcompiler d2d1 dwrite dxgi dxguid windowscodecs xaudio2.lib)

# Win32 networking used by core's network_interface (ConvertLengthToIpv4Mask etc.), plus crypt32 +
# user32 which the from-source OpenSSL pulls (cert store + its fatal-error/service-detection code).
target_link_libraries(jadyx PRIVATE iphlpapi ws2_32 crypt32 user32)

# RetroAchievements for the classic consoles: RetroAchievements' own library (externals/rcheevos,
# MIT), a C library built by its own warning rules and without this tree's C++-only options.
get_directory_property(_arara_rc_saved COMPILE_OPTIONS)
set(_arara_rc_options ${_arara_rc_saved})
list(FILTER _arara_rc_options EXCLUDE REGEX "^/we[0-9]+$|^/std:c\\+\\+|^/EHsc$|^/GR-$|^/permissive-$|^/volatile:iso$|^/Zc:")
set_directory_properties(PROPERTIES COMPILE_OPTIONS "${_arara_rc_options}")
set(ARARA_LIBRETRO_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/classic")
add_subdirectory("${CMAKE_SOURCE_DIR}/externals/rcheevos" "${CMAKE_CURRENT_BINARY_DIR}/rcheevos" EXCLUDE_FROM_ALL)
# libchdr (externals/libchdr, BSD-3-Clause): RetroAchievements' hash of a compressed disc (.chd).
add_subdirectory("${CMAKE_SOURCE_DIR}/externals/libchdr" "${CMAKE_CURRENT_BINARY_DIR}/libchdr" EXCLUDE_FROM_ALL)
set_directory_properties(PROPERTIES COMPILE_OPTIONS "${_arara_rc_saved}")
target_link_libraries(jadyx PRIVATE rcheevos arara_chdr)

# Achievement core is supplied as a pinned local checkout and an explicit
# x64 UWP SQLite static library. Do not resolve a desktop SQLite by accident.
set(ARARA_ACHIEVEMENTS_SOURCE_DIR "" CACHE PATH "Pinned local achievementstest checkout")
set(ARARA_ACHIEVEMENTS_SQLITE_LIBRARY "" CACHE FILEPATH "x64 UWP SQLite static library")
set(ARARA_ACHIEVEMENTS_SQLITE_INCLUDE_DIR "" CACHE PATH "Matching SQLite include directory")
set(ARARA_ACHIEVEMENTS_SQLITE_SOURCE_DIR "" CACHE PATH "SQLite amalgamation source (compiled as UWP in this build)")
if (ARARA_ACHIEVEMENTS_SOURCE_DIR)
    if(NOT EXISTS "${ARARA_ACHIEVEMENTS_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "Arara achievements: missing core source checkout")
    endif()
    # The core and SQLite are built by their own warning rules: this tree's /we errors are its own.
    get_directory_property(_arara_options COMPILE_OPTIONS)
    set(_arara_external_options ${_arara_options})
    list(FILTER _arara_external_options EXCLUDE REGEX "/we[0-9]+")
    set_directory_properties(PROPERTIES COMPILE_OPTIONS "${_arara_external_options}")
    if(ARARA_ACHIEVEMENTS_SQLITE_SOURCE_DIR)
        if(ARARA_ACHIEVEMENTS_SQLITE_LIBRARY OR ARARA_ACHIEVEMENTS_SQLITE_INCLUDE_DIR)
            message(FATAL_ERROR "Select either SQLite source or explicit UWP library/header, not both")
        endif()
        include(AraraSqlite)
        arara_add_sqlite_source("${ARARA_ACHIEVEMENTS_SQLITE_SOURCE_DIR}")
    else()
        foreach(_required IN ITEMS
            "${ARARA_ACHIEVEMENTS_SQLITE_LIBRARY}"
            "${ARARA_ACHIEVEMENTS_SQLITE_INCLUDE_DIR}/sqlite3.h")
            if (NOT EXISTS "${_required}" OR IS_DIRECTORY "${_required}")
                message(FATAL_ERROR "Arara achievements: missing required input: ${_required}")
            endif()
        endforeach()
        if(TARGET SQLite::SQLite3)
            message(FATAL_ERROR "Arara achievements: existing SQLite target needs explicit UWP compatibility review")
        endif()
        set(SQLite3_LIBRARY "${ARARA_ACHIEVEMENTS_SQLITE_LIBRARY}")
        set(SQLite3_INCLUDE_DIR "${ARARA_ACHIEVEMENTS_SQLITE_INCLUDE_DIR}")
    endif()
    add_subdirectory("${ARARA_ACHIEVEMENTS_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/achievements-core" EXCLUDE_FROM_ALL)
    set_directory_properties(PROPERTIES COMPILE_OPTIONS "${_arara_options}")
    target_link_libraries(jadyx PRIVATE arara_achievements)
    target_compile_definitions(jadyx PRIVATE ARARA_ACHIEVEMENTS_ENABLED=1)
    target_sources(jadyx PRIVATE achievements/achievement_runtime.h achievements/profile_portal.h
        achievements/play_recorder.h achievements/trophy_package.h achievements/gow3_trophies.h achievements/gow3_trophies.cpp
        achievements/xenia_play.h achievements/xenia_play.cpp
        achievements/achievement_portal_review.cpp achievements/profile_library.cpp achievements/profile_navigation.cpp achievements/profile_navigation.h)
endif()

# The HostMemory *FromApp path keys off this for the common headers it includes here too.
target_compile_definitions(jadyx PRIVATE YUZU_UWP_APPCONTAINER=1)

# Error report collector: its address comes from the build machine (env JADYX_REPORT_URL), never
# from the repository, and goes into the binary XOR-masked so it is not a plain string. Without
# the variable the reports are off. Read at configure time: re-run CMake after changing it.
set(JADYX_REPORT_SEED 167)
set(JADYX_REPORT_STEP 59)
set(_report_url "$ENV{JADYX_REPORT_URL}")
set(_report_bytes "")
# Values piped through Windows PowerShell arrive with a UTF-8 BOM and a trailing newline. Either
# one baked into the binary makes every report go to an address that does not exist.
string(STRIP "${_report_url}" _report_url)
string(HEX "${_report_url}" _report_hex)
if (_report_hex MATCHES "^efbbbf")
    string(SUBSTRING "${_report_url}" 3 -1 _report_url)
    string(STRIP "${_report_url}" _report_url)
    string(HEX "${_report_url}" _report_hex)
endif()
string(LENGTH "${_report_hex}" _report_hex_len)
math(EXPR _report_len "${_report_hex_len} / 2")
if (_report_len GREATER 0)
    if (NOT _report_url MATCHES "^https?://[^ \t\r\n]+$")
        message(FATAL_ERROR "jadyx: JADYX_REPORT_URL is not a plain http(s) URL")
    endif()
    math(EXPR _report_last "${_report_len} - 1")
    foreach (_i RANGE ${_report_last})
        math(EXPR _at "${_i} * 2")
        string(SUBSTRING "${_report_hex}" ${_at} 2 _byte)
        math(EXPR _masked "0x${_byte} ^ ((${JADYX_REPORT_SEED} + ${_i} * ${JADYX_REPORT_STEP}) % 256)"
             OUTPUT_FORMAT HEXADECIMAL)
        string(APPEND _report_bytes "${_masked},")
    endforeach()
    message(STATUS "jadyx: error reports on")
else()
    message(STATUS "jadyx: error reports off (JADYX_REPORT_URL not set)")
endif()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/jadyx_report_endpoint.h" CONTENT
"// Generated by src/jadyx/CMakeLists.txt from JADYX_REPORT_URL. Do not commit.
#pragma once
#include <array>
#include <cstdint>
namespace Jadyx::ErrorReport::Endpoint {
inline constexpr unsigned Seed = @JADYX_REPORT_SEED@;
inline constexpr unsigned Step = @JADYX_REPORT_STEP@;
inline constexpr std::array<std::uint8_t, @_report_len@> Masked{@_report_bytes@};
}
")
target_include_directories(jadyx PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

# C++/WinRT needs C++20 + exceptions.
target_compile_features(jadyx PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(jadyx PRIVATE /EHsc)
    # AppContainer executable: required for a sideloadable UWP package.
    target_link_options(jadyx PRIVATE /APPCONTAINER)
    # The native GoW III guest encodes stack addresses in 40 bits. The
    # executable, not the loaded engine DLL, controls process high entropy.
    # Keep ordinary ASLR enabled; actual stack bounds are also checked in
    # the motor before guest execution. This is a process-wide PE setting.
    option(JADYX_GOW3_LOW_STACK "Use ordinary ASLR for embedded GoW III stack compatibility" ON)
    if(JADYX_GOW3_LOW_STACK)
        target_link_options(jadyx PRIVATE /HIGHENTROPYVA:NO /DYNAMICBASE)
    endif()
    # 8 MiB stack reserve for every thread created with the default size (ours, the pipeline
    # workers, and the driver's own). The driver's shader compiler recursed past the 1 MiB default
    # on pixel shaders with large private arrays and the process died of a stack overflow. Only
    # address space is reserved; pages are committed as the stack grows.
    target_link_options(jadyx PRIVATE /STACK:8388608)
    # CRT bridge for the two bundled prebuilt deps that are /MT and have NO from-source path on Windows:
    # ffmpeg (Eden disables YUZU_USE_EXTERNAL_FFMPEG on WIN32) and SDL3. They inject /DEFAULTLIB:LIBCMT,
    # which the /MD Store-CRT app can't satisfy; ignoring it forces their CRT symbols onto the app's
    # single /MD MSVCRT. OpenSSL + sirit are already proper from-source /MD (CMakeLists WindowsStore
    # blocks), so this redirect now covers only ffmpeg/SDL3. PROPER FIX (DEVOPS hardening): a /MD ffmpeg
    # for UWP (+ from-source /MD SDL3) so this line can be dropped.
    target_link_options(jadyx PRIVATE /NODEFAULTLIB:LIBCMT)
    # Delay-load the imports the Xbox AppContainer may not provide and that a HEADLESS boot never calls,
    # so a missing one can't fail ACTIVATION (a hard import of an absent DLL = app won't launch, before
    # any code/log). Covers the WiFi extension API set (wifi_scanner.cpp) + SDL3's desktop device/IME/
    # timer DLLs (device enumeration is restricted in the Xbox sandbox). The loader binds each only on
    # first call, which the headless NRO boot never makes; delay-loading present DLLs is harmless.
    foreach(_dl
            ext-ms-win-networking-wlanapi-l1-1-0.dll
            setupapi.dll hid.dll winmm.dll imm32.dll
            ws2_32.dll iphlpapi.dll crypt32.dll
            user32.dll)  # user32: pulled by from-source OpenSSL's fatal-error MessageBox path,
                         # never hit on a clean headless boot (per CORE PR #10 follow-up)
        target_link_options(jadyx PRIVATE "/DELAYLOAD:${_dl}")
    endforeach()
    # delayimp.lib (the /DELAYLOAD helper) ships only in the desktop lib dir, not the Store-CRT LIB
    # path the uwp env points at, so reference it by full path via vcvars' VCToolsInstallDir.
    if (DEFINED ENV{VCToolsInstallDir})
        target_link_libraries(jadyx PRIVATE "$ENV{VCToolsInstallDir}lib/x64/delayimp.lib")
    else()
        target_link_libraries(jadyx PRIVATE delayimp.lib)
    endif()
endif()

# Optional Xenia development staging. Runtime binding is exclusively via
# LoadPackagedLibrary/GetProcAddress; no hard or delay import is required.
set(JADYX_XENIA_RUNTIME_DIR "" CACHE PATH "Built embedded Xenia DLL directory")
set(JADYX_XENIA_SOURCE_DIR "" CACHE PATH "Matching clean Xenia source checkout")
if(JADYX_XENIA_RUNTIME_DIR)
    if(NOT JADYX_XENIA_SOURCE_DIR)
        message(FATAL_ERROR "JADYX_XENIA_SOURCE_DIR is required to verify the runtime revision and license")
    endif()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    # Use the same architecture, exports, provenance and collision checks as
    # package-appx.ps1. The marker is mandatory for NativeXeniaStaged().
    # Repeated builds may reuse only an identical verified payload.
    add_custom_target(jadyx_stage_xenia
        COMMAND "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/tools/xbox/stage-embedded-xenia.py"
            "${JADYX_XENIA_RUNTIME_DIR}"
            "$<TARGET_FILE_DIR:jadyx>"
            "${JADYX_XENIA_SOURCE_DIR}"
            --reuse-identical
        COMMENT "Verifying and staging embedded Xenia runtime and marker"
        VERBATIM)
    add_dependencies(jadyx_stage_xenia jadyx)
endif()

# The library's screens drawn on a PC and saved as pictures (tools/xbox/tests/library-screens.cpp,
# run by run-library-screens.ps1): jadyx's own objects, but the app's entry, linked again as a
# console program, so nothing is compiled twice. Built only when asked for.
get_target_property(_jadyx_sources jadyx SOURCES)
set(_jadyx_objects)
foreach(_source IN LISTS _jadyx_sources)
    if(_source MATCHES "\\.(cpp|c)$" AND NOT _source MATCHES "^app/uwp_boot\\.cpp$" AND NOT IS_ABSOLUTE "${_source}")
        list(APPEND _jadyx_objects "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/jadyx.dir/${_source}.obj")
    endif()
endforeach()
set_source_files_properties(${_jadyx_objects} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
add_executable(arara_screens EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tools/xbox/tests/library-screens.cpp" ${_jadyx_objects})
add_dependencies(arara_screens jadyx)
target_include_directories(arara_screens PRIVATE $<TARGET_PROPERTY:jadyx,INCLUDE_DIRECTORIES>)
target_compile_definitions(arara_screens PRIVATE $<TARGET_PROPERTY:jadyx,COMPILE_DEFINITIONS>)
target_compile_options(arara_screens PRIVATE $<TARGET_PROPERTY:jadyx,COMPILE_OPTIONS>)
target_compile_features(arara_screens PRIVATE cxx_std_20)
get_target_property(_jadyx_libraries jadyx LINK_LIBRARIES)
target_link_libraries(arara_screens PRIVATE ${_jadyx_libraries})
# Its link as jadyx's, but outside the app container: a console program a PC runs as is.
get_target_property(_jadyx_link_options jadyx LINK_OPTIONS)
if(_jadyx_link_options)
    list(REMOVE_ITEM _jadyx_link_options /APPCONTAINER)
    target_link_options(arara_screens PRIVATE ${_jadyx_link_options})
endif()
if(MSVC)
    target_link_options(arara_screens PRIVATE /SUBSYSTEM:CONSOLE)
endif()
