// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/library/engine_settings.h"
#include <stdexcept>
using namespace Jadyx;
void Check(bool ok){if(!ok)throw std::runtime_error("PS2 global setting");}
int main(){
    Check(EngineSettingsCount(EngineSettingsPane::Ps2)==5);
    std::size_t total=0;
    for(auto pane:Ps2Panes){
        Check(IsPs2Settings(pane));
        total+=EnginePs2Rows(pane).size();
        for(std::size_t k=0;k<EnginePs2Rows(pane).size();++k){
            auto index=EnginePs2Index(pane,k);
            Check(index<Ps2Rows.size());
            Check(EnginePs2Index(pane,k)==index);
        }
    }
    Check(total==47);
    Check(EngineSettingsCount(EngineSettingsPane::Ps2System)==EnginePs2Rows(EngineSettingsPane::Ps2System).size()+1);
    const std::string original="[Audio]\r\nVolume=90\r\n# comment\r\nCustom=keep\r\n[Graphics]\nResolution=2\n[Audio]\nVolume=70\n";
    auto index=EnginePs2Index(EngineSettingsPane::Ps2Audio,0);
    auto edited=UpdateGlobalPs2Scalar(original,index,100);
    Check(edited.find("Custom=keep\r\n")!=std::string::npos);
    Check(edited.find("# comment\r\n")!=std::string::npos);
    auto parsed=ParsePs2Graphics(edited);
    Check(parsed.values[index]==100);
    Check(parsed.values[EnginePs2Index(EngineSettingsPane::Ps2Graphics,0)]==2);
    Check(UpdateGlobalPs2Scalar(edited,index,999)==edited);
    auto bios=EnginePs2Index(EngineSettingsPane::Ps2System,0);
    Check(Ps2Rows[bios].type==Ps2Value::File);
    auto with_bios=UpdateGlobalPs2File(edited,bios,"my-bios.bin");
    Check(ParsePs2Graphics(with_bios).files[bios]=="my-bios.bin");
    Check(UpdateGlobalPs2File(with_bios,bios,"../bad.bin")==with_bios);
    Check(ParsePs2Graphics(UpdateGlobalPs2File(with_bios,bios,"")).files[bios].empty());
    Check(ParsePs2Graphics(with_bios).values[index]==100);
    auto game=Ps2GraphicsSettings{};
    game.values[index]=40;
    Check(MergePs2Settings(parsed,game).values[index]==40);
}
