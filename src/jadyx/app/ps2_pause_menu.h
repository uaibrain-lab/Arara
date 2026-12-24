// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What the PS2 pause menu says: the pages of ps2_pause_navigation.h as rows of the shared in-game
// menu. No drawing and no input here.

#include <array>
#include <ctime>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "jadyx/app/ps2_pause_navigation.h"
#include "jadyx/game/engine_menu_view.h"
#include "jadyx/i18n/localization.h"
#include "jadyx/library/ps2_binding_wizard.h"
#include "jadyx/library/ps2_live_graphics.h"

namespace Jadyx::Ps2Pause {

struct SavedState {
    bool used{};
    std::wstring when;
    MenuPicture picture;
};

/// What the last command did. The values are the loop's own.
enum Notice { None, Working, Done, Failed, Confirm, Pausing, Kept, NotKept, ControllerLost };

struct Model {
    unsigned category{};
    int selected{};
    bool quick{};
    unsigned bank{};
    bool info{};
    unsigned info_offset{};
    bool picking{};
    unsigned list{}, row{};
    bool confirm{}, empty{};
    int notice{};
    std::wstring reason; ///< Of Failed, in the engine's words.
    std::span<const int> values;
    std::span<const std::wstring> details;
    std::span<const SavedState> states;
};

inline const wchar_t* Say(const wchar_t* en, const wchar_t* pt, const wchar_t* es) {
    const auto tag = I18n::CurrentUiLanguage().tag;
    return tag.starts_with(L"pt") ? pt : tag.starts_with(L"es") ? es : en;
}

inline std::wstring StateTime(std::int64_t modified) {
    const std::time_t value = static_cast<std::time_t>(modified);
    std::tm local{};
    if (localtime_s(&local, &value) != 0) return {};
    wchar_t text[40]{};
    std::swprintf(text, std::size(text), L"%02d/%02d/%04d  %02d:%02d", local.tm_mday, local.tm_mon + 1,
                  local.tm_year + 1900, local.tm_hour, local.tm_min);
    return text;
}

inline std::wstring QuickLabel(int id) {
    switch (id) {
    case 1: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiVolume);
    case 2: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFastForwardVolume);
    case 3: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiMute);
    case 4: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNormalSpeed);
    case 5: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFastForwardSpeed);
    case 6: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSlowMotionSpeed);
    case 7: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSyncToDisplay);
    case 8: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiVSyncTiming);
    case 9: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiWidescreenPatches);
    case 10: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNoInterlacePatches);
    case 11: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCheats);
    case 17: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiInternalResolution);
    case 18: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAspectRatio);
    case 19: return L"VSync";
    case 20: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTextureFiltering);
    case 21: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDisplayFiltering);
    case 22: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDeinterlacing);
    case 23: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAnisotropicFiltering2);
    case 24: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiBlendingAccuracy);
    case 25: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTexturePreload);
    case 26: return L"FXAA";
    case 27: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiIntegerScaling);
    case 28: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAntiBlur);
    case 29: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSkipDuplicateFrames);
    case 30: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCASSharpening);
    case 31: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCASStrength);
    case 33: return L"FPS";
    case 34: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSpeed);
    case 35: return L"VPS";
    case 36: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResolution);
    case 37: return L"CPU";
    case 38: return L"GPU";
    case 39: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiIndicators);
    case 40: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFrameTimes);
    case 41: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiVersion);
    case 42: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHardwareInfo);
    case 43: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiControllerInputs);
    default: return {};
    }
}

inline std::wstring QuickValue(int id, int value) {
    const auto off = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiOff3);
    const auto pick = [value](std::initializer_list<const wchar_t*> names) -> std::wstring {
        return value >= 0 && static_cast<std::size_t>(value) < names.size() ? names.begin()[value] : L"?";
    };
    switch (id) {
    case 1: case 2: case 4: case 5: case 6: case 31: return std::to_wstring(value) + L"%";
    case 17:
        return value > 0 ? std::to_wstring(value) + L"x" : std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiUnavailable)};
    case 18:
        return pick({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiStretch), L"Original", L"4:3", L"16:9", L"10:7",
                     ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAutomatic)});
    case 20: return pick({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiNearest), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiForced), L"PS2",
                          ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiForcedExceptSprites)});
    case 21: return pick({off, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSmooth), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSharp)});
    case 22: return pick({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAutomatic), off, L"Weave TFF", L"Weave BFF", L"Bob TFF", L"Bob BFF",
                          L"Blend TFF", L"Blend BFF", L"Adaptive TFF", L"Adaptive BFF"});
    case 23: return value ? std::to_wstring(value) + L"x" : std::wstring{off};
    case 24: return pick({::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiMinimum), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiBasic), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiMedium),
                          ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHigh), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFull), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiMaximum)});
    case 25: return pick({off, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPartial), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFull2)});
    case 30: return pick({off, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSharpen), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSharpenResize)});
    default: return value ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiOn2) : off;
    }
}

inline std::wstring QuickHelp(int id) {
    const auto tag = I18n::CurrentUiLanguage().tag;
    for (const auto& key : Ps2LiveGraphicsChanges::Keys)
        if (key.id == id && key.section == "Graphics")
            return std::wstring{Ps2GraphicsHint(key.key, tag.starts_with(L"pt"), tag.starts_with(L"es"))};
    return {};
}

inline std::wstring PageName(unsigned category) {
    switch (category) {
    case 1: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveStates);
    case 2: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSettings);
    case 3: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiGameInformation);
    case 4: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSystem);
    case 5: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiExit);
    default: return L"Arara";
    }
}

inline std::wstring BankName(unsigned bank) {
    return bank == 1 ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiGraphics) :
           bank == 2 ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPerformanceIndicators) :
                       ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAudioAndEmulation);
}

inline std::wstring NoticeText(const Model& m) {
    switch (m.notice) {
    case Working: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiWorking2);
    case Done: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDone);
    case Failed:
        return m.reason.empty() ? std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThatDidNotWork)} : m.reason;
    case Confirm: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPressAAgainToConfirm);
    case Pausing: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPausing);
    case Kept: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSavedForThisGame);
    case NotKept: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiItWorksNowButCouldNot);
    case ControllerLost: return ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheControllerTurnedOffPressAny);
    default: return {};
    }
}

inline GameMenuRow Row(int id, unsigned category) {
    using Kind = GameMenuRow::Kind;
    if (category == 0) {
        switch (id) {
        case 0: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResume), {}, Kind::Action, {}, UiIcon::Play};
        case 1: return {PageName(1), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveLoadAndMemoryCards), UiIcon::Archive};
        case 11: return {PageName(2), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiGraphicsAudioAndControllers), UiIcon::Settings};
        case 13: return {PageName(3), {}, Kind::Page, {}, UiIcon::Game};
        case 3: return {PageName(4), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResetAndChangeDisc), UiIcon::Firmware};
        default: return {PageName(5), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiWithOrWithoutSavingAState), UiIcon::Exit};
        }
    }
    if (category == 2) {
        switch (id) {
        case 11: return {BankName(1), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResolutionAspectRatioAndFilters), UiIcon::Display};
        case 1: return {BankName(0), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiVolumeSpeedAndPatches), UiIcon::Sound};
        case 2: return {BankName(2), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFPSAndOtherNumbersOnScreen), UiIcon::Clock};
        case 14: case 15:
            return {std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiMapController3)} + (id == 14 ? L"1" : L"2"), {}, Kind::Page, {}, UiIcon::Controller};
        case 7: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSpeedLimit), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTurnsItOnOrOff), UiIcon::Play};
        default: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSwitchRenderer), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiHardwareOrSoftware), UiIcon::Dice};
        }
    }
    switch (id) {
    case 1: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveState), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChooseTheSlotByItsPicture)};
    case 2: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLoadState), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAlsoTheAutomaticOneAndThe)};
    case 10: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLoadPreviousVersion), {}, Kind::Page, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiWhatEachSlotHadBeforeThe)};
    case 9: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSwapMemoryCards), {}, Kind::Action, {}};
    case 3: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResetGame), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiProgressNotSavedIsLost)};
    case 4: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChangeDisc), {}, Kind::Action, {}};
    case 12: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEjectDisc), {}, Kind::Action, {}};
    case 5: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveStateAndExit), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheGameOpensHereNextTime)};
    case 6: return {::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiExitWithoutSavingAState), {}, Kind::Action, ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiMemoryCardsAreKept)};
    default: return {};
    }
}

inline std::wstring StateName(unsigned number) {
    return number == 0 ? std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSavedOnExit)}
           : number == 21 ? std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLastSessionAutomatic)}
                       : L"Slot " + std::to_wstring(number > 10 ? number - 10 : number);
}

/// Valid while `m.states` is.
inline EngineMenuPage BuildPage(const Model& m) {
    using Kind = GameMenuRow::Kind;
    const std::wstring back = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiBack);
    const std::wstring choose = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChoose);
    EngineMenuPage page;
    page.note = NoticeText(m);
    page.warning = m.notice == Failed || m.notice == NotKept || m.notice == Confirm || m.notice == ControllerLost;
    if (m.picking) {
        page.icon = UiIcon::Archive;
        page.title = m.list == 1 ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveState) :
                     m.list == 2 ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPreviousVersions) :
                                   ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLoadState);
        page.back = PageName(1);
        const auto empty = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiEmpty);
        for (unsigned i = 0; i < StateCount(m.list); ++i) {
            const unsigned number = StateNumber(m.list, i);
            const SavedState* state = number < m.states.size() && m.states[number].used ? &m.states[number] : nullptr;
            page.rows.push_back({StateName(number), {}, Kind::Action, state ? state->when : std::wstring{empty}});
            page.pictures.push_back(state ? &state->picture : nullptr);
        }
        page.selected = m.row;
        page.preview = true;
        page.preview_title = page.rows[m.row].label;
        page.preview_detail = page.rows[m.row].detail;
        if (m.confirm) {
            page.warning = true;
            page.note = m.list == 1 ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPressAAgainToReplaceWhat) :
                                      ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPressAAgainProgressNotSaved);
        } else if (m.empty) {
            page.note = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiThisSlotIsEmpty);
        }
        page.prompts = {{L"A", m.list == 1 ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSaveHere) : ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLoad)}, {L"B", back}};
        return page;
    }
    if (m.quick) {
        page.icon = m.bank == 1 ? UiIcon::Display : m.bank == 2 ? UiIcon::Clock : UiIcon::Sound;
        page.title = BankName(m.bank);
        page.back = PageName(2);
        page.sharp = m.bank == 1;
        // Row 0 of each bank was "Back", which B does.
        for (int i = 1; i < BankLength(m.bank); ++i) {
            const int id = static_cast<int>(m.bank) * 16 + i;
            page.rows.push_back({QuickLabel(id), static_cast<std::size_t>(id) < m.values.size() ? QuickValue(id, m.values[id]) : std::wstring{}, Kind::Choice, {}});
        }
        page.selected = static_cast<std::size_t>(std::max(m.selected, 1) - 1);
        if (page.note.empty()) page.note = QuickHelp(static_cast<int>(m.bank) * 16 + std::max(m.selected, 1));
        page.keep_note_room = true;
        page.prompts = {{L"LB/RB", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSection)}, {L"A", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiChange)}, {L"B", back}};
        return page;
    }
    if (m.info) {
        page.icon = UiIcon::Game;
        page.title = PageName(3);
        page.back = PageName(0);
        page.plain = true;
        for (std::size_t i = std::min<std::size_t>(m.info_offset, m.details.empty() ? 0 : m.details.size() - 1); i < m.details.size(); ++i) {
            const auto& line = m.details[i];
            const auto colon = i ? line.find(L": ") : std::wstring::npos;
            std::wstring name = colon == std::wstring::npos ? std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTitle)} : line.substr(0, colon);
            if (name == L"Version") name = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiVersion);
            else if (name == L"Disc") name = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiFile);
            page.rows.push_back({name, {}, Kind::Info, colon == std::wstring::npos ? line : line.substr(colon + 2)});
        }
        page.prompts = {{L"B", back}};
        return page;
    }
    constexpr std::array icons{UiIcon::Game, UiIcon::Archive, UiIcon::Settings, UiIcon::Game, UiIcon::Firmware, UiIcon::Exit};
    page.icon = icons[m.category];
    page.title = PageName(m.category);
    if (m.category) page.back = PageName(0);
    for (int i = 0; i < Lengths[m.category]; ++i) {
        const int id = Categories[m.category][i];
        if (id == m.selected) page.selected = static_cast<std::size_t>(i);
        page.rows.push_back(Row(id, m.category));
    }
    page.prompts = {{L"A", choose}, {L"B", m.category ? back : std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiResume)}}};
    return page;
}

inline EngineMappingPage BuildMapping(const Ps2BindingWizard& wizard) {
    using Phase = Ps2BindingWizard::Phase;
    const std::array<const wchar_t*, Ps2BindingCount> buttons{
        ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCross), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCircle), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSquare), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTriangle),
        L"L1", L"R1", L"L2", L"R2", L"L3", L"R3", L"Select", L"Start",
        ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDPadUp), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDPadDown), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDPadLeft), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDPadRight),
        ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLeftStickUp), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLeftStickDown), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLeftStickLeft), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiLeftStickRight),
        ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRightStickUp), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRightStickDown), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRightStickLeft), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRightStickRight)};
    const std::array<const wchar_t*, Ps2BindingCount> physical{
        L"A", L"B", L"X", L"Y", L"LB", L"RB", L"LT", L"RT", L"LS", L"RS", L"View", L"Menu",
        ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPad), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPad2), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPad3), ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPad4),
        L"LS ↑", L"LS ↓", L"LS ←", L"LS →", L"RS ↑", L"RS ↓", L"RS ←", L"RS →"};
    EngineMappingPage page;
    page.title = std::wstring{::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiMapController3)} + std::to_wstring(wizard.port);
    page.progress = std::to_wstring(std::min(wizard.step + 1, Ps2BindingCount)) + L" / " + std::to_wstring(Ps2BindingCount);
    page.done = static_cast<float>(wizard.step) / static_cast<float>(Ps2BindingCount);
    for (std::size_t i = 0; i < Ps2BindingCount; ++i)
        page.bindings.emplace_back(buttons[i], wizard.inputs[i] >= 0 && wizard.inputs[i] < static_cast<int>(Ps2BindingCount) ? physical[wizard.inputs[i]] : L"");
    page.current = wizard.step;
    constexpr std::array keys{"Cross", "Circle", "Square", "Triangle", "L1", "R1", "L2", "R2", "L3", "R3", "Select", "Start", "Up", "Down", "Left", "Right",
                              "LUp", "LDown", "LLeft", "LRight", "RUp", "RDown", "RLeft", "RRight"};
    static_assert(keys.size() == Ps2BindingCount);
    page.pad_key = keys[std::min(wizard.step, Ps2BindingCount - 1)];
    if (wizard.phase == Phase::Review || wizard.phase == Phase::ReviewRelease) {
        page.review = true;
        page.button = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAllSet);
        page.instruction = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCheckTheListBesideBeforeSaving);
        page.prompts = {{L"A", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiSave)}, {L"X", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRedoLast)}, {L"B", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiDiscard)}};
        return page;
    }
    page.caption = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPS2Button);
    page.button = buttons[std::min(wizard.step, Ps2BindingCount - 1)];
    const bool recorded = wizard.phase == Phase::Release && wizard.candidate >= 0;
    page.instruction = wizard.ambiguous ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiUseOneInputAtATime) :
                       wizard.duplicate ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiAlreadyUsedTryAnother) :
                       recorded ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiRecordedReleaseIt) :
                       wizard.phase == Phase::Capture ? ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiPressTheButtonYouWantHere) :
                                                        ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiReleaseAllButtons2);
    if (recorded) page.recorded = physical[wizard.candidate];
    if (wizard.device_id.empty())
        page.hint = ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiTheControllerThatPressesFirstIs);
    page.prompts = {{L"Menu + View", ::Jadyx::I18n::TrC(::Jadyx::I18n::Text::UiCancel)}};
    return page;
}

} // namespace Jadyx::Ps2Pause
