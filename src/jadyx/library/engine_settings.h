// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/ps2_graphics_settings.h"
#include "jadyx/library/gow3_graphics_settings.h"
#include "jadyx/library/xenia_display_settings.h"

namespace Jadyx {
enum class EngineSettingsPane { Closed, List, Ps2, Xenia, Gow3 };
struct EngineSettingsPage {
    EngineSettingsPane pane{};
    std::size_t row{};
    bool loaded{};
    Ps2GraphicsSettings ps2;
    Gow3GraphicsSettings gow3;
    XeniaDisplaySettings xenia;
};
struct EnginePs2Row { std::string_view key; std::wstring_view es; };
inline constexpr std::array EnginePs2Rows{
    EnginePs2Row{"Resolution",L"Resolución interna"},
    EnginePs2Row{"Aspect",L"Relación de aspecto"},
    EnginePs2Row{"Widescreen",L"Parches panorámicos"},
    EnginePs2Row{"NoInterlace",L"Parches sin entrelazado"},
    EnginePs2Row{"Vsync",L"VSync"},
    EnginePs2Row{"TextureFilter",L"Filtrado de texturas"},
    EnginePs2Row{"Anisotropy",L"Filtrado anisotrópico"},
    EnginePs2Row{"IntegerScale",L"Escalado entero"},
    EnginePs2Row{"FXAA",L"FXAA"}
};
constexpr std::size_t EnginePs2Index(std::size_t row) {
    if(row>=EnginePs2Rows.size())return Ps2Rows.size();
    for(std::size_t i=0;i<Ps2Rows.size();++i)
        if(Ps2Rows[i].page==Ps2Page::Graphics &&
           std::string_view{Ps2Rows[i].section}=="Graphics" &&
           std::string_view{Ps2Rows[i].key}==EnginePs2Rows[row].key)return i;
    return Ps2Rows.size();
}
static_assert([]{for(std::size_t i=0;i<EnginePs2Rows.size();++i)
    if(EnginePs2Index(i)==Ps2Rows.size())return false;return true;}());
inline constexpr std::size_t EngineSettingsCount(EngineSettingsPane p) {
    switch(p){case EngineSettingsPane::List:return 4;
    case EngineSettingsPane::Xenia:return XeniaDisplayRows;
    case EngineSettingsPane::Ps2:return EnginePs2Rows.size();
    case EngineSettingsPane::Gow3:return Gow3GraphicsKeys.size();
    default:return 0;}
}
}
