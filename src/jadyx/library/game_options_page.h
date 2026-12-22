// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The selected game's management tabs. Selecting a category activates its pane directly;
// Down moves into the pane; its hero can fold while both navigation bars remain visible.

#include <array>
#include <cstddef>
#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

#include "jadyx/i18n/localization.h"
#include "jadyx/ui/ui_icon.h"
#include "jadyx/library/ps2_binding_wizard.h"
#include "jadyx/library/gow3_graphics_settings.h"
#include "jadyx/library/xenia_display_settings.h"

namespace Jadyx {

/// Pulse's pane shows the kept session and Remove's what deleting the game takes with it. Both
/// act in place and only on a second confirmation. Graphics' pane holds the game's own graphics
/// settings (graphics_page.h), changed in place like Settings > Graphics.
enum class GameOption : std::uint8_t { Cheats, Mods, Updates, Dlc, Pulse, Remove, Graphics, Favorite, Ps2Graphics, Ps2Audio, Ps2Controls, Ps2System, Ps2Saves, Gow3Graphics, X360Content, X360Graphics,
                                  Edit /* the name and cover the library shows (library_overrides.h) */ };

inline std::optional<Ps2Page> Ps2OptionPage(GameOption option) {
    switch (option) {
    case GameOption::Ps2Graphics: return Ps2Page::Graphics;
    case GameOption::Ps2Audio: return Ps2Page::Audio;
    case GameOption::Ps2Controls: return Ps2Page::Controls;
    case GameOption::Ps2System: return Ps2Page::System;
    case GameOption::Ps2Saves: return Ps2Page::Saves;
    default: return std::nullopt;
    }
}

/// The options shown, in order.
inline std::span<const GameOption> GameOptions(bool foreign = false, bool ps2 = false, bool gow3 = false, bool classic = false) {
    // A classic console's game keeps its picture and states in its own in-game menu: here, only the pin.
    static constexpr std::array classic_options{GameOption::Favorite, GameOption::Edit};
    if (classic) return classic_options;
    static constexpr std::array gow3_options{GameOption::Gow3Graphics, GameOption::Favorite, GameOption::Edit};
    if (gow3) return gow3_options;
    static constexpr std::array ps2_options{GameOption::Ps2Graphics, GameOption::Ps2Audio, GameOption::Ps2Controls,
        GameOption::Ps2System, GameOption::Ps2Saves, GameOption::Favorite, GameOption::Edit};
    if (ps2) return ps2_options;
    static constexpr std::array native_options{GameOption::X360Content, GameOption::X360Graphics, GameOption::Favorite, GameOption::Edit}; // Xbox 360: the only one left.
    if (foreign) return native_options;
    static constexpr std::array options{GameOption::Mods, GameOption::Cheats, GameOption::Updates,
                                        GameOption::Dlc, GameOption::Graphics, GameOption::Pulse,
                                        GameOption::Edit, GameOption::Remove};
    return options;
}

/// False for the panes that act in place (with a second press) instead of opening a manager.
inline bool GameOptionHasManager(GameOption option) {
    return option != GameOption::Pulse && option != GameOption::Remove && option != GameOption::Graphics &&
           option != GameOption::Favorite && option != GameOption::Gow3Graphics && option != GameOption::X360Graphics &&
           option != GameOption::Edit && !Ps2OptionPage(option);
}

inline I18n::Text GameOptionTitle(GameOption option) {
    switch (option) {
    case GameOption::X360Content: return I18n::Text::UpdatesAndDlc;
    case GameOption::Updates: return I18n::Text::ContentUpdates;
    case GameOption::Dlc: return I18n::Text::ContentDlc;
    case GameOption::Cheats: return I18n::Text::CheatsTitle;
    case GameOption::Mods: return I18n::Text::ModsTitle;
    case GameOption::Pulse: return I18n::Text::PulseSession;
    case GameOption::Remove: return I18n::Text::GameRemove;
    case GameOption::X360Graphics:
    case GameOption::Gow3Graphics:
    case GameOption::Ps2Graphics:
    case GameOption::Graphics: return I18n::Text::Graphics;
    case GameOption::Ps2Audio: return I18n::Text::SurroundSound;
    case GameOption::Ps2Controls: return I18n::Text::Controller;
    case GameOption::Ps2System: return I18n::Text::System;
    case GameOption::Ps2Saves: return I18n::Text::PulseSession;
    case GameOption::Favorite: return I18n::Text::FilterPinned;
    case GameOption::Edit: return I18n::Text::UserName; // drawn with its own words (GameEditTitle)
    }
    return I18n::Text::CheatsTitle;
}

inline I18n::Text GameOptionHint(GameOption option) {
    switch (option) {
    case GameOption::X360Content: return I18n::Text::UpdatesAndDlcHint;
    case GameOption::Updates:
    case GameOption::Dlc: return I18n::Text::ContentCategoryHint;
    case GameOption::Cheats: return I18n::Text::CheatsHint;
    case GameOption::Mods: return I18n::Text::ModsHint;
    case GameOption::Pulse: return I18n::Text::PulseNone;
    case GameOption::Remove: return I18n::Text::GameRemoveHint;
    case GameOption::X360Graphics:
    case GameOption::Gow3Graphics:
    case GameOption::Ps2Graphics:
    case GameOption::Graphics: return I18n::Text::GameGraphicsHint;
    case GameOption::Ps2Audio: return I18n::Text::SurroundSoundHint;
    case GameOption::Ps2Controls: return I18n::Text::ControllersHint;
    case GameOption::Ps2System: return I18n::Text::SystemHint;
    case GameOption::Ps2Saves: return I18n::Text::PulseNone;
    case GameOption::Favorite: return I18n::Text::Pin;
    case GameOption::Edit: return I18n::Text::UserNameHint;
    }
    return I18n::Text::CheatsHint;
}

inline UiIcon GameOptionIcon(GameOption option) {
    switch (option) {
    case GameOption::X360Content:
    case GameOption::Updates:
    case GameOption::Dlc: return UiIcon::Folder;
    case GameOption::Cheats: return UiIcon::Cheats;
    case GameOption::Mods: return UiIcon::Mods;
    case GameOption::Pulse: return UiIcon::Archive;
    case GameOption::Remove: return UiIcon::Remove;
    case GameOption::X360Graphics:
    case GameOption::Gow3Graphics:
    case GameOption::Ps2Graphics:
    case GameOption::Graphics: return UiIcon::Display;
    case GameOption::Ps2Audio: return UiIcon::Sound;
    case GameOption::Ps2Controls: return UiIcon::Controller;
    case GameOption::Ps2System: return UiIcon::Firmware;
    case GameOption::Ps2Saves: return UiIcon::Archive;
    case GameOption::Favorite: return UiIcon::Pin;
    case GameOption::Edit: return UiIcon::Camera;
    }
    return UiIcon::Settings;
}

/// The pencil's tab on the console: its name in the player's language.
inline const wchar_t* GameEditTitle() {
    const auto tag = I18n::CurrentUiLanguage().tag;
    return tag.starts_with(L"pt") ? L"Nome e capa" : tag.starts_with(L"es") ? L"Nombre y portada" : L"Name and cover";
}

enum class GameOptionsFocus : std::uint8_t { Sections, ManagerTabs, Content };

struct GameOptionsPage {
    bool open{};
    std::size_t game{};     ///< The library entry the options are for.
    std::size_t selected{}; ///< Active category in GameOptions().
    std::optional<GameOption> page; ///< Selected manager; Pulse has its own pane in the shell.
    bool confirm_discard{}; ///< A was pressed once on Pulse or Remove; a second press acts.
    bool discard{};         ///< Confirmed: the library discards the session or deletes the game.
    /// The pane below the bars: LB/RB switch sections and LT/RT the manager's tabs, so the
    /// stick and the d-pad only move inside the pane. A pointer can still focus a bar.
    GameOptionsFocus focus{GameOptionsFocus::Content};
    bool activate{true};    ///< The coordinator initializes the selected manager once.
    bool foreign{}; ///< Foreign engines must never open Switch-specific managers.
    bool ps2{};
    Ps2GraphicsSettings ps2_graphics;
    Ps2GraphicsSettings ps2_global_graphics;
    Ps2UsbCatalogue ps2_usb_catalogue;
    Ps2AudioCatalogue ps2_audio_catalogue;
    Ps2UsbEndpoints ps2_usb_endpoints;
    Ps2UsbBindings ps2_usb_bindings;
    bool ps2_per_game{};
    bool ps2_settings_loaded{}; ///< Do not persist defaults after a failed read.
    std::vector<std::string> ps2_bios_files;
    std::vector<std::string> ps2_card_files;
    std::vector<std::string> ps2_hdd_files, ps2_usb_files;
    std::size_t ps2_graphics_row{};
    unsigned ps2_pad_port{1};
    unsigned ps2_macro_bank{};
    unsigned ps2_system_bank{};
    unsigned ps2_graphics_bank{};
    Ps2BindingWizard ps2_wizard;
    std::optional<std::size_t> ps2_binding_picker;
    int ps2_binding_choice{-1};
    // 0: chooser, 1: wait neutral, 2: capture, 3: release after capture, 4: release after timeout.
    unsigned ps2_binding_capture{};
    std::chrono::steady_clock::time_point ps2_capture_deadline{};
    unsigned ps2_card_create_type{};
    unsigned ps2_hdd_create_type{};
    std::size_t ps2_backup_card_index{};
    bool ps2_storage_busy{};
    bool gow3{};
    bool classic{}; ///< NES to GameCube: never the Xbox 360 panes that other foreign games get.
    Gow3GraphicsSettings gow3_graphics;
    std::size_t gow3_graphics_row{};
    /// Xbox 360: the game's own display settings, or the ones for every game when it has none.
    XeniaDisplaySettings xenia;
    bool xenia_own{}, xenia_loaded{};
    std::size_t xenia_row{}; ///< 0: whether it has its own; then XeniaDisplayKeys.
    bool overview{};
};

inline void SelectGameOption(GameOptionsPage& options, std::size_t index) {
    if (index >= GameOptions(options.foreign, options.ps2, options.gow3, options.classic).size()) return;
    options.selected = index;
    options.overview=false;
    options.ps2_graphics_row = 0;
    options.ps2_wizard={};
    options.ps2_binding_picker.reset();
    options.ps2_binding_capture=0;
    options.gow3_graphics_row = options.xenia_row = 0;
    options.page = GameOptionHasManager(GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[index]) ? std::optional{GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[index]} :
                   std::nullopt;
    options.confirm_discard = options.discard = false;
    options.focus = GameOptionsFocus::Content;
    options.activate = true;
}

/// Navigation has three explicit levels; entering one never recreates its manager.
inline void EnterGameOptionsPane(GameOptionsPage& options, bool has_tabs) {
    options.confirm_discard = false;
    options.focus = options.focus == GameOptionsFocus::Sections && has_tabs ?
        GameOptionsFocus::ManagerTabs : GameOptionsFocus::Content;
}

inline void LeaveGameOptionsPane(GameOptionsPage& options, bool has_tabs) {
    options.confirm_discard = false;
    options.focus = options.focus == GameOptionsFocus::Content && has_tabs ?
        GameOptionsFocus::ManagerTabs : GameOptionsFocus::Sections;
}

enum class GameOptionsInput : std::uint8_t { Up, Down, Confirm, Back };

/// Pure tab/pane navigation; managers handle their own content inputs.
inline void HandleGameOptionsInput(GameOptionsPage& options, GameOptionsInput input) {
    const std::size_t count = GameOptions(options.foreign, options.ps2, options.gow3, options.classic).size();
    const bool confirming = std::exchange(options.confirm_discard, false);
    switch (input) {
    case GameOptionsInput::Up:
        SelectGameOption(options, (options.selected + count - 1) % count);
        break;
    case GameOptionsInput::Down:
        SelectGameOption(options, (options.selected + 1) % count);
        break;
    case GameOptionsInput::Confirm:
        if (GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[options.selected] == GameOption::Graphics ||
            GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[options.selected] == GameOption::Favorite ||
            GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[options.selected] == GameOption::Edit ||
            GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[options.selected] == GameOption::Gow3Graphics ||
            Ps2OptionPage(GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[options.selected])) break; // Pane-specific actions.
        if (!GameOptionHasManager(GameOptions(options.foreign, options.ps2, options.gow3, options.classic)[options.selected])) {
            options.confirm_discard = !confirming;
            options.discard = confirming;
            break;
        }
        EnterGameOptionsPane(options, false);
        break;
    case GameOptionsInput::Back:
        options.open = false;
        break;
    }
}

/// Geometry shared by the canvas and pointer hit tests (1280x720 layout units).
/// The game's line (cover, title, developer, version, build) folds away while the content has
/// the focus; the two tab bars move up with it and stay in sight.
struct GameOptionsLayout {
    static constexpr float GlobalHeaderBottom = 94;
    static constexpr float HeroTop = 100, HeroHeight = 48, HeroClipBottom = 152;
    static constexpr float SectionsTop = 156, SectionsHeight = 44;
    static constexpr float HeroCollapse = HeroClipBottom - GlobalHeaderBottom;
    static constexpr float BodyTop = 210, ListBottom = 620, GridBottom = 656;
    /// One or two lines about the selection, then a hairline and the button prompts.
    static constexpr float Status = 626, FooterLine = 664, Footer = 676;
};

} // namespace Jadyx
