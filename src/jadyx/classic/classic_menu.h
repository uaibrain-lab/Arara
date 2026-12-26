// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What the classic consoles' in-game menu says and where its cursor goes: the same screen and rows
// as the other engines' menus (engine_menu_view.h), with no drawing and no input here. The loop in
// native_classic.h turns buttons into the calls below and shows BuildPage's picture.

#include <algorithm>
#include <array>
#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>
#include <vector>

#include "jadyx/classic/classic_controls.h"
#include "jadyx/classic/classic_cheats.h"
#include "jadyx/storage/utf8.h"
#include "jadyx/classic/classic_option_guide.h"
#include "jadyx/classic/classic_states.h"
#include "jadyx/i18n/localization.h"
#include "jadyx/game/engine_menu_view.h"

namespace Jadyx::Classic::Menu {

/// The rows of the first page. Resolution shows when the core has such a setting, Disc when the game
/// has more than one, Options when the core has any: MainRows() lists those in view, in this order.
enum Row : unsigned { Continue, SaveState, LoadState, Picture, Resolution, Disc, Buttons, Options, Cheats, Achievements, Reset, SaveAndExit, Exit, RowCount };

/// Options lists the groups of the core's settings (classic_option_guide.h); OptionGroup, one group's.
enum class Page : std::uint8_t { Main, Save, Load, Buttons, Options, OptionGroup, Cheats, Achievements };

enum class Notice : std::uint8_t { None, Saved, Loaded, Failed, Empty, ConfirmReplace, ConfirmReset, ConfirmLoad, ButtonsRestored, OptionsRestored, DiscInserted };

/// What the player picked on the menu; the loop does it, then the menu closes or stays.
enum class Command : std::uint8_t { None, Resume, Save, Load, Reset, SaveAndExit, Exit, PictureChanged, ButtonsChanged,
                                    OptionChanged, OptionsRestored, DiscChanged, CheatsChanged };

/// How the game's picture fills the TV.
/// How the game fills the screen. TvLines draws it smooth with the dark lines between its lines that a
/// CRT television showed, one for each line the console drew; OldTv adds the darker edges of a curved
/// tube; HandheldLcd draws sharp pixels with the grid of a handheld's screen between them.
enum class PictureMode : std::uint8_t { Sharp, Smooth, TvLines, OldTv, HandheldLcd, Stretched };
inline constexpr int PictureModeCount = 6;

struct Slot {
    bool used{};
    std::wstring when;
    MenuPicture picture;
};

/// One of the core's own settings, as the menu shows it (CoreOption, in the menu's text).
struct OptionRow {
    std::string key;
    std::wstring label, info;
    std::vector<std::pair<std::string, std::wstring>> values; ///< Value and its label.
    std::string value, default_value;
    [[nodiscard]] std::wstring ValueLabel() const {
        for (const auto& [v, text] : values)
            if (v == value) return text;
        return {};
    }
};

/// One of the game's RetroAchievements, as the Achievements page lists it.
struct AchievementRow {
    std::wstring title, description, progress;
    unsigned points{};
    bool unlocked{};
    bool operator==(const AchievementRow&) const = default;
};

struct Model {
    Page page{Page::Main};
    unsigned row{};  ///< On the first page, a position in MainRows(); on a list, its position.
    Notice notice{};
    PictureMode picture{PictureMode::Sharp};
    std::array<Slot, SlotCount> slots{};
    /// The Buttons page: the console's buttons, the Xbox button on each, and what "back to default" gives.
    ButtonMap buttons{DefaultButtons()};
    ButtonMap default_buttons{DefaultButtons()};
    std::array<std::wstring_view, MappedButtons.size()> button_names{ButtonNames(System::Snes)};
    bool rewind{true}; ///< The console can go back in time (RewindSupported).
    std::vector<Cheat> cheats; ///< The game's codes (classic_cheats.h), each on or off.
    unsigned speed{1}; ///< How fast the game runs now (Speeds), for the first page.
    /// RetroAchievements, when the player signed in: the row shows only then. `achievements_value`
    /// is what the row says ("5/30", or why there is no list); `achievements` the game's list.
    bool achievements_on{};
    bool hardcore{}; ///< RetroAchievements' hardcore: no state loaded and no cheats (Load state and Cheats out of view).
    std::wstring achievements_value, achievements_note;
    std::vector<AchievementRow> achievements;
    /// The Options page: the core's settings in view; `resolution` is the one the first page shows as
    /// Resolution (-1: none). `changed` is the one the last OptionChanged is about.
    std::vector<OptionRow> options;
    std::size_t section{}; ///< The group OptionGroup shows, by its place in Sections().
    int resolution{-1};
    std::size_t changed{};
    /// The game's discs: how many, which is in, and their names (empty: "Disc n").
    unsigned disc_count{}, disc{};
    std::vector<std::wstring> disc_labels;

    [[nodiscard]] std::vector<Row> MainRows() const {
        std::vector<Row> rows;
        for (unsigned r = 0; r < RowCount; ++r) {
            const auto each = static_cast<Row>(r);
            if (each == Resolution && (resolution < 0 || static_cast<std::size_t>(resolution) >= options.size())) continue;
            if (each == Disc && disc_count < 2) continue;
            if (each == Options && options.empty()) continue;
            if (each == Achievements && !achievements_on) continue;
            if ((each == LoadState || each == Cheats) && hardcore) continue;
            rows.push_back(each);
        }
        return rows;
    }
    /// The first page's row under the cursor.
    [[nodiscard]] Row MainRow() const {
        const auto rows = MainRows();
        return row < rows.size() ? rows[row] : Continue;
    }
    /// Puts the cursor on a row of the first page (on Continue when that row is not in view).
    void Select(Row which) {
        const auto rows = MainRows();
        for (unsigned i = 0; i < rows.size(); ++i)
            if (rows[i] == which) { row = i; return; }
        row = 0;
    }
    /// The settings in view, grouped as the Options page lists them.
    [[nodiscard]] std::vector<Guide::Section> Sections() const { return Guide::Sections(options); }
    /// On OptionGroup, the setting under the cursor (its place in `options`); otherwise none.
    [[nodiscard]] std::size_t GroupOption() const {
        const auto sections = Sections();
        if (page != Page::OptionGroup || section >= sections.size() || row >= sections[section].options.size()) return options.size();
        return sections[section].options[row];
    }
    /// Slot `slot()` of the list in view.
    [[nodiscard]] unsigned ListSlot() const { return page == Page::Save ? row + 1 : row; }
    [[nodiscard]] unsigned ListLength() const {
        if (page == Page::Main) return static_cast<unsigned>(MainRows().size());
        if (page == Page::Buttons) return static_cast<unsigned>(ButtonRowCount) + 1; // and "back to default"
        if (page == Page::Cheats) return static_cast<unsigned>(cheats.size());
        if (page == Page::Achievements) return std::max(1u, static_cast<unsigned>(achievements.size()));
        if (page == Page::Options) return static_cast<unsigned>(Sections().size()) + 1; // and "back to default"
        if (page == Page::OptionGroup) {
            const auto sections = Sections();
            return section < sections.size() ? static_cast<unsigned>(sections[section].options.size()) : 0u;
        }
        return page == Page::Save ? SlotCount - 1 : SlotCount;
    }
};

using SayFn = const wchar_t* (*)(const wchar_t*, const wchar_t*, const wchar_t*);

inline std::wstring When(std::int64_t seconds) {
    const std::time_t value = static_cast<std::time_t>(seconds);
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &value) != 0) return {};
#else
    if (!localtime_r(&value, &local)) return {};
#endif
    wchar_t text[40]{};
    std::swprintf(text, std::size(text), L"%02d/%02d/%04d  %02d:%02d", local.tm_mday, local.tm_mon + 1,
                  local.tm_year + 1900, local.tm_hour, local.tm_min);
    return text;
}

inline std::wstring SlotName(SayFn say, unsigned slot) {
    return slot == ExitSlot ? std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSavedOnExit)}
                            : L"Slot " + std::to_wstring(slot);
}

inline std::wstring PictureName(SayFn say, PictureMode mode) {
    switch (mode) {
    case PictureMode::Smooth: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSmooth);
    case PictureMode::TvLines: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTVLinesCRT);
    case PictureMode::OldTv: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiOldTv);
    case PictureMode::HandheldLcd: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHandheldLcd);
    case PictureMode::Stretched: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiWholeScreen);
    default: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSharpPixels);
    }
}

/// B on any page: back, or out of the menu.
inline Command Back(Model& m) {
    m.notice = Notice::None;
    if (m.page == Page::Main) return Command::Resume;
    if (m.page == Page::OptionGroup) {
        m.page = Page::Options;
        m.row = static_cast<unsigned>(m.section);
        return Command::None;
    }
    const Row from = m.page == Page::Save ? SaveState : m.page == Page::Load ? LoadState : m.page == Page::Buttons ? Buttons :
                     m.page == Page::Cheats ? Cheats : m.page == Page::Achievements ? Achievements : Options;
    m.page = Page::Main;
    m.Select(from);
    return Command::None;
}

inline void Move(Model& m, int delta) {
    const unsigned length = std::max(1u, m.ListLength());
    m.row = static_cast<unsigned>((static_cast<int>(m.row) + delta % static_cast<int>(length) + static_cast<int>(length)) % static_cast<int>(length));
    if (m.notice != Notice::Saved && m.notice != Notice::Loaded && m.notice != Notice::Failed) m.notice = Notice::None;
    if (m.page == Page::Buttons || m.page == Page::Options || m.page == Page::OptionGroup) m.notice = Notice::None;
}

/// One setting to its next or previous value.
inline Command CycleOption(Model& m, std::size_t index, int delta) {
    if (index >= m.options.size() || m.options[index].values.empty()) return Command::None;
    auto& option = m.options[index];
    const int count = static_cast<int>(option.values.size());
    int at = 0;
    for (int i = 0; i < count; ++i)
        if (option.values[i].first == option.value) at = i;
    option.value = option.values[(at + delta % count + count) % count].first;
    m.changed = index;
    m.notice = Notice::None;
    return Command::OptionChanged;
}

/// Left and right on a row with a choice.
inline Command Change(Model& m, int delta) {
    if (m.page == Page::Buttons) {
        if (m.row >= ButtonRowCount || (m.row == RewindRow && !m.rewind)) return Command::None;
        Bound(m.buttons, m.row) = Cycle(Bound(m.buttons, m.row), delta);
        m.notice = Notice::None;
        return Command::ButtonsChanged;
    }
    if (m.page == Page::OptionGroup) return CycleOption(m, m.GroupOption(), delta);
    if (m.page == Page::Cheats) {
        if (m.row >= m.cheats.size()) return Command::None;
        m.cheats[m.row].enabled = !m.cheats[m.row].enabled;
        return Command::CheatsChanged;
    }
    if (m.page != Page::Main) return Command::None;
    switch (m.MainRow()) {
    case Picture: {
        const int count = PictureModeCount;
        m.picture = static_cast<PictureMode>((static_cast<int>(m.picture) + delta + count) % count);
        return Command::PictureChanged;
    }
    case Resolution: return CycleOption(m, static_cast<std::size_t>(m.resolution), delta);
    case Disc:
        if (m.disc_count < 2) return Command::None;
        m.disc = static_cast<unsigned>((static_cast<int>(m.disc) + delta + static_cast<int>(m.disc_count)) % static_cast<int>(m.disc_count));
        m.notice = Notice::None;
        return Command::DiscChanged;
    default: return Command::None;
    }
}

/// A. Confirmations take a second A on the same row.
inline Command Choose(Model& m) {
    if (m.page == Page::Main) {
        switch (m.MainRow()) {
        case Continue: return Command::Resume;
        case SaveState: m.page = Page::Save; m.row = 0; m.notice = Notice::None; return Command::None;
        case LoadState: m.page = Page::Load; m.row = 0; m.notice = Notice::None; return Command::None;
        case Picture:
        case Resolution:
        case Disc: return Change(m, 1);
        case Buttons: m.page = Page::Buttons; m.row = 0; m.notice = Notice::None; return Command::None;
        case Options: m.page = Page::Options; m.row = 0; m.notice = Notice::None; return Command::None;
        case Cheats: m.page = Page::Cheats; m.row = 0; m.notice = Notice::None; return Command::None;
        case Achievements: m.page = Page::Achievements; m.row = 0; m.notice = Notice::None; return Command::None;
        case Reset:
            if (m.notice == Notice::ConfirmReset) { m.notice = Notice::None; return Command::Reset; }
            m.notice = Notice::ConfirmReset;
            return Command::None;
        case SaveAndExit: return Command::SaveAndExit;
        case Exit: return Command::Exit;
        default: return Command::None;
        }
    }
    if (m.page == Page::Buttons) {
        if (m.row < ButtonRowCount) return Change(m, 1);
        if (m.buttons == m.default_buttons) return Command::None;
        m.buttons = m.default_buttons;
        m.notice = Notice::ButtonsRestored;
        return Command::ButtonsChanged;
    }
    if (m.page == Page::OptionGroup || m.page == Page::Cheats) return Change(m, 1);
    if (m.page == Page::Achievements) return Command::None; // a list to read
    if (m.page == Page::Options) {
        if (m.row < m.Sections().size()) {
            m.section = m.row;
            m.page = Page::OptionGroup;
            m.row = 0;
            m.notice = Notice::None;
            return Command::None;
        }
        bool changed = false;
        for (auto& option : m.options)
            if (option.value != option.default_value) { option.value = option.default_value; changed = true; }
        if (!changed) return Command::None;
        m.notice = Notice::OptionsRestored;
        return Command::OptionsRestored;
    }
    const auto& slot = m.slots[m.ListSlot()];
    if (m.page == Page::Save) {
        if (slot.used && m.notice != Notice::ConfirmReplace) { m.notice = Notice::ConfirmReplace; return Command::None; }
        m.notice = Notice::None;
        return Command::Save;
    }
    if (!slot.used) { m.notice = Notice::Empty; return Command::None; }
    if (m.notice != Notice::ConfirmLoad) { m.notice = Notice::ConfirmLoad; return Command::None; }
    m.notice = Notice::None;
    return Command::Load;
}

inline std::wstring DiscName(const Model& m, SayFn say, unsigned disc) {
    if (disc < m.disc_labels.size() && !m.disc_labels[disc].empty()) return m.disc_labels[disc];
    return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDisc) + std::to_wstring(disc + 1) + ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiOf) + std::to_wstring(m.disc_count);
}

inline EngineMenuPage BuildPage(const Model& m, SayFn say) {
    using Kind = GameMenuRow::Kind;
    EngineMenuPage page;
    const std::wstring back = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiBack);
    switch (m.notice) {
    case Notice::Saved: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiStateSaved); break;
    case Notice::Loaded: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiStateLoaded); break;
    case Notice::Failed: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThatDidNotWorkTheGame); page.warning = true; break;
    case Notice::Empty: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThisSlotIsEmpty); break;
    case Notice::ConfirmReplace: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPressAAgainToReplaceWhat); page.warning = true; break;
    case Notice::ConfirmLoad: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPressAAgainProgressNotSaved); page.warning = true; break;
    case Notice::ButtonsRestored: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheButtonsAreAsTheyFirst); break;
    case Notice::OptionsRestored: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheSettingsAreAsTheyFirst); break;
    case Notice::DiscInserted: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDiscChanged); break;
    case Notice::ConfirmReset: page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPressAAgainToStartThe); page.warning = true; break;
    default: break;
    }
    if (m.page == Page::Buttons) {
        page.icon = UiIcon::Controller;
        page.title = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiButtons);
        page.back = L"Arara";
        for (std::size_t i = 0; i < MappedButtons.size(); ++i)
            page.rows.push_back({std::wstring{m.button_names[i]}, std::wstring{XboxName(m.buttons.xbox[i])}, Kind::Choice,
                                 m.buttons.xbox[i] == m.default_buttons.xbox[i] ? std::wstring{} : ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChanged2)});
        page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFaster), std::wstring{XboxName(m.buttons.faster)}, Kind::Choice,
                             ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEachPressFasterUpTo4x)});
        if (m.rewind)
            page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRewind), std::wstring{XboxName(m.buttons.rewind)}, Kind::Choice,
                                 ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHoldToGoBackAFew)});
        else
            page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRewind), L"—", Kind::Choice,
                                 ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNotOnThisConsoleItsMoments)});
        page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiBackToDefault), {}, Kind::Action,
                             ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEveryButtonAsItFirstWas)});
        page.selected = m.row;
        page.keep_note_room = true;
        page.prompts = {{L"A", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChange2)}, {L"B", back}};
        return page;
    }
    if (m.page == Page::Achievements) {
        page.icon = UiIcon::Trophy;
        page.title = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAchievements);
        page.back = L"Arara";
        for (const auto& item : m.achievements) {
            std::wstring value = item.unlocked ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiUnlocked) : item.progress;
            if (!value.empty()) value += L" · ";
            value += std::to_wstring(item.points) + L" " + ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPts);
            page.rows.push_back({item.title, std::move(value), Kind::Choice, item.description, item.unlocked ? UiIcon::Trophy : UiIcon::Key});
        }
        if (m.achievements.empty())
            page.rows.push_back({m.achievements_value, {}, Kind::Action, m.achievements_note});
        page.selected = m.row;
        page.keep_note_room = true;
        page.prompts = {{L"B", back}};
        return page;
    }
    if (m.page == Page::Cheats) {
        page.icon = UiIcon::Cheats;
        page.title = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCheats2);
        page.back = L"Arara";
        for (const auto& cheat : m.cheats) {
            page.rows.push_back({Utf8ToUtf16(cheat.description), cheat.enabled ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiOn2) : ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiOff3),
                                 Kind::Choice, {}});
        }
        if (m.cheats.empty())
            page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNoCheatsYet), {}, Kind::Action,
                                 ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSendAChtFileFromThe)});
        page.selected = m.row;
        page.keep_note_room = true;
        page.prompts = {{L"A", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiOnOrOff)}, {L"B", back}};
        return page;
    }
    if (m.page == Page::Options) {
        page.icon = UiIcon::Settings;
        page.title = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEmulatorOptions);
        page.back = L"Arara";
        for (const auto& section : m.Sections()) {
            const auto name = Guide::GroupName(section.group), hint = Guide::GroupHint(section.group);
            std::size_t changed = 0;
            for (const auto i : section.options) changed += m.options[i].value != m.options[i].default_value;
            std::wstring detail{say(hint[0].data(), hint[1].data(), hint[2].data())};
            if (changed) detail = std::to_wstring(changed) + ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChanged) + detail;
            page.rows.push_back({std::wstring{say(name[0].data(), name[1].data(), name[2].data())}, std::to_wstring(section.options.size()),
                                 Kind::Page, std::move(detail)});
        }
        page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiBackToDefault), {}, Kind::Action,
                             ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEverySettingAsItFirstWas)});
        page.selected = m.row;
        page.keep_note_room = true;
        if (page.note.empty())
            page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiKeptForEveryGameOfThis);
        page.prompts = {{L"A", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChange2)}, {L"B", back}};
        return page;
    }
    if (m.page == Page::OptionGroup) {
        const auto sections = m.Sections();
        page.icon = UiIcon::Settings;
        page.back = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEmulatorOptions);
        if (m.section < sections.size()) {
            const auto name = Guide::GroupName(sections[m.section].group);
            page.title = say(name[0].data(), name[1].data(), name[2].data());
            for (const auto i : sections[m.section].options) {
                const auto& option = m.options[i];
                page.rows.push_back({option.label, option.ValueLabel(), Kind::Choice,
                                     option.value == option.default_value ? option.info : ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChanged2)});
            }
        }
        page.selected = m.row;
        page.keep_note_room = true;
        if (page.note.empty())
            page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiKeptForEveryGameOfThis);
        page.prompts = {{L"A", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChange2)}, {L"B", back}};
        return page;
    }
    if (m.page != Page::Main) {
        page.icon = UiIcon::Archive;
        page.title = m.page == Page::Save ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveState) : ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLoadState);
        page.back = L"Arara"; // As the PS2 menu names its first page.
        const std::wstring empty = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEmpty);
        for (unsigned i = 0; i < m.ListLength(); ++i) {
            const unsigned slot = m.page == Page::Save ? i + 1 : i;
            const auto& s = m.slots[slot];
            page.rows.push_back({SlotName(say, slot), {}, Kind::Action, s.used ? s.when : empty});
            page.pictures.push_back(s.used && s.picture.Valid() ? &s.picture : nullptr);
        }
        page.selected = m.row;
        page.preview = true;
        page.preview_title = page.rows[m.row].label;
        page.preview_detail = page.rows[m.row].detail;
        page.keep_note_room = true;
        page.prompts = {{L"A", m.page == Page::Save ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveHere) : ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLoad)}, {L"B", back}};
        return page;
    }
    page.icon = UiIcon::Game;
    page.title = L"Arara";
    for (const auto row : m.MainRows()) {
        switch (row) {
        case Continue: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiContinue), {}, Kind::Action, {}, UiIcon::Play}); break;
        case SaveState: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveState), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTenSlotsEachWithItsPicture), UiIcon::Archive}); break;
        case LoadState: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLoadState), {}, Kind::Page, {}, UiIcon::Archive}); break;
        case Picture: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPicture), PictureName(say, m.picture), Kind::Choice, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHowTheGameFillsTheScreen), UiIcon::Display}); break;
        case Resolution: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResolution), m.options[static_cast<std::size_t>(m.resolution)].ValueLabel(), Kind::Choice, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHowSharpTheConsoleDrawsIts), UiIcon::Display}); break;
        case Disc: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDisc2), DiscName(m, say, m.disc), Kind::Choice, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheGameAsksForItOn), UiIcon::Archive}); break;
        case Buttons: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiButtons), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiWhichXboxButtonPlaysEachOf), UiIcon::Controller}); break;
        case Options: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEmulatorOptions), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheEmulatorSOwnSettings), UiIcon::Settings}); break;
        case Cheats: {
            std::size_t on = 0;
            for (const auto& cheat : m.cheats) on += cheat.enabled;
            page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCheats2), m.cheats.empty() ? std::wstring{} : std::to_wstring(on) + L"/" + std::to_wstring(m.cheats.size()),
                                 Kind::Page, m.cheats.empty() ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSendAChtFileFromThe) :
                                 ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTurnEachCodeOnOrOff), UiIcon::Cheats});
            break;
        }
        case Achievements:
            page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAchievements), m.achievements_value, Kind::Page,
                                 m.achievements_note.empty() ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRetroAchievementsOnYourProfileThere)
                                                             : m.achievements_note, UiIcon::Trophy});
            break;
        case Reset: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResetGame), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiProgressNotSavedIsLost), UiIcon::Clock}); break;
        case SaveAndExit: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveStateAndExit), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheGameOpensHereNextTime), UiIcon::Exit}); break;
        case Exit: page.rows.push_back({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiExitWithoutSavingAState), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheGameSOwnSavesAre), UiIcon::Library}); break;
        default: break;
        }
    }
    page.selected = m.row;
    page.sharp = m.MainRow() == Picture || m.MainRow() == Resolution;
    page.keep_note_room = true;
    page.prompts = {{L"A", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChoose)}, {L"B", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResume)}};
    return page;
}

/// The core's setting the Resolution row shows, by its key, for the cores that draw 3D at a scale.
inline constexpr std::array<std::string_view, 5> ResolutionKeys{
    "dolphin_efb_scale", "ppsspp_internal_resolution", "reicast_internal_resolution", "flycast_internal_resolution",
    "swanstation_GPU_ResolutionScale"};

/// A setting that would take the game away from the picture Arara shows: which graphics API or renderer
/// the core draws with (it draws on Arara's device, or in memory). Never on the Options page.
template <class Values>
inline bool HiddenCoreOption(std::string_view key, const Values& values) {
    if (key == "dolphin_renderer") return true; // Hardware, Software or none at all
    if (Guide::Hidden(key)) return true;        // Nothing on the console, or off the screen
    for (const auto& value : values) {
        std::string lower{value.first};
        for (auto& c : lower) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
        if (lower == "vulkan" || lower == "opengl" || lower == "gl" || lower == "glcore" || lower == "d3d11" ||
            lower == "d3d12" || lower == "direct3d 11" || lower == "direct3d 12")
            return true;
    }
    return false;
}

} // namespace Jadyx::Classic::Menu
