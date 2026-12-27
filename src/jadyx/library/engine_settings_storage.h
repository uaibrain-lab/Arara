// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include "jadyx/library/gow3_preparation.h"
#include "jadyx/library/ps2_local_files.h"
#include "jadyx/library/engine_settings.h"

namespace Jadyx {
inline std::filesystem::path GlobalXeniaDisplayPath(){
    return Ps2LocalRoot()/L"xenia"/L"arara-display.cfg";
}
inline XeniaDisplaySettings ReadGlobalXeniaDisplay(){
    const auto path=GlobalXeniaDisplayPath();
    const auto bytes=ReadWholeFile(path);
    if(!bytes&&std::filesystem::exists(path))throw std::runtime_error("Xenia display settings unreadable");
    return ParseXeniaDisplay(bytes.value_or(""));
}
inline bool ChangeGlobalXeniaDisplay(XeniaDisplaySettings& result,std::size_t row,bool previous){
    if(row>=XeniaDisplayRows)return false;
    auto current=ReadGlobalXeniaDisplay();
    CycleXeniaDisplay(current,row,previous);
    if(!WriteFileAtomically(GlobalXeniaDisplayPath(),SerializeXeniaDisplay(current)))return false;
    result=current;return true;
}
inline std::filesystem::path GlobalGow3SettingsPath() {
    return Ps2LocalRoot() / L"gow3" / L"user" / L"graphics.cfg";
}
inline Gow3GraphicsSettings ReadGlobalGow3Settings(){
    const auto path=GlobalGow3SettingsPath();
    const auto bytes=ReadWholeFile(path);
    if(!bytes&&std::filesystem::exists(path))throw std::runtime_error("GoW3 settings unreadable");
    return ParseGow3Graphics(bytes.value_or(""));
}
inline bool ChangeGlobalGow3Setting(Gow3GraphicsSettings& result,std::size_t row,bool previous){
    if(row>=Gow3GraphicsKeys.size())return false;
    const auto path=GlobalGow3SettingsPath();
    const auto bytes=ReadWholeFile(path);
    if(!bytes&&std::filesystem::exists(path))return false;
    const auto current=ParseGow3Graphics(bytes.value_or(""));
    const auto count=row==0?Gow3Resolutions.size():2;
    const auto choice=(current.choices[row]+(previous?count-1:1))%count;
    const auto updated=UpdateGow3GraphicsChoice(bytes.value_or(""),row,choice);
    if(!WriteFileAtomically(path,updated))return false;
    if(row==Gow3PreloadRow&&choice)OfferGow3Preparation(path);
    result=ParseGow3Graphics(updated);return true;
}
// A classic console's files, in the app's classic folder (classic_settings.h, classic_controls.h): the
// same ones its game's menu reads and writes, so a change here is what the next game of it starts with.
inline std::filesystem::path ClassicSettingsRoot(){return Ps2LocalRoot()/L"classic";}
inline std::filesystem::path ClassicConsoleFile(std::size_t console,std::wstring_view extension){
    const auto& info=Classic::Systems.at(console);
    return ClassicSettingsRoot()/L"consoles"/std::filesystem::path{std::u8string{info.id.begin(),info.id.end()}+u8"."+std::filesystem::path{extension}.u8string()};
}
inline std::filesystem::path ClassicControlsFile(std::size_t console,bool wii){
    const auto& info=Classic::Systems.at(console);
    return ClassicSettingsRoot()/L"controls"/std::filesystem::path{std::u8string{info.id.begin(),info.id.end()}+(wii?u8"-wii":u8"")+u8".txt"};
}
/// Reads everything the console's page shows; `wii` picks the GameCube/Wii page's second map.
inline void ReadClassicConsole(EngineSettingsPage& e,std::size_t console,bool wii=false){
    if(console>=Classic::Systems.size())throw std::out_of_range("classic console");
    const auto& info=Classic::Systems[console];
    e.classic=console;e.classic_wii=wii&&info.system==Classic::System::GameCube;
    e.classic_options=Classic::ParseOptionInfo(ReadWholeFile(ClassicConsoleFile(console,L"options")).value_or(""));
    // A list an older game menu wrote can hold settings Arara no longer shows.
    std::erase_if(e.classic_options,[](const Classic::OptionInfo& o){return Classic::Guide::Hidden(o.key);});
    // And values the console cannot use, which an older list may still name.
    for(const auto& [key,hidden]:Classic::Guide::HiddenValues())
        for(auto& o:e.classic_options)
            if(o.key==key)std::erase_if(o.values,[&](const auto& v){return std::find(hidden.begin(),hidden.end(),v.first)!=hidden.end();});
    e.classic_chosen=Classic::ParseConsoleOptions(ReadWholeFile(ClassicConsoleFile(console,L"txt")).value_or(""));
    const auto base=ClassicDefaultButtons(e);
    const auto controls=ReadWholeFile(ClassicControlsFile(console,e.classic_wii));
    e.classic_buttons=controls?Classic::ParseButtons(*controls,base):base;
    e.classic_bios.clear();
    std::error_code ec;
    for(const auto& bios:info.bios)
        if(!bios.name.empty()&&std::filesystem::is_regular_file(ClassicSettingsRoot()/L"system"/std::filesystem::path{std::string{bios.name}},ec)){
            e.classic_bios=bios.name;break;
        }
}
inline bool WriteClassicConsoleText(std::size_t console,const std::string& text){
    const auto path=ClassicConsoleFile(console,L"txt");
    std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);
    return WriteFileAtomically(path,text);
}
/// One of the emulator's settings to its next or previous value, kept for every game of the console.
inline bool ChangeClassicOption(EngineSettingsPage& e,std::size_t option,bool previous){
    if(option>=e.classic_options.size())return false;
    const auto& def=e.classic_options[option];
    const auto path=ClassicConsoleFile(e.classic,L"txt");
    const auto bytes=ReadWholeFile(path);
    if(!bytes&&std::filesystem::exists(path))return false;
    const auto chosen=Classic::ParseConsoleOptions(bytes.value_or(""));
    const auto next=Classic::NextValue(def,Classic::CurrentValue(def,chosen),previous);
    const auto updated=Classic::SetConsoleOption(bytes.value_or(""),def.key,next,def.default_value);
    if(!WriteClassicConsoleText(e.classic,updated))return false;
    e.classic_chosen=Classic::ParseConsoleOptions(updated);return true;
}
inline bool RestoreClassicOptions(EngineSettingsPage& e){
    const auto path=ClassicConsoleFile(e.classic,L"txt");
    const auto bytes=ReadWholeFile(path);
    if(!bytes){e.classic_chosen.clear();return !std::filesystem::exists(path);}
    const auto updated=Classic::ClearConsoleOptions(*bytes);
    if(!WriteClassicConsoleText(e.classic,updated))return false;
    e.classic_chosen.clear();return true;
}
/// The Buttons page: one console button to the next or previous Xbox button, or every one back to default.
inline bool SaveClassicButtons(EngineSettingsPage& e,const Classic::ButtonMap& map){
    const auto path=ClassicControlsFile(e.classic,e.classic_wii);
    std::error_code ec;std::filesystem::create_directories(path.parent_path(),ec);
    if(!WriteFileAtomically(path,Classic::SerializeButtons(map)))return false;
    e.classic_buttons=map;return true;
}
inline bool ChangeClassicButton(EngineSettingsPage& e,std::size_t row,bool previous){
    if(row>=Classic::ButtonRowCount)return false;
    if(row==Classic::RewindRow&&(e.classic>=Classic::Systems.size()||!Classic::RewindSupported(Classic::Systems[e.classic].system)))return false;
    auto map=e.classic_buttons;
    Classic::Bound(map,row)=Classic::Cycle(Classic::Bound(map,row),previous?-1:1);
    return SaveClassicButtons(e,map);
}
inline bool ChangeGlobalPs2Setting(Ps2GraphicsSettings& result,EngineSettingsPane pane,std::size_t row,bool previous){
    const bool image_profile=IsPs2ImageProfileRow(pane,row);
    const auto index=EnginePs2MenuIndex(pane,row);
    if(!image_profile&&index>=Ps2Rows.size())return false;
    const auto path=Ps2GlobalSettingsPath();
    const auto bytes=ReadWholeFile(path);
    if(!bytes&&std::filesystem::exists(path))return false;
    auto current=ParsePs2Graphics(bytes.value_or(""));
    std::string updated;
    if(image_profile){
        updated=UpdatePs2ImageProfile(bytes.value_or(""),NextPs2ImageProfile(current,previous));
    }else if(Ps2Rows[index].type==Ps2Value::File){
        const auto candidates=Ps2LocalFiles(pane==EngineSettingsPane::Ps2System);
        if(candidates.empty()&&current.files[index].empty())return false;
        CyclePs2File(current,index,candidates,previous);
        updated=UpdateGlobalPs2File(bytes.value_or(""),index,current.files[index]);
    }else{
        CyclePs2GlobalChoice(current,index,previous);
        updated=UpdateGlobalPs2Scalar(bytes.value_or(""),index,current.values[index]);
    }
    if(!WriteFileAtomically(path,updated))return false;
    result=ApplyPs2InitialChoices(ParsePs2Graphics(updated));return true;
}
}
