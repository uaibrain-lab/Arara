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
    case 1: return Say(L"Volume", L"Volume", L"Volumen");
    case 2: return Say(L"Fast-forward volume", L"Volume no avanço", L"Volumen rápido");
    case 3: return Say(L"Mute", L"Silenciar", L"Silenciar");
    case 4: return Say(L"Normal speed", L"Velocidade normal", L"Velocidad normal");
    case 5: return Say(L"Fast-forward speed", L"Velocidade do avanço", L"Velocidad rápida");
    case 6: return Say(L"Slow-motion speed", L"Velocidade lenta", L"Velocidad lenta");
    case 7: return Say(L"Sync to display", L"Sincronizar com a tela", L"Sincronizar con la pantalla");
    case 8: return Say(L"VSync timing", L"Temporização pelo VSync", L"Temporización por VSync");
    case 9: return Say(L"Widescreen patches", L"Patches widescreen", L"Parches panorámicos");
    case 10: return Say(L"No-interlace patches", L"Patches sem entrelaçamento", L"Parches sin entrelazado");
    case 11: return Say(L"Cheats", L"Trapaças", L"Trucos");
    case 17: return Say(L"Internal resolution", L"Resolução interna", L"Resolución interna");
    case 18: return Say(L"Aspect ratio", L"Proporção da tela", L"Relación de aspecto");
    case 19: return L"VSync";
    case 20: return Say(L"Texture filtering", L"Filtro de texturas", L"Filtro de texturas");
    case 21: return Say(L"Display filtering", L"Filtro da tela", L"Filtro de pantalla");
    case 22: return Say(L"Deinterlacing", L"Desentrelaçamento", L"Desentrelazado");
    case 23: return Say(L"Anisotropic filtering", L"Filtro anisotrópico", L"Filtro anisotrópico");
    case 24: return Say(L"Blending accuracy", L"Precisão de mistura", L"Precisión de mezcla");
    case 25: return Say(L"Texture preload", L"Pré-carregar texturas", L"Precargar texturas");
    case 26: return L"FXAA";
    case 27: return Say(L"Integer scaling", L"Escala inteira", L"Escala entera");
    case 28: return Say(L"Anti-blur", L"Reduzir borrão", L"Reducir desenfoque");
    case 29: return Say(L"Skip duplicate frames", L"Pular quadros duplicados", L"Omitir cuadros duplicados");
    case 30: return Say(L"CAS sharpening", L"Nitidez CAS", L"Nitidez CAS");
    case 31: return Say(L"CAS strength", L"Intensidade do CAS", L"Intensidad del CAS");
    case 33: return L"FPS";
    case 34: return Say(L"Speed", L"Velocidade", L"Velocidad");
    case 35: return L"VPS";
    case 36: return Say(L"Resolution", L"Resolução", L"Resolución");
    case 37: return L"CPU";
    case 38: return L"GPU";
    case 39: return Say(L"Indicators", L"Indicadores", L"Indicadores");
    case 40: return Say(L"Frame times", L"Tempo dos quadros", L"Tiempo de cuadros");
    case 41: return Say(L"Version", L"Versão", L"Versión");
    case 42: return Say(L"Hardware info", L"Informações do hardware", L"Información de hardware");
    case 43: return Say(L"Controller inputs", L"Comandos do controle", L"Entradas del mando");
    default: return {};
    }
}

inline std::wstring QuickValue(int id, int value) {
    const auto off = Say(L"Off", L"Desligado", L"Desactivado");
    const auto pick = [value](std::initializer_list<const wchar_t*> names) -> std::wstring {
        return value >= 0 && static_cast<std::size_t>(value) < names.size() ? names.begin()[value] : L"?";
    };
    switch (id) {
    case 1: case 2: case 4: case 5: case 6: case 31: return std::to_wstring(value) + L"%";
    case 17:
        return value > 0 ? std::to_wstring(value) + L"x" : std::wstring{Say(L"Unavailable", L"Indisponível", L"No disponible")};
    case 18:
        return pick({Say(L"Stretch", L"Esticar", L"Estirar"), L"Original", L"4:3", L"16:9", L"10:7",
                     Say(L"Automatic", L"Automático", L"Automático")});
    case 20: return pick({Say(L"Nearest", L"Nenhum", L"Ninguno"), Say(L"Forced", L"Forçado", L"Forzado"), L"PS2",
                          Say(L"Forced, except sprites", L"Forçado, menos sprites", L"Forzado, menos sprites")});
    case 21: return pick({off, Say(L"Smooth", L"Suave", L"Suave"), Say(L"Sharp", L"Nítido", L"Nítido")});
    case 22: return pick({Say(L"Automatic", L"Automático", L"Automático"), off, L"Weave TFF", L"Weave BFF", L"Bob TFF", L"Bob BFF",
                          L"Blend TFF", L"Blend BFF", L"Adaptive TFF", L"Adaptive BFF"});
    case 23: return value ? std::to_wstring(value) + L"x" : std::wstring{off};
    case 24: return pick({Say(L"Minimum", L"Mínima", L"Mínima"), Say(L"Basic", L"Básica", L"Básica"), Say(L"Medium", L"Média", L"Media"),
                          Say(L"High", L"Alta", L"Alta"), Say(L"Full", L"Completa", L"Completa"), Say(L"Maximum", L"Máxima", L"Máxima")});
    case 25: return pick({off, Say(L"Partial", L"Parcial", L"Parcial"), Say(L"Full", L"Completo", L"Completo")});
    case 30: return pick({off, Say(L"Sharpen", L"Nitidez", L"Nitidez"), Say(L"Sharpen + resize", L"Nitidez + escala", L"Nitidez + escala")});
    default: return value ? Say(L"On", L"Ligado", L"Activado") : off;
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
    case 1: return Say(L"Save states", L"Estados salvos", L"Estados guardados");
    case 2: return Say(L"Settings", L"Configurações", L"Configuración");
    case 3: return Say(L"Game information", L"Informações do jogo", L"Información del juego");
    case 4: return Say(L"System", L"Sistema", L"Sistema");
    case 5: return Say(L"Exit", L"Sair", L"Salir");
    default: return L"Arara";
    }
}

inline std::wstring BankName(unsigned bank) {
    return bank == 1 ? Say(L"Graphics", L"Gráficos", L"Gráficos") :
           bank == 2 ? Say(L"Performance indicators", L"Indicadores de desempenho", L"Indicadores de rendimiento") :
                       Say(L"Audio and emulation", L"Áudio e emulação", L"Audio y emulación");
}

inline std::wstring NoticeText(const Model& m) {
    switch (m.notice) {
    case Working: return Say(L"Working…", L"Aguarde…", L"Procesando…");
    case Done: return Say(L"Done", L"Concluído", L"Completado");
    case Failed:
        return m.reason.empty() ? std::wstring{Say(L"That did not work", L"Não deu certo", L"No funcionó")} : m.reason;
    case Confirm: return Say(L"Press A again to confirm", L"Pressione A de novo para confirmar", L"Pulsa A otra vez para confirmar");
    case Pausing: return Say(L"Pausing…", L"Pausando…", L"Pausando…");
    case Kept: return Say(L"Saved for this game", L"Salvo para este jogo", L"Guardado para este juego");
    case NotKept: return Say(L"It works now, but could not be saved", L"Vale agora, mas não foi possível salvar", L"Funciona ahora, pero no se pudo guardar");
    case ControllerLost: return Say(L"The controller turned off. Press any button to go on", L"O controle desligou. Aperte qualquer botão para continuar", L"El mando se apagó. Pulsa cualquier botón para seguir");
    default: return {};
    }
}

inline GameMenuRow Row(int id, unsigned category) {
    using Kind = GameMenuRow::Kind;
    if (category == 0) {
        switch (id) {
        case 0: return {Say(L"Resume", L"Continuar", L"Continuar"), {}, Kind::Action, {}, UiIcon::Play};
        case 1: return {PageName(1), {}, Kind::Page, Say(L"Save, load and memory cards", L"Salvar, carregar e memory cards", L"Guardar, cargar y tarjetas"), UiIcon::Archive};
        case 11: return {PageName(2), {}, Kind::Page, Say(L"Graphics, audio and controllers", L"Gráficos, áudio e controles", L"Gráficos, audio y mandos"), UiIcon::Settings};
        case 13: return {PageName(3), {}, Kind::Page, {}, UiIcon::Game};
        case 3: return {PageName(4), {}, Kind::Page, Say(L"Reset and change disc", L"Reiniciar e trocar de disco", L"Reiniciar y cambiar de disco"), UiIcon::Firmware};
        default: return {PageName(5), {}, Kind::Page, Say(L"With or without saving a state", L"Salvando ou não um estado", L"Guardando o no un estado"), UiIcon::Exit};
        }
    }
    if (category == 2) {
        switch (id) {
        case 11: return {BankName(1), {}, Kind::Page, Say(L"Resolution, aspect ratio and filters", L"Resolução, proporção e filtros", L"Resolución, proporción y filtros"), UiIcon::Display};
        case 1: return {BankName(0), {}, Kind::Page, Say(L"Volume, speed and patches", L"Volume, velocidade e patches", L"Volumen, velocidad y parches"), UiIcon::Sound};
        case 2: return {BankName(2), {}, Kind::Page, Say(L"FPS and other numbers on screen", L"FPS e outros números na tela", L"FPS y otros datos en pantalla"), UiIcon::Clock};
        case 14: case 15:
            return {std::wstring{Say(L"Map controller ", L"Mapear controle ", L"Asignar mando ")} + (id == 14 ? L"1" : L"2"), {}, Kind::Page, {}, UiIcon::Controller};
        case 7: return {Say(L"Speed limit", L"Limite de velocidade", L"Límite de velocidad"), {}, Kind::Action, Say(L"Turns it on or off", L"Liga ou desliga", L"Activa o desactiva"), UiIcon::Play};
        default: return {Say(L"Switch renderer", L"Trocar renderizador", L"Cambiar renderizador"), {}, Kind::Action, Say(L"Hardware or software", L"Hardware ou software", L"Hardware o software"), UiIcon::Dice};
        }
    }
    switch (id) {
    case 1: return {Say(L"Save state", L"Salvar estado", L"Guardar estado"), {}, Kind::Page, Say(L"Choose the slot by its picture", L"Escolha o slot pela imagem", L"Elige el slot por su imagen")};
    case 2: return {Say(L"Load state", L"Carregar estado", L"Cargar estado"), {}, Kind::Page, Say(L"Also the automatic one and the one from your last exit", L"Também o automático e o da última saída", L"También el automático y el de la última salida")};
    case 10: return {Say(L"Load previous version", L"Carregar versão anterior", L"Cargar versión anterior"), {}, Kind::Page, Say(L"What each slot had before the last save", L"O que havia no slot antes de salvar por cima", L"Lo que tenía cada slot antes")};
    case 9: return {Say(L"Swap memory cards", L"Inverter memory cards", L"Intercambiar memory cards"), {}, Kind::Action, {}};
    case 3: return {Say(L"Reset game", L"Reiniciar jogo", L"Reiniciar juego"), {}, Kind::Action, Say(L"Progress not saved is lost", L"O que não foi salvo se perde", L"Lo no guardado se pierde")};
    case 4: return {Say(L"Change disc", L"Trocar disco", L"Cambiar disco"), {}, Kind::Action, {}};
    case 12: return {Say(L"Eject disc", L"Ejetar disco", L"Expulsar disco"), {}, Kind::Action, {}};
    case 5: return {Say(L"Save state and exit", L"Salvar estado e sair", L"Guardar estado y salir"), {}, Kind::Action, Say(L"The game opens here next time", L"Na próxima vez, o jogo abre aqui", L"La próxima vez, el juego abre aquí")};
    case 6: return {Say(L"Exit without saving a state", L"Sair sem salvar estado", L"Salir sin guardar estado"), {}, Kind::Action, Say(L"Memory cards are kept", L"Os memory cards são mantidos", L"Las memory cards se conservan")};
    default: return {};
    }
}

inline std::wstring StateName(unsigned number) {
    return number == 0 ? std::wstring{Say(L"Saved on exit", L"Salvo ao sair", L"Guardado al salir")}
           : number == 21 ? std::wstring{Say(L"Last session, automatic", L"Última sessão, automático", L"Última sesión, automático")}
                       : L"Slot " + std::to_wstring(number > 10 ? number - 10 : number);
}

/// Valid while `m.states` is.
inline EngineMenuPage BuildPage(const Model& m) {
    using Kind = GameMenuRow::Kind;
    const std::wstring back = Say(L"Back", L"Voltar", L"Volver");
    const std::wstring choose = Say(L"Choose", L"Escolher", L"Elegir");
    EngineMenuPage page;
    page.note = NoticeText(m);
    page.warning = m.notice == Failed || m.notice == NotKept || m.notice == Confirm || m.notice == ControllerLost;
    if (m.picking) {
        page.icon = UiIcon::Archive;
        page.title = m.list == 1 ? Say(L"Save state", L"Salvar estado", L"Guardar estado") :
                     m.list == 2 ? Say(L"Previous versions", L"Versões anteriores", L"Versiones anteriores") :
                                   Say(L"Load state", L"Carregar estado", L"Cargar estado");
        page.back = PageName(1);
        const auto empty = Say(L"Empty", L"Vazio", L"Vacío");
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
            page.note = m.list == 1 ? Say(L"Press A again to replace what is in this slot", L"Pressione A de novo para substituir o que há neste slot", L"Pulsa A otra vez para reemplazar este slot") :
                                      Say(L"Press A again. Progress not saved is lost", L"Pressione A de novo. O que não foi salvo se perde", L"Pulsa A otra vez. Lo no guardado se pierde");
        } else if (m.empty) {
            page.note = Say(L"This slot is empty", L"Este slot está vazio", L"Este slot está vacío");
        }
        page.prompts = {{L"A", m.list == 1 ? Say(L"Save here", L"Salvar aqui", L"Guardar aquí") : Say(L"Load", L"Carregar", L"Cargar")}, {L"B", back}};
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
        page.prompts = {{L"LB/RB", Say(L"Section", L"Seção", L"Sección")}, {L"A", Say(L"Change", L"Alterar", L"Cambiar")}, {L"B", back}};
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
            std::wstring name = colon == std::wstring::npos ? std::wstring{Say(L"Title", L"Título", L"Título")} : line.substr(0, colon);
            if (name == L"Version") name = Say(L"Version", L"Versão", L"Versión");
            else if (name == L"Disc") name = Say(L"File", L"Arquivo", L"Archivo");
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
    page.prompts = {{L"A", choose}, {L"B", m.category ? back : std::wstring{Say(L"Resume", L"Continuar", L"Continuar")}}};
    return page;
}

inline EngineMappingPage BuildMapping(const Ps2BindingWizard& wizard) {
    using Phase = Ps2BindingWizard::Phase;
    const std::array<const wchar_t*, Ps2BindingCount> buttons{
        Say(L"Cross", L"Cruz", L"Cruz"), Say(L"Circle", L"Círculo", L"Círculo"), Say(L"Square", L"Quadrado", L"Cuadrado"), Say(L"Triangle", L"Triângulo", L"Triángulo"),
        L"L1", L"R1", L"L2", L"R2", L"L3", L"R3", L"Select", L"Start",
        Say(L"D-pad up", L"Direcional ↑", L"Cruceta ↑"), Say(L"D-pad down", L"Direcional ↓", L"Cruceta ↓"), Say(L"D-pad left", L"Direcional ←", L"Cruceta ←"), Say(L"D-pad right", L"Direcional →", L"Cruceta →"),
        Say(L"Left stick up", L"Analógico E ↑", L"Stick izq. ↑"), Say(L"Left stick down", L"Analógico E ↓", L"Stick izq. ↓"), Say(L"Left stick left", L"Analógico E ←", L"Stick izq. ←"), Say(L"Left stick right", L"Analógico E →", L"Stick izq. →"),
        Say(L"Right stick up", L"Analógico D ↑", L"Stick der. ↑"), Say(L"Right stick down", L"Analógico D ↓", L"Stick der. ↓"), Say(L"Right stick left", L"Analógico D ←", L"Stick der. ←"), Say(L"Right stick right", L"Analógico D →", L"Stick der. →")};
    const std::array<const wchar_t*, Ps2BindingCount> physical{
        L"A", L"B", L"X", L"Y", L"LB", L"RB", L"LT", L"RT", L"LS", L"RS", L"View", L"Menu",
        Say(L"Pad ↑", L"Dir. ↑", L"Cruz ↑"), Say(L"Pad ↓", L"Dir. ↓", L"Cruz ↓"), Say(L"Pad ←", L"Dir. ←", L"Cruz ←"), Say(L"Pad →", L"Dir. →", L"Cruz →"),
        L"LS ↑", L"LS ↓", L"LS ←", L"LS →", L"RS ↑", L"RS ↓", L"RS ←", L"RS →"};
    EngineMappingPage page;
    page.title = std::wstring{Say(L"Map controller ", L"Mapear controle ", L"Asignar mando ")} + std::to_wstring(wizard.port);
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
        page.button = Say(L"All set?", L"Tudo certo?", L"¿Todo listo?");
        page.instruction = Say(L"Check the list beside before saving.", L"Confira a lista ao lado antes de salvar.", L"Revisa la lista antes de guardar.");
        page.prompts = {{L"A", Say(L"Save", L"Salvar", L"Guardar")}, {L"X", Say(L"Redo last", L"Refazer o último", L"Repetir el último")}, {L"B", Say(L"Discard", L"Descartar", L"Descartar")}};
        return page;
    }
    page.caption = Say(L"PS2 button", L"Botão do PS2", L"Botón de PS2");
    page.button = buttons[std::min(wizard.step, Ps2BindingCount - 1)];
    const bool recorded = wizard.phase == Phase::Release && wizard.candidate >= 0;
    page.instruction = wizard.ambiguous ? Say(L"Use one input at a time.", L"Use uma entrada por vez.", L"Usa un botón a la vez.") :
                       wizard.duplicate ? Say(L"Already used. Try another.", L"Esse já foi usado. Tente outro.", L"Ya se usó. Prueba otro.") :
                       recorded ? Say(L"Recorded. Release it.", L"Registrado. Pode soltar.", L"Registrado. Suéltalo.") :
                       wizard.phase == Phase::Capture ? Say(L"Press the button you want here.", L"Pressione o botão que você quer aqui.", L"Pulsa el botón que quieras aquí.") :
                                                        Say(L"Release all buttons.", L"Solte todos os botões.", L"Suelta todos los botones.");
    if (recorded) page.recorded = physical[wizard.candidate];
    if (wizard.device_id.empty())
        page.hint = Say(L"The controller that presses first is the one being mapped.", L"O controle que apertar primeiro é o que será mapeado.", L"El mando que pulse primero es el que se asigna.");
    page.prompts = {{L"Menu + View", Say(L"Cancel", L"Cancelar", L"Cancelar")}};
    return page;
}

} // namespace Jadyx::Ps2Pause
