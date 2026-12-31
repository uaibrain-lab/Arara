// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Arara's own setting for network play (classic_netplay.h), offered with the core's settings of each
// console that can play it, in the Network play group: off, host (player 1) or join (player 2). The
// two consoles find each other by themselves: in the online room both are in (over the internet), or
// else on the console's own network.

#include <string>
#include <string_view>
#include "jadyx/classic/classic_systems.h"
#include "jadyx/classic/libretro.h"

namespace Jadyx::Classic::Netplay {

inline constexpr std::string_view OptionKey = "arara_netplay";

/// Consoles whose cores give the same game from the same state and buttons, with states small enough to
/// send. Not the PSP, Dreamcast and GameCube, which play online on their own (and whose states are large).
inline bool Offered(System system) {
    switch (system) {
    case System::Psp: case System::Dreamcast: case System::GameCube: return false;
    default: return true;
    }
}

enum class Mode { Off, Host, Join };
inline Mode ModeOf(std::string_view value) {
    return value == "host" ? Mode::Host : value == "join" ? Mode::Join : Mode::Off;
}

/// The setting's definition for the core's list, in the player's language ("pt", "es" or another).
/// Points into static text: valid for the whole run.
inline const retro_core_option_definition* Definitions(std::string_view language) {
    struct Text { const char *desc, *info, *off, *host, *join; };
    static constexpr Text en{"Network play (two consoles)", "Both consoles open the same game, one with Host and the other with Join, on the same network or in the same online room",
                             "Off", "Host (player 1)", "Join (player 2)"};
    static constexpr Text pt{"Jogo em rede (dois consoles)", "Os dois consoles abrem o mesmo jogo, um com Hospedar e o outro com Entrar, na mesma rede ou na mesma sala online",
                             "Desligado", "Hospedar (jogador 1)", "Entrar (jogador 2)"};
    static constexpr Text es{"Juego en red (dos consolas)", "Las dos consolas abren el mismo juego, una con Anfitrión y la otra con Unirse, en la misma red o la misma sala en línea",
                             "Desactivado", "Anfitrión (jugador 1)", "Unirse (jugador 2)"};
    const auto& t = language.starts_with("pt") ? pt : language.starts_with("es") ? es : en;
    static thread_local retro_core_option_definition list[2]{};
    list[0] = {};
    list[0].key = "arara_netplay";
    list[0].desc = t.desc;
    list[0].info = t.info;
    list[0].values[0] = {"disabled", t.off};
    list[0].values[1] = {"host", t.host};
    list[0].values[2] = {"join", t.join};
    list[0].values[3] = {nullptr, nullptr};
    list[0].default_value = "disabled";
    list[1] = {};
    return list;
}

} // namespace Jadyx::Classic::Netplay
