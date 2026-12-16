// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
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
