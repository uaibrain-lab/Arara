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
        total+=EngineSettingsCount(pane);
        for(std::size_t k=0;k<EngineSettingsCount(pane);++k){
            auto index=EnginePs2Index(pane,k);
            Check(index<Ps2Rows.size());
            Check(EnginePs2Index(pane,k)==index);
        }
    }
    Check(total==44);
    const std::string original="[Audio]\r\nVolume=90\r\n# comment\r\nCustom=keep\r\n[Graphics]\nResolution=2\n[Audio]\nVolume=70\n";
    auto index=EnginePs2Index(EngineSettingsPane::Ps2Audio,0);
    auto edited=UpdateGlobalPs2Scalar(original,index,100);
    Check(edited.find("Custom=keep\r\n")!=std::string::npos);
    Check(edited.find("# comment\r\n")!=std::string::npos);
    auto parsed=ParsePs2Graphics(edited);
    Check(parsed.values[index]==100);
    Check(parsed.values[EnginePs2Index(EngineSettingsPane::Ps2Graphics,0)]==2);
    Check(UpdateGlobalPs2Scalar(edited,index,999)==edited);
    auto game=Ps2GraphicsSettings{};
    game.values[index]=40;
    Check(MergePs2Settings(parsed,game).values[index]==40);
}
