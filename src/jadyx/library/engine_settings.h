// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/ps2_binding_wizard.h"
#include "jadyx/library/gow3_graphics_settings.h"
#include "jadyx/library/xenia_display_settings.h"
#include "jadyx/classic/classic_controls.h"
#include "jadyx/classic/classic_option_guide.h"
#include "jadyx/classic/classic_settings.h"
#include "jadyx/classic/classic_systems.h"
#include <map>

namespace Jadyx {
enum class EngineSettingsPane { Closed, List, Ps2, Xenia, Gow3, Ps2Graphics, Ps2Audio, Ps2Controls, Ps2System, Ps2Saves, Ps2ManageCards, Ps2ManageSaves, Ps2SaveActions, Ps2CopyDestination, Ps2ConfirmDelete, Switch, Classic, ClassicButtons, ClassicOptions, Controls };
struct Ps2ManagedSave {std::string id;std::wstring title;std::size_t bytes{};std::vector<std::uint32_t> icon;std::vector<std::uint8_t> icon_model,delete_model,copy_model;};
inline constexpr std::size_t Ps2SaveGridColumns=5,Ps2SaveGridRows=3;
struct Ps2SaveManagerResult {
    std::string error,revision,backup;
    std::vector<Ps2ManagedSave> saves;
    bool deleted{},copied{},copy_attempt{};
};
struct EngineSettingsPage {
    EngineSettingsPane pane{};
    std::size_t row{};
    bool loaded{};
    unsigned card_kind{};
    std::vector<std::string> card_files;
    std::size_t backup_card{};
    bool card_busy{};
    std::vector<std::string> manage_cards,copy_cards;
    std::string manage_card,card_revision,confirm_save;
    std::vector<Ps2ManagedSave> managed_saves;
    Ps2GraphicsSettings ps2;
    Ps2BindingWizard ps2_wizard;
    Gow3GraphicsSettings gow3;
    XeniaDisplaySettings xenia;
    /// A classic console's page (Classic::Systems index), as its files say (engine_settings_storage.h).
    std::size_t classic{};
    bool classic_wii{};                         ///< The Buttons page is the Wii's, not the GameCube's.
    std::vector<Classic::OptionInfo> classic_options;
    std::map<std::string,std::string> classic_chosen;
    Classic::ButtonMap classic_buttons{Classic::DefaultButtons()};
    std::string classic_bios;                   ///< The BIOS file found in the system folder, if any.
    std::size_t classic_section{};              ///< The group of settings ClassicOptions shows.
    /// The page came from Settings > Controls (ControlsRows), and goes back there, on this row.
    bool from_controls{};
    std::size_t controls_row{};
    /// The RetroAchievements row: the account signed in ("" none), a sign-in under way, and a sign-out
    /// asked once and waiting for a second A.
    std::string ra_user;
    bool ra_busy{}, ra_confirm_out{}, ra_hardcore{};
};
/// Settings > Controls: the setup assistant first (the empty library points here), then Switch's
/// controller page, PS2's and each classic console's buttons (the Wii's apart from the GameCube's).
/// Each opens the same page as under Emulators.
enum class ControlsRow { Switch, Ps2, Classic, Assistant };
struct ControlsRowAt { ControlsRow kind; std::size_t console{}; bool wii{}; };
inline constexpr std::size_t ControlsRowCount(){
    std::size_t count=3;
    for(const auto& info:Classic::Systems)count+=info.system==Classic::System::GameCube?2:1;
    return count;
}
inline std::vector<ControlsRowAt> ControlsRows(){
    std::vector<ControlsRowAt> rows{{ControlsRow::Assistant},{ControlsRow::Switch},{ControlsRow::Ps2}};
    for(std::size_t i=0;i<Classic::Systems.size();++i){
        rows.push_back({ControlsRow::Classic,i,false});
        if(Classic::Systems[i].system==Classic::System::GameCube)rows.push_back({ControlsRow::Classic,i,true});
    }
    return rows;
}
/// The Emulators list: Switch, PS2, Xbox 360 and God of War III, then each classic console, then the
/// player's RetroAchievements account for the classic consoles.
inline constexpr std::size_t EngineListFixedRows=4;
inline constexpr std::size_t EngineRetroAchievementsRow=EngineListFixedRows+Classic::Systems.size();
inline constexpr std::size_t EngineListRows=EngineRetroAchievementsRow+1;
/// A classic console's page, row by row: its buttons (the Wii's apart on the GameCube/Wii page), its
/// BIOS where it needs one, then the groups of the emulator's own settings (classic_option_guide.h:
/// Picture, Sound, Controls, System, Advanced) and "back to default".
enum class ClassicRow { Buttons, WiiButtons, Bios, ImportBios, Group, RestoreOptions, NoOptions };
struct ClassicRowAt { ClassicRow kind; std::size_t option{}; }; ///< `option`: the group's place in the sections.
inline std::vector<ClassicRowAt> ClassicRows(const EngineSettingsPage& e){
    std::vector<ClassicRowAt> rows;
    if(e.classic>=Classic::Systems.size())return rows;
    const auto& info=Classic::Systems[e.classic];
    rows.push_back({ClassicRow::Buttons});
    if(info.system==Classic::System::GameCube)rows.push_back({ClassicRow::WiiButtons});
    if(Classic::NeedsBios(info)){rows.push_back({ClassicRow::Bios});rows.push_back({ClassicRow::ImportBios});}
    const auto sections=Classic::Guide::Sections(e.classic_options);
    for(std::size_t i=0;i<sections.size();++i)rows.push_back({ClassicRow::Group,i});
    rows.push_back({e.classic_options.empty()?ClassicRow::NoOptions:ClassicRow::RestoreOptions});
    return rows;
}
/// The setting under the cursor on ClassicOptions, by its place in classic_options (none: their count).
inline std::size_t ClassicOptionAt(const EngineSettingsPage& e,std::size_t row){
    const auto sections=Classic::Guide::Sections(e.classic_options);
    if(e.classic_section>=sections.size()||row>=sections[e.classic_section].options.size())return e.classic_options.size();
    return sections[e.classic_section].options[row];
}
inline constexpr std::size_t ClassicButtonRows=Classic::ButtonRowCount+1; // faster, rewind and "back to default"
/// What the Buttons page starts with: the GameCube's buttons by their letters, any other by place.
inline Classic::ButtonMap ClassicDefaultButtons(const EngineSettingsPage& e){
    const auto system=e.classic<Classic::Systems.size()?Classic::Systems[e.classic].system:Classic::System::Snes;
    return Classic::DefaultButtons(system==Classic::System::GameCube&&!e.classic_wii,system);
}
struct EnginePs2Row { std::string_view section,key; std::wstring_view es; };
inline constexpr std::array EnginePs2Graphics{
    EnginePs2Row{"Graphics","Resolution",L"Resolución interna"},
    EnginePs2Row{"Graphics","Aspect",L"Relación de aspecto"},
    EnginePs2Row{"Graphics","Widescreen",L"Parches panorámicos"},
    EnginePs2Row{"Graphics","NoInterlace",L"Parches sin entrelazado"},
    EnginePs2Row{"Graphics","Vsync",L"VSync"},
    EnginePs2Row{"Graphics","TextureFilter",L"Filtrado de texturas"},
    EnginePs2Row{"Graphics","Anisotropy",L"Filtrado anisotrópico"},
    EnginePs2Row{"Graphics","IntegerScale",L"Escalado entero"},
    EnginePs2Row{"Graphics","FXAA",L"FXAA"},
    EnginePs2Row{"Graphics","PresentFilter",L"Filtrado de pantalla"},
    EnginePs2Row{"Graphics","Deinterlace",L"Desentrelazado"},
    EnginePs2Row{"Graphics","CAS",L"Nitidez adaptativa CAS"},
    EnginePs2Row{"Graphics","CASSharpness",L"Intensidad CAS"}
};
inline constexpr std::array EnginePs2Audio{
    EnginePs2Row{"Audio","Volume",L"Volumen normal"},
    EnginePs2Row{"Audio","FastVolume",L"Volumen en avance rápido"},
    EnginePs2Row{"Audio","Mute",L"Silenciar audio"},
    EnginePs2Row{"Audio","Buffer",L"Búfer de audio"},
    EnginePs2Row{"Audio","MinimalLatency",L"Latencia mínima"},
    EnginePs2Row{"Audio","OutputLatency",L"Latencia de salida"},
    EnginePs2Row{"Audio","Sync",L"Sincronización de audio"},
    EnginePs2Row{"Audio","Expansion",L"Expansión de audio"}
};
inline constexpr std::array EnginePs2Controls{
    EnginePs2Row{"Controls","ControllerType",L"Tipo de mando 1"},
    EnginePs2Row{"Controls","Deadzone",L"Zona muerta del mando 1"},
    EnginePs2Row{"Controls","VibrationLarge",L"Vibración fuerte del mando 1"},
    EnginePs2Row{"Controls","VibrationSmall",L"Vibración suave del mando 1"},
    EnginePs2Row{"Controls","P2_ControllerType",L"Tipo de mando 2"},
    EnginePs2Row{"Controls","P2_Deadzone",L"Zona muerta del mando 2"},
    EnginePs2Row{"Controls","P2_VibrationLarge",L"Vibración fuerte del mando 2"},
    EnginePs2Row{"Controls","P2_VibrationSmall",L"Vibración suave del mando 2"},
    EnginePs2Row{"Controls","Multitap1",L"Multitap puerto 1"},
    EnginePs2Row{"Controls","Multitap2",L"Multitap puerto 2"}
};
inline constexpr std::array EnginePs2System{
    EnginePs2Row{"System","BiosFile",L"BIOS"},
    EnginePs2Row{"System","FastBoot",L"Arranque rápido"},
    EnginePs2Row{"System","FastForwardBoot",L"Acelerar arranque"},
    EnginePs2Row{"System","GameFixes",L"Correcciones automáticas"},
    EnginePs2Row{"System","Patches",L"Activar parches"},
    EnginePs2Row{"System","Cheats",L"Activar trucos"},
    EnginePs2Row{"System","MTVU",L"VU1 multihilo"},
    EnginePs2Row{"System","FastCDVD",L"Acceso rápido al disco"}
};
inline constexpr std::array EnginePs2Saves{
    EnginePs2Row{"Saves","SaveOnShutdown",L"Guardar estado al salir"},
    EnginePs2Row{"Saves","ResumeOnBoot",L"Reanudar última sesión"},
    EnginePs2Row{"Saves","CompressionType",L"Compresión de estado"},
    EnginePs2Row{"Saves","CompressionLevel",L"Nivel de compresión"},
    EnginePs2Row{"Saves","Slot1",L"Memory card 1"},
    EnginePs2Row{"Saves","Card1File",L"Archivo de memory card 1"},
    EnginePs2Row{"Saves","Slot2",L"Memory card 2"},
    EnginePs2Row{"Saves","Card2File",L"Archivo de memory card 2"}
};
inline constexpr std::array Ps2Panes{EngineSettingsPane::Ps2Graphics,EngineSettingsPane::Ps2Audio,
    EngineSettingsPane::Ps2Controls,EngineSettingsPane::Ps2System,EngineSettingsPane::Ps2Saves};
constexpr std::span<const EnginePs2Row> EnginePs2Rows(EngineSettingsPane pane){
    switch(pane){
    case EngineSettingsPane::Ps2Graphics:return EnginePs2Graphics;
    case EngineSettingsPane::Ps2Audio:return EnginePs2Audio;
    case EngineSettingsPane::Ps2Controls:return EnginePs2Controls;
    case EngineSettingsPane::Ps2System:return EnginePs2System;
    case EngineSettingsPane::Ps2Saves:return EnginePs2Saves;
    default:return {};
    }
}
constexpr bool IsPs2Settings(EngineSettingsPane pane){return !EnginePs2Rows(pane).empty();}
constexpr std::size_t EnginePs2Index(EngineSettingsPane pane,std::size_t row){
    const auto rows=EnginePs2Rows(pane);
    if(row>=rows.size())return Ps2Rows.size();
    for(std::size_t i=0;i<Ps2Rows.size();++i)
        if(std::string_view{Ps2Rows[i].section}==rows[row].section &&
           std::string_view{Ps2Rows[i].key}==rows[row].key)return i;
    return Ps2Rows.size();
}
static_assert([]{for(auto pane:Ps2Panes)for(std::size_t i=0;i<EnginePs2Rows(pane).size();++i)
    if(EnginePs2Index(pane,i)==Ps2Rows.size())return false;return true;}());
// Replace only the selected key. Preserve unknown settings, file paths,
// comments and all other sections, even if the file has repeated sections.
inline std::string UpdateGlobalPs2Value(std::string_view text,std::size_t index,std::string_view value){
    if(index>=Ps2Rows.size())return std::string{text};
    const auto& def=Ps2Rows[index];
    if(std::string_view{def.key}.empty())return std::string{text};
    std::string result;
    std::string_view section;
    while(!text.empty()){
        const auto end=text.find('\n');
        auto line=text.substr(0,end), clean=line;
        if(clean.ends_with('\r'))clean.remove_suffix(1);
        if(clean.starts_with('[')&&clean.ends_with(']'))section=clean.substr(1,clean.size()-2);
        const auto eq=clean.find('=');
        if(section!=def.section||eq==std::string_view::npos||clean.substr(0,eq)!=def.key){
            result.append(line);
            if(end!=std::string_view::npos)result+='\n';
        }
        text=end==std::string_view::npos?std::string_view{}:text.substr(end+1);
    }
    if(!result.empty()&&result.back()!='\n')result+='\n';
    result+='[';result+=def.section;result+="]\n";result+=def.key;result+='=';
    result+=value;result+='\n';return result;
}
inline std::string UpdateGlobalPs2Scalar(std::string_view text,std::size_t index,int value){
    if(index>=Ps2Rows.size())return std::string{text};
    const auto& def=Ps2Rows[index];
    if(def.type==Ps2Value::File || (value!=-1 && (value<def.min||value>def.max)))return std::string{text};
    return UpdateGlobalPs2Value(text,index,std::to_string(value));
}
// What the mapping assistant recorded. Mapping a port also connects a controller to it.
inline std::string UpdatePs2PadBindings(std::string_view text,unsigned port,const std::array<int,Ps2BindingCount>& inputs){
    std::string updated{text};
    const auto rows=Ps2BindingRows(port);
    for(std::size_t i=0;i<rows.size();++i)updated=UpdateGlobalPs2Scalar(updated,rows[i],inputs[i]);
    for(std::size_t k=0;k<Ps2Rows.size();++k)
        if(Ps2Rows[k].type==Ps2Value::ControllerType&&Ps2Rows[k].pad==port)updated=UpdateGlobalPs2Scalar(updated,k,1);
    return updated;
}
inline std::string UpdateGlobalPs2File(std::string_view text,std::size_t index,std::string_view file){
    if(index>=Ps2Rows.size()||Ps2Rows[index].type!=Ps2Value::File||(!file.empty()&&!SafePs2Filename(file)))return std::string{text};
    return UpdateGlobalPs2Value(text,index,file);
}
inline std::string UpdatePs2ImageProfile(std::string_view text,unsigned profile){
    std::string updated{text};
    if(profile>=4)return updated;
    for(const auto& choice:Ps2ImageProfileChoices)
        updated=UpdateGlobalPs2Scalar(updated,Ps2ImageProfileIndex(choice.key),choice.values[profile]);
    return updated;
}
// The preset occupies the first row of Graphics; the regular definitions and
// their stable indices are unchanged for persistence and other callers.
constexpr bool IsPs2ImageProfileRow(EngineSettingsPane pane,std::size_t row){
    return pane==EngineSettingsPane::Ps2Graphics&&row==0;
}
constexpr std::size_t EnginePs2MenuIndex(EngineSettingsPane pane,std::size_t row){
    if(pane==EngineSettingsPane::Ps2Graphics){
        if(row==0)return Ps2Rows.size();
        --row;
    }
    return EnginePs2Index(pane,row);
}
constexpr bool HasPs2ImportRow(EngineSettingsPane p){return p==EngineSettingsPane::Ps2System||p==EngineSettingsPane::Ps2Saves;}
inline constexpr std::size_t Ps2CreateCardRow=EnginePs2Saves.size()+1;
inline constexpr std::size_t Ps2BackupCardRow=EnginePs2Saves.size()+2;
inline constexpr std::size_t Ps2ManageCardRow=Ps2BackupCardRow+1;
inline constexpr std::array<std::wstring_view,6> Ps2CardKindLabels{L"PS2 8 MB",L"PS2 16 MB",L"PS2 32 MB",L"PS2 64 MB",L"PS1 128 KB",L"Folder"};
inline constexpr std::size_t EngineSettingsCount(EngineSettingsPane p) {
    switch(p){case EngineSettingsPane::List:return EngineListRows;
    case EngineSettingsPane::ClassicButtons:return ClassicButtonRows;
    case EngineSettingsPane::Classic:
    case EngineSettingsPane::ClassicOptions:return 1; // The page's own count: EngineSettingsCount(page).
    case EngineSettingsPane::Switch:return 4;
    case EngineSettingsPane::Controls:return ControlsRowCount();
    case EngineSettingsPane::Xenia:return XeniaDisplayRows;
    case EngineSettingsPane::Ps2:return Ps2Panes.size();
    case EngineSettingsPane::Gow3:return Gow3GraphicsKeys.size();
    case EngineSettingsPane::Ps2Saves:return Ps2ManageCardRow+1;
    case EngineSettingsPane::Ps2ConfirmDelete:return 2;
    case EngineSettingsPane::Ps2SaveActions:return 3;
    case EngineSettingsPane::Ps2Controls:return EnginePs2Controls.size()+2;
    case EngineSettingsPane::Ps2Graphics:return EnginePs2Graphics.size()+1;
    default:return EnginePs2Rows(p).size()+(HasPs2ImportRow(p)?1:0);}
}
inline bool IsPs2ManagerPane(EngineSettingsPane p){return p==EngineSettingsPane::Ps2ManageCards||p==EngineSettingsPane::Ps2ManageSaves||p==EngineSettingsPane::Ps2SaveActions||p==EngineSettingsPane::Ps2CopyDestination||p==EngineSettingsPane::Ps2ConfirmDelete;}
inline std::size_t EngineSettingsCount(const EngineSettingsPage& e){
    if(e.pane==EngineSettingsPane::Ps2ManageCards)return std::max<std::size_t>(1,e.manage_cards.size());
    if(e.pane==EngineSettingsPane::Ps2CopyDestination)return std::max<std::size_t>(1,e.copy_cards.size());
    if(e.pane==EngineSettingsPane::Ps2ManageSaves)return std::max<std::size_t>(1,e.managed_saves.size());
    if(e.pane==EngineSettingsPane::Classic)return std::max<std::size_t>(1,ClassicRows(e).size());
    if(e.pane==EngineSettingsPane::ClassicOptions){
        const auto sections=Classic::Guide::Sections(e.classic_options);
        return std::max<std::size_t>(1,e.classic_section<sections.size()?sections[e.classic_section].options.size():0);
    }
    return EngineSettingsCount(e.pane);
}
}
