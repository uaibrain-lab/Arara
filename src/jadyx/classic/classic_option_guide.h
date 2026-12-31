// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// How Arara shows a core's own settings: the ones that matter on a TV first, in groups and in the
// player's language (Picture, Sound, Controls, System, Network), every other one under Advanced with the core's
// own words, and none of those that do nothing on the console or would take the game off the screen.
// Some settings also start at Arara's value rather than the core's (the resolution of the 3D consoles,
// for a 1080p TV). Used by the game's menu (classic_menu.h) and by Settings > Emulators.

#include <algorithm>
#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "jadyx/classic/classic_settings.h"

namespace Jadyx::Classic::Guide {

enum class Group : unsigned char { Picture, Sound, Controls, System, Network, Advanced, Count };

/// The group's name, in English, Portuguese and Spanish.
inline std::array<std::wstring_view, 3> GroupName(Group group) {
    switch (group) {
    case Group::Picture: return {L"Picture", L"Imagem", L"Imagen"};
    case Group::Sound: return {L"Sound", L"Som", L"Sonido"};
    case Group::Controls: return {L"Controls", L"Controles", L"Mandos"};
    case Group::System: return {L"System", L"Sistema", L"Sistema"};
    case Group::Network: return {L"Network play", L"Jogo em rede", L"Juego en red"};
    default: return {L"Advanced", L"Avançadas", L"Avanzadas"};
    }
}
inline std::array<std::wstring_view, 3> GroupHint(Group group) {
    switch (group) {
    case Group::Picture: return {L"Resolution, filters and the shape of the picture", L"Resolução, filtros e formato da imagem", L"Resolución, filtros y forma de la imagen"};
    case Group::Sound: return {L"How the console sounds", L"Como o console soa", L"Cómo suena la consola"};
    case Group::Controls: return {L"Vibration and the console's pad", L"Vibração e o controle do console", L"Vibración y el mando de la consola"};
    case Group::System: return {L"Region, language and loading", L"Região, idioma e carregamento", L"Región, idioma y carga"};
    case Group::Network: return {L"Playing with other consoles, on your network or online", L"Jogar com outros consoles, na sua rede ou pela internet",
                                 L"Jugar con otras consolas, en tu red o por internet"};
    default: return {L"Everything else, in the emulator's own words", L"Todo o resto, com os nomes do próprio emulador", L"Todo lo demás, con los nombres del propio emulador"};
    }
}

/// A setting Arara names itself: its group, its name and a line about it in each language, and the
/// value it starts at when that is not the core's (empty: the core's).
struct Entry {
    std::string_view key;
    Group group;
    std::wstring_view en, pt, es;
    std::wstring_view hint_en, hint_pt, hint_es;
    std::string_view start{};
};

inline constexpr std::array Entries{
    // Nintendo DS (melonDS): the stylus on the right stick (R3 touches) and the 3D drawn on its own
    // thread. Its screens stay one above the other (the picture's shape is the console's row).
    Entry{"melonds_touch_mode", Group::Controls, L"Stylus", L"Caneta", L"Lápiz",
          L"Joystick: the right stick moves it and R3 touches", L"Joystick: o direcional direito move e R3 toca", L"Joystick: el stick derecho lo mueve y R3 toca",
          "Joystick"},
    Entry{"melonds_threaded_renderer", Group::Picture, L"3D on its own thread", L"3D em uma thread própria", L"3D en un hilo propio",
          L"Faster on the console's cores", L"Mais rápido nos núcleos do console", L"Más rápido en los núcleos de la consola", "enabled"},
    // PlayStation (SwanStation).
    Entry{"swanstation_GPU_ResolutionScale", Group::Picture, L"Internal resolution", L"Resolução interna", L"Resolución interna",
          L"4x is sharp on a 1080p TV; higher is slower", L"4x fica nítido numa TV 1080p; mais alto pesa mais", L"4x es nítido en una TV 1080p; más alto es más lento", "4"},
    Entry{"swanstation_GPU_PGXPEnable", Group::Picture, L"Steady 3D (PGXP)", L"3D sem tremer (PGXP)", L"3D sin temblor (PGXP)",
          L"Stops polygons wobbling; turn off if a game shows faults", L"Tira o tremido dos polígonos; desligue se um jogo falhar", L"Quita el temblor de los polígonos; apágalo si un juego falla", "true"},
    Entry{"swanstation_GPU_TextureFilter", Group::Picture, L"Texture filter", L"Filtro de texturas", L"Filtro de texturas",
          L"Smooths the game's textures", L"Suaviza as texturas do jogo", L"Suaviza las texturas del juego"},
    Entry{"swanstation_GPU_TrueColor", Group::Picture, L"True color", L"Cores reais (24 bits)", L"Color real (24 bits)",
          L"Removes the console's colour dithering", L"Tira o pontilhado das cores do console", L"Quita el tramado de color de la consola"},
    Entry{"swanstation_GPU_MSAA", Group::Picture, L"Anti-aliasing (MSAA)", L"Antisserrilhado (MSAA)", L"Antialiasing (MSAA)",
          L"Smooths the edges of 3D", L"Suaviza as bordas do 3D", L"Suaviza los bordes del 3D"},
    Entry{"swanstation_GPU_WidescreenHack", Group::Picture, L"Widescreen (16:9)", L"Tela larga (16:9)", L"Pantalla ancha (16:9)",
          L"Widens the 3D view; menus and 2D may stretch", L"Alarga a visão do 3D; menus e 2D podem esticar", L"Ensancha la vista 3D; menús y 2D pueden estirarse"},
    Entry{"swanstation_Display_AspectRatio", Group::Picture, L"Aspect ratio", L"Proporção", L"Proporción",
          L"The shape of the picture", L"O formato da imagem", L"La forma de la imagen"},
    Entry{"swanstation_Display_CropMode", Group::Picture, L"Crop borders", L"Cortar bordas", L"Recortar bordes",
          L"How much of the picture's edge is hidden", L"Quanto da borda da imagem fica escondido", L"Cuánto del borde de la imagen se oculta"},
    Entry{"swanstation_Controller_EnableRumble", Group::Controls, L"Vibration", L"Vibração", L"Vibración",
          L"For games that vibrate the DualShock", L"Nos jogos que vibram o DualShock", L"En los juegos que hacen vibrar el DualShock"},
    Entry{"swanstation_Controller1_ForceAnalog", Group::Controls, L"Analog pad on start", L"Controle analógico ao iniciar", L"Mando analógico al iniciar",
          L"Starts the DualShock in analog mode", L"Liga o modo analógico do DualShock", L"Activa el modo analógico del DualShock"},
    Entry{"swanstation_ControllerPorts_MultitapMode", Group::Controls, L"Multitap (up to 4 players)", L"Multitap (até 4 jogadores)", L"Multitap (hasta 4 jugadores)",
          L"For games made for it; port 1 is enough for four players", L"Para jogos feitos para ele; a porta 1 já dá quatro jogadores", L"Para juegos hechos para él; el puerto 1 basta para cuatro jugadores"},
    Entry{"swanstation_Console_Region", Group::System, L"Region", L"Região", L"Región",
          L"Which console is emulated; Auto follows the disc", L"Qual console é emulado; Automático segue o disco", L"Qué consola se emula; Auto sigue el disco"},
    Entry{"swanstation_CDROM_ReadSpeedup", Group::System, L"Faster CD reading", L"Leitura de CD mais rápida", L"Lectura de CD más rápida",
          L"Shorter loading; a few games need 1x", L"Carregamentos mais curtos; alguns jogos precisam de 1x", L"Cargas más cortas; algunos juegos necesitan 1x"},
    Entry{"swanstation_BIOS_PatchFastBoot", Group::System, L"Skip the boot screen", L"Pular a abertura do console", L"Saltar el arranque",
          L"Goes straight to the game", L"Vai direto para o jogo", L"Va directo al juego"},
    // PSP (PPSSPP).
    Entry{"ppsspp_internal_resolution", Group::Picture, L"Internal resolution", L"Resolução interna", L"Resolución interna",
          L"3x is sharp on a 1080p TV; higher is slower", L"3x fica nítido numa TV 1080p; mais alto pesa mais", L"3x es nítido en una TV 1080p; más alto es más lento", "1440x816"},
    Entry{"ppsspp_texture_filtering", Group::Picture, L"Texture filter", L"Filtro de texturas", L"Filtro de texturas", {}, {}, {}},
    Entry{"ppsspp_texture_anisotropic_filtering", Group::Picture, L"Anisotropic filtering", L"Filtro anisotrópico", L"Filtro anisotrópico",
          L"Sharper textures seen at an angle", L"Texturas mais nítidas vistas de lado", L"Texturas más nítidas vistas de lado"},
    Entry{"ppsspp_texture_scaling_level", Group::Picture, L"Texture upscaling", L"Ampliar texturas", L"Escalar texturas",
          L"Smoother textures; slower", L"Texturas mais suaves; pesa mais", L"Texturas más suaves; más lento"},
    Entry{"ppsspp_mulitsample_level", Group::Picture, L"Anti-aliasing (MSAA)", L"Antisserrilhado (MSAA)", L"Antialiasing (MSAA)", {}, {}, {}},
    Entry{"ppsspp_frameskip", Group::Picture, L"Frame skip", L"Pular quadros", L"Saltar fotogramas",
          L"Only for games that run slowly", L"Só para jogos que ficam lentos", L"Solo para juegos que van lentos"},
    Entry{"ppsspp_button_preference", Group::Controls, L"Confirm button", L"Botão de confirmar", L"Botón de confirmar",
          L"Cross or Circle, as on Japanese consoles", L"Xis ou Bola, como nos consoles japoneses", L"Equis o Círculo, como en las consolas japonesas"},
    Entry{"ppsspp_analog_deadzone", Group::Controls, L"Analog dead zone", L"Zona morta do analógico", L"Zona muerta del analógico", {}, {}, {}},
    Entry{"ppsspp_language", Group::System, L"Language", L"Idioma", L"Idioma",
          L"The PSP's own language, for games that have several", L"O idioma do próprio PSP, nos jogos que têm vários", L"El idioma de la PSP, en juegos con varios"},
    Entry{"ppsspp_psp_model", Group::System, L"PSP model", L"Modelo do PSP", L"Modelo de PSP", {}, {}, {}},
    // PSP ad hoc play, the PSP's own wireless games: with a public server online, or one console of the
    // network as the server for the others (they give its IP address, digit by digit, NetworkKey).
    Entry{"ppsspp_enable_wlan", Group::Network, L"Ad hoc play", L"Jogo ad hoc", L"Juego ad hoc",
          L"On in every console that plays together; a few games misbehave with it", L"Ligado em todo console que joga junto; alguns jogos estranham",
          L"Activado en cada consola que juega junta; algunos juegos fallan"},
    Entry{"ppsspp_change_pro_ad_hoc_server_address", Group::Network, L"Ad hoc server", L"Servidor ad hoc", L"Servidor ad hoc",
          L"A public one to play online, or IP address for a console of your network", L"Um público para jogar pela internet, ou endereço IP para um console da sua rede",
          L"Uno público para jugar por internet, o dirección IP para una consola de tu red"},
    Entry{"ppsspp_enable_builtin_pro_ad_hoc_server", Group::Network, L"Be the server", L"Ser o servidor", L"Ser el servidor",
          L"On one console of your network; the others give its IP address", L"Em um console da sua rede; os outros põem o IP dele",
          L"En una consola de tu red; las demás ponen su IP"},
    Entry{"ppsspp_wlan_channel", Group::Network, L"Wireless channel", L"Canal sem fio", L"Canal inalámbrico", {}, {}, {}},
    Entry{"ppsspp_cache_iso", Group::System, L"Load the game into memory", L"Carregar o jogo na memória", L"Cargar el juego en memoria",
          L"Faster loading; uses more memory", L"Carrega mais rápido; usa mais memória", L"Carga más rápido; usa más memoria"},
    // Dreamcast (parallel-dc).
    Entry{"reicast_internal_resolution", Group::Picture, L"Internal resolution", L"Resolução interna", L"Resolución interna",
          L"2x is sharp on a 1080p TV; higher is slower", L"2x fica nítido numa TV 1080p; mais alto pesa mais", L"2x es nítido en una TV 1080p; más alto es más lento", "2x"},
    Entry{"reicast_widescreen_hack", Group::Picture, L"Widescreen (16:9)", L"Tela larga (16:9)", L"Pantalla ancha (16:9)",
          L"Widens the 3D view; some games show faults", L"Alarga a visão do 3D; alguns jogos falham", L"Ensancha la vista 3D; algunos juegos fallan"},
    Entry{"reicast_widescreen_cheats", Group::Picture, L"Widescreen patches", L"Correções de tela larga", L"Parches de pantalla ancha",
          L"16:9 made for each game, where there is one", L"16:9 feito para cada jogo, quando existe", L"16:9 hecho para cada juego, si existe"},
    Entry{"reicast_anisotropic_filtering", Group::Picture, L"Anisotropic filtering", L"Filtro anisotrópico", L"Filtro anisotrópico", {}, {}, {}},
    Entry{"reicast_cable_type", Group::Picture, L"Video cable", L"Cabo de vídeo", L"Cable de vídeo",
          L"Some games only run with VGA or RGB", L"Alguns jogos só rodam com VGA ou RGB", L"Algunos juegos solo funcionan con VGA o RGB"},
    Entry{"reicast_enable_purupuru", Group::Controls, L"Vibration (Puru Puru)", L"Vibração (Puru Puru)", L"Vibración (Puru Puru)", {}, {}, {}},
    Entry{"reicast_analog_stick_deadzone", Group::Controls, L"Analog dead zone", L"Zona morta do analógico", L"Zona muerta del analógico", {}, {}, {}},
    Entry{"reicast_region", Group::System, L"Region", L"Região", L"Región", {}, {}, {}},
    Entry{"reicast_language", Group::System, L"Language", L"Idioma", L"Idioma", {}, {}, {}},
    // Dreamcast online: the modem or the Broadband Adapter in the expansion port, and DCNet, the relay
    // that takes the games' old online services to the servers that keep them going.
    Entry{"reicast_network_device", Group::Network, L"Expansion port", L"Porta de expansão", L"Puerto de expansión",
          L"The modem or the Broadband Adapter, for the online games; restart the game", L"O modem ou o Broadband Adapter, para os jogos online; reinicie o jogo",
          L"El módem o el Broadband Adapter, para los juegos en línea; reinicia el juego"},
    Entry{"reicast_dcnet", Group::Network, L"DCNet", L"DCNet", L"DCNet",
          L"Online through the DCNet relay, where the games' servers are kept going", L"Online pelo DCNet, onde os servidores dos jogos continuam no ar",
          L"En línea por DCNet, donde los servidores de los juegos siguen activos"},
    Entry{"reicast_gdrom_fast_loading", Group::System, L"Faster disc loading", L"Leitura de disco mais rápida", L"Lectura de disco más rápida", {}, {}, {}},
    // GameCube (Dolphin): the Broadband Adapter in serial port 1. Built in, Dolphin's own network answers
    // for it (games online on the servers kept going for them, Phantasy Star Online first); XLink
    // Kai joins LAN games through its program on a computer of the network.
    Entry{"dolphin_gc_sp1", Group::Network, L"Network adapter (SP1)", L"Adaptador de rede (SP1)", L"Adaptador de red (SP1)",
          L"Built-in goes online; XLink plays LAN games through XLink Kai on a computer",
          L"Embutido entra na internet; XLink joga em rede local pelo XLink Kai num computador",
          L"Integrado entra en internet; XLink juega en red local con XLink Kai en un ordenador"},
    // Arara's network play for two consoles (classic_netplay.h): the game kept in step, frame by frame.
    Entry{"arara_netplay", Group::Network, L"Network play (two consoles)", L"Jogo em rede (dois consoles)", L"Juego en red (dos consolas)",
          L"Same game on both, Host on one and Join on the other, in the same online room or network",
          L"O mesmo jogo nos dois, Hospedar em um e Entrar no outro, na mesma sala online ou rede",
          L"El mismo juego en ambas, Anfitrión en una y Unirse en la otra, misma sala en línea o red"},
    // Nintendo 64 (ParaLLEl-N64, angrylion on the CPU). The recompiler is the fast one; Arara starts on the
    // cached interpreter until the recompiler is proven on the console, and falls back to it where the
    // recompiler cannot have its code cache.
    Entry{"parallel-n64-cpucore", Group::System, L"CPU", L"Processador", L"Procesador",
          L"The recompiler is faster; the cached interpreter is the safe choice",
          L"O recompilador é mais rápido; o interpretador com cache é a escolha segura",
          L"El recompilador es más rápido; el intérprete con caché es la opción segura", "cached_interpreter"},
    Entry{"parallel-n64-pak1", Group::Controls, L"Controller pak", L"Acessório do controle", L"Accesorio del mando",
          L"Memory for saves, or vibration", L"Memória para saves, ou vibração", L"Memoria para guardar, o vibración"},
    Entry{"parallel-n64-angrylion-overscan", Group::Picture, L"Show the edges (overscan)", L"Mostrar as bordas (overscan)",
          L"Mostrar los bordes (overscan)", {}, {}, {}},
    // GameCube and Wii (Dolphin).
    Entry{"dolphin_efb_scale", Group::Picture, L"Internal resolution", L"Resolução interna", L"Resolución interna",
          L"Higher is sharper and slower", L"Mais alto fica mais nítido e pesa mais", L"Más alto es más nítido y más lento"},
    // NES (Mesen).
    Entry{"mesen_ntsc_filter", Group::Picture, L"TV filter", L"Filtro de TV", L"Filtro de TV",
          L"The look of an old TV's cable", L"O visual do cabo de uma TV antiga", L"El aspecto del cable de una TV antigua"},
    Entry{"mesen_palette", Group::Picture, L"Colour palette", L"Paleta de cores", L"Paleta de colores", {}, {}, {}},
    Entry{"mesen_aspect_ratio", Group::Picture, L"Aspect ratio", L"Proporção", L"Proporción", {}, {}, {}},
    Entry{"mesen_nospritelimit", Group::Picture, L"No sprite limit", L"Sem limite de sprites", L"Sin límite de sprites",
          L"Less flicker when many sprites are on screen", L"Menos piscadas com muitos sprites na tela", L"Menos parpadeo con muchos sprites"},
    Entry{"mesen_region", Group::System, L"Region", L"Região", L"Región", {}, {}, {}},
    // Master System and Game Gear (Gearsystem).
    Entry{"gearsystem_aspect_ratio", Group::Picture, L"Aspect ratio", L"Proporção", L"Proporción", {}, {}, {}},
    Entry{"gearsystem_no_sprite_limit", Group::Picture, L"No sprite limit", L"Sem limite de sprites", L"Sin límite de sprites", {}, {}, {}},
    Entry{"gearsystem_region", Group::System, L"Region", L"Região", L"Región", {}, {}, {}},
    // Game Boy, Color and Advance (mGBA).
    Entry{"mgba_gb_colors", Group::Picture, L"Game Boy colours", L"Cores do Game Boy", L"Colores de Game Boy", {}, {}, {}},
    Entry{"mgba_color_correction", Group::Picture, L"Colour correction", L"Correção de cor", L"Corrección de color",
          L"Colours as the handheld's screen showed them", L"Cores como a tela do portátil mostrava", L"Colores como los mostraba la pantalla"},
    Entry{"mgba_interframe_blending", Group::Picture, L"Frame blending", L"Mistura de quadros", L"Mezcla de fotogramas",
          L"For games that flicker on purpose", L"Para jogos que piscam de propósito", L"Para juegos que parpadean a propósito"},
    Entry{"mgba_sgb_borders", Group::Picture, L"Super Game Boy borders", L"Bordas do Super Game Boy", L"Bordes de Super Game Boy", {}, {}, {}},
    Entry{"mgba_gb_model", Group::System, L"Game Boy model", L"Modelo do Game Boy", L"Modelo de Game Boy", {}, {}, {}},
};

inline const Entry* Find(std::string_view key) {
    for (const auto& entry : Entries)
        if (entry.key == key) return &entry;
    return nullptr;
}

/// Settings that do nothing on the console, or would take the game off the screen or out of the
/// package: BIOS paths, logging, network play, the memory a UWP app cannot map, renderers, VR.
inline bool Hidden(std::string_view key) {
    constexpr std::array<std::string_view, 24> exact{
        "swanstation_BIOS_PathNTSCJ", "swanstation_BIOS_PathNTSCU", "swanstation_BIOS_PathPAL", "swanstation_Logging_LogLevel",
        "swanstation_CPU_FastmemMode", "swanstation_CPU_FastmemRewrite", "swanstation_GPU_Renderer", "swanstation_Display_ShowOSDMessages",
        "swanstation_GPU_UseSoftwareRendererForReadbacks", "swanstation_GPU_UseThread",
        "ppsspp_enable_upnp", "ppsspp_upnp_use_original_port", "ppsspp_port_offset",
        "ppsspp_minimum_timeout", "ppsspp_forced_first_connect", "ppsspp_vr_mode", "ppsspp_software_rendering", "ppsspp_backend",
        "reicast_dump_textures", "reicast_texture_debug", "reicast_custom_textures",
        "dolphin_renderer", "mesen_hdpacks", "mesen_ramstate"};
    if (std::find(exact.begin(), exact.end(), key) != exact.end()) return true;
    for (const std::string_view prefix : {"melonds_opengl", "melonds_jit", "melonds_screen_layout", "melonds_hybrid", "melonds_screen_gap",
                                          "ppsspp_change_mac_address", "reicast_hdr_",
                                          // N64: the renderers and the RSP need OpenGL or Vulkan, which this build has not.
                                          "parallel-n64-gfxplugin", "parallel-n64-rspplugin", "parallel-n64-parallel-rdp",
                                          "parallel-n64-mouse",
                                          "swanstation_Controller3", "swanstation_Controller4", "swanstation_Controller5",
                                          "swanstation_Controller6", "swanstation_Controller7", "swanstation_Controller8"})
        if (key.starts_with(prefix)) return true;
    return false;
}

/// Values a setting has that the console cannot use, left out of its list: the GameCube adapters that
/// need a network driver or a program of the computer's (TAP, tapserver, IPC), and the arcade board.
inline std::map<std::string, std::vector<std::string>> HiddenValues() {
    return {{"dolphin_gc_sp1", {"0", "5", "6", "11", "13", "14"}}};
}

/// The value a setting starts at in Arara, where it is not the core's own (and is one of its values).
inline std::map<std::string, std::string> StartValues() {
    std::map<std::string, std::string> out;
    for (const auto& entry : Entries)
        if (!entry.start.empty()) out.emplace(entry.key, entry.start);
    return out;
}

/// A value's label in the player's language where it is a plain yes or no; the core's otherwise.
inline std::wstring ValueLabel(std::wstring_view label, int language) {
    std::wstring lower{label};
    for (auto& c : lower) c = static_cast<wchar_t>(c >= L'A' && c <= L'Z' ? c - L'A' + L'a' : c);
    constexpr std::array<std::array<std::wstring_view, 3>, 3> words{{
        {L"On", L"Ligado", L"Activado"}, {L"Off", L"Desligado", L"Desactivado"}, {L"Auto", L"Automático", L"Automático"}}};
    const auto i = static_cast<std::size_t>(std::clamp(language, 0, 2));
    if (lower == L"enabled" || lower == L"true" || lower == L"on") return std::wstring{words[0][i]};
    if (lower == L"disabled" || lower == L"false" || lower == L"off") return std::wstring{words[1][i]};
    if (lower == L"auto" || lower == L"automatic") return std::wstring{words[2][i]};
    return std::wstring{label};
}

/// One group as a page shows it: the settings in it, by their place in the list given.
struct Section {
    Group group;
    std::vector<std::size_t> options;
};

/// The settings in view grouped: Picture, Sound, Controls, System (Arara's named settings, in the order
/// above), then Advanced (every other, in the core's order). A group with nothing in it is left out.
/// Settings Arara does not name one by one but keeps in Network play: the digits of the ad hoc server's
/// IP address, which PPSSPP asks for one option a digit.
inline bool NetworkKey(std::string_view key) { return key.starts_with("ppsspp_pro_ad_hoc_server_address"); }

template <class Option>
inline std::vector<Section> Sections(const std::vector<Option>& options) {
    std::array<std::vector<std::pair<std::size_t, std::size_t>>, static_cast<std::size_t>(Group::Count)> found;
    for (std::size_t i = 0; i < options.size(); ++i) {
        const auto* entry = Find(options[i].key);
        const auto group = entry ? entry->group : NetworkKey(options[i].key) ? Group::Network : Group::Advanced;
        // Named ones first, in Entries' order; the rest after them, in the core's.
        const auto order = entry ? static_cast<std::size_t>(entry - Entries.data()) : Entries.size() + i;
        found[static_cast<std::size_t>(group)].emplace_back(order, i);
    }
    std::vector<Section> out;
    for (std::size_t g = 0; g < found.size(); ++g) {
        if (found[g].empty()) continue;
        std::sort(found[g].begin(), found[g].end());
        Section section{static_cast<Group>(g), {}};
        for (const auto& [order, index] : found[g]) section.options.push_back(index);
        out.push_back(std::move(section));
    }
    return out;
}

} // namespace Jadyx::Classic::Guide
