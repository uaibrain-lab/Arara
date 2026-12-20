// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What the classic consoles' in-game menu says and where its cursor goes: the same screen and rows
// as the other engines' menus (engine_menu_view.h), with no drawing and no input here. The loop in
// native_classic.h turns buttons into the calls below and shows BuildPage's picture.

#include <array>
#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>

#include "jadyx/classic/classic_controls.h"
#include "jadyx/classic/classic_states.h"
#include "jadyx/game/engine_menu_view.h"

namespace Jadyx::Classic::Menu {

/// The rows of the first page, in order.
enum Row : unsigned { Continue, SaveState, LoadState, Picture, Buttons, Reset, SaveAndExit, Exit, RowCount };

enum class Page : std::uint8_t { Main, Save, Load, Buttons };

enum class Notice : std::uint8_t { None, Saved, Loaded, Failed, Empty, ConfirmReplace, ConfirmReset, ConfirmLoad, ButtonsRestored };

/// What the player picked on the menu; the loop does it, then the menu closes or stays.
enum class Command : std::uint8_t { None, Resume, Save, Load, Reset, SaveAndExit, Exit, PictureChanged, ButtonsChanged };

/// How the game's picture fills the TV.
enum class PictureMode : std::uint8_t { Sharp, Smooth, Stretched };

struct Slot {
    bool used{};
    std::wstring when;
    MenuPicture picture;
};

struct Model {
    Page page{Page::Main};
    unsigned row{};  ///< On the first page, a Row; on a list, its position.
    Notice notice{};
    PictureMode picture{PictureMode::Sharp};
    std::array<Slot, SlotCount> slots{};
    /// The Buttons page: the console's buttons, the Xbox button on each, and what "back to default" gives.
    ButtonMap buttons{DefaultButtons()};
    ButtonMap default_buttons{DefaultButtons()};
    std::array<std::wstring_view, MappedButtons.size()> button_names{ButtonNames(System::Snes)};
    /// Slot `slot()` of the list in view.
    [[nodiscard]] unsigned ListSlot() const { return page == Page::Save ? row + 1 : row; }
    [[nodiscard]] unsigned ListLength() const {
        if (page == Page::Buttons) return static_cast<unsigned>(MappedButtons.size()) + 1; // and "back to default"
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
    return slot == ExitSlot ? std::wstring{say(L"Saved on exit", L"Salvo ao sair", L"Guardado al salir")}
                            : L"Slot " + std::to_wstring(slot);
}

inline std::wstring PictureName(SayFn say, PictureMode mode) {
    switch (mode) {
    case PictureMode::Smooth: return say(L"Smooth", L"Suave", L"Suave");
    case PictureMode::Stretched: return say(L"Whole screen", L"Tela inteira", L"Pantalla completa");
    default: return say(L"Sharp pixels", L"Pixels nítidos", L"Píxeles nítidos");
    }
}

/// B on any page: back, or out of the menu.
inline Command Back(Model& m) {
    m.notice = Notice::None;
    if (m.page == Page::Main) return Command::Resume;
    m.row = m.page == Page::Save ? SaveState : m.page == Page::Load ? LoadState : Buttons;
    m.page = Page::Main;
    return Command::None;
}

inline void Move(Model& m, int delta) {
    const unsigned length = m.page == Page::Main ? RowCount : m.ListLength();
    m.row = static_cast<unsigned>((static_cast<int>(m.row) + delta + static_cast<int>(length)) % static_cast<int>(length));
    if (m.notice != Notice::Saved && m.notice != Notice::Loaded && m.notice != Notice::Failed) m.notice = Notice::None;
    if (m.page == Page::Buttons) m.notice = Notice::None;
}

/// Left and right on the picture row.
inline Command Change(Model& m, int delta) {
    if (m.page == Page::Buttons) {
        if (m.row >= MappedButtons.size()) return Command::None;
        m.buttons.xbox[m.row] = Cycle(m.buttons.xbox[m.row], delta);
        m.notice = Notice::None;
        return Command::ButtonsChanged;
    }
    if (m.page != Page::Main || m.row != Picture) return Command::None;
    const int count = 3;
    m.picture = static_cast<PictureMode>((static_cast<int>(m.picture) + delta + count) % count);
    return Command::PictureChanged;
}

/// A. Confirmations take a second A on the same row.
inline Command Choose(Model& m) {
    if (m.page == Page::Main) {
        switch (m.row) {
        case Continue: return Command::Resume;
        case SaveState: m.page = Page::Save; m.row = 0; m.notice = Notice::None; return Command::None;
        case LoadState: m.page = Page::Load; m.row = 0; m.notice = Notice::None; return Command::None;
        case Picture: return Change(m, 1);
        case Buttons: m.page = Page::Buttons; m.row = 0; m.notice = Notice::None; return Command::None;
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
        if (m.row < MappedButtons.size()) return Change(m, 1);
        if (m.buttons == m.default_buttons) return Command::None;
        m.buttons = m.default_buttons;
        m.notice = Notice::ButtonsRestored;
        return Command::ButtonsChanged;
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

inline EngineMenuPage BuildPage(const Model& m, SayFn say) {
    using Kind = GameMenuRow::Kind;
    EngineMenuPage page;
    const std::wstring back = say(L"Back", L"Voltar", L"Volver");
    switch (m.notice) {
    case Notice::Saved: page.note = say(L"State saved", L"Estado salvo", L"Estado guardado"); break;
    case Notice::Loaded: page.note = say(L"State loaded", L"Estado carregado", L"Estado cargado"); break;
    case Notice::Failed: page.note = say(L"That did not work: the game is as it was", L"Não deu certo: o jogo continua como estava", L"No funcionó: el juego sigue como estaba"); page.warning = true; break;
    case Notice::Empty: page.note = say(L"This slot is empty", L"Este slot está vazio", L"Este slot está vacío"); break;
    case Notice::ConfirmReplace: page.note = say(L"Press A again to replace what is in this slot", L"Pressione A de novo para substituir o que há neste slot", L"Pulsa A otra vez para reemplazar este slot"); page.warning = true; break;
    case Notice::ConfirmLoad: page.note = say(L"Press A again. Progress not saved is lost", L"Pressione A de novo. O que não foi salvo se perde", L"Pulsa A otra vez. Lo no guardado se pierde"); page.warning = true; break;
    case Notice::ButtonsRestored: page.note = say(L"The buttons are as they first were", L"Os botões voltaram ao padrão", L"Los botones volvieron a los de siempre"); break;
    case Notice::ConfirmReset: page.note = say(L"Press A again to start the game over", L"Pressione A de novo para recomeçar o jogo", L"Pulsa A otra vez para empezar de nuevo"); page.warning = true; break;
    default: break;
    }
    if (m.page == Page::Buttons) {
        page.icon = UiIcon::Controller;
        page.title = say(L"Buttons", L"Botões", L"Botones");
        page.back = L"Arara";
        for (std::size_t i = 0; i < MappedButtons.size(); ++i)
            page.rows.push_back({std::wstring{m.button_names[i]}, std::wstring{XboxName(m.buttons.xbox[i])}, Kind::Choice,
                                 m.buttons.xbox[i] == m.default_buttons.xbox[i] ? std::wstring{} : say(L"Changed", L"Alterado", L"Cambiado")});
        page.rows.push_back({say(L"Back to default", L"Voltar ao padrão", L"Volver a los de siempre"), {}, Kind::Action,
                             say(L"Every button as it first was", L"Todos os botões como eram no início", L"Todos los botones como al principio")});
        page.selected = m.row;
        page.keep_note_room = true;
        page.prompts = {{L"A", say(L"Change", L"Trocar", L"Cambiar")}, {L"B", back}};
        return page;
    }
    if (m.page != Page::Main) {
        page.icon = UiIcon::Archive;
        page.title = m.page == Page::Save ? say(L"Save state", L"Salvar estado", L"Guardar estado") : say(L"Load state", L"Carregar estado", L"Cargar estado");
        page.back = L"Arara"; // As the PS2 menu names its first page.
        const std::wstring empty = say(L"Empty", L"Vazio", L"Vacío");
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
        page.prompts = {{L"A", m.page == Page::Save ? say(L"Save here", L"Salvar aqui", L"Guardar aquí") : say(L"Load", L"Carregar", L"Cargar")}, {L"B", back}};
        return page;
    }
    page.icon = UiIcon::Game;
    page.title = L"Arara";
    page.rows = {
        {say(L"Continue", L"Continuar", L"Continuar"), {}, Kind::Action, {}, UiIcon::Play},
        {say(L"Save state", L"Salvar estado", L"Guardar estado"), {}, Kind::Page, say(L"Ten slots, each with its picture", L"Dez slots, cada um com sua imagem", L"Diez slots, cada uno con su imagen"), UiIcon::Archive},
        {say(L"Load state", L"Carregar estado", L"Cargar estado"), {}, Kind::Page, {}, UiIcon::Archive},
        {say(L"Picture", L"Imagem", L"Imagen"), PictureName(say, m.picture), Kind::Choice, say(L"How the game fills the screen", L"Como o jogo ocupa a tela", L"Cómo ocupa el juego la pantalla"), UiIcon::Display},
        {say(L"Buttons", L"Botões", L"Botones"), {}, Kind::Page, say(L"Which Xbox button plays each of the console's", L"Qual botão do Xbox faz cada botão do console", L"Qué botón del Xbox hace cada botón de la consola"), UiIcon::Controller},
        {say(L"Reset game", L"Reiniciar jogo", L"Reiniciar juego"), {}, Kind::Action, say(L"Progress not saved is lost", L"O que não foi salvo se perde", L"Lo no guardado se pierde"), UiIcon::Clock},
        {say(L"Save state and exit", L"Salvar estado e sair", L"Guardar estado y salir"), {}, Kind::Action, say(L"The game opens here next time", L"Na próxima vez, o jogo abre aqui", L"La próxima vez, el juego abre aquí"), UiIcon::Exit},
        {say(L"Exit without saving a state", L"Sair sem salvar estado", L"Salir sin guardar estado"), {}, Kind::Action, say(L"The game's own saves are kept", L"Os saves do próprio jogo são mantidos", L"Las partidas del juego se conservan"), UiIcon::Library},
    };
    page.selected = m.row;
    page.sharp = m.row == Picture;
    page.keep_note_room = true;
    page.prompts = {{L"A", say(L"Choose", L"Escolher", L"Elegir")}, {L"B", say(L"Resume", L"Continuar", L"Continuar")}};
    return page;
}

} // namespace Jadyx::Classic::Menu
