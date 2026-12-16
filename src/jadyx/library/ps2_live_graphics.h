// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/engine_settings.h"
#include <array>
#include <optional>

namespace Jadyx {
// What the player changed in the pause menu, as the engine acknowledged it. Unconfirmed commands
// never reach this game's profile. Speeds belong to the session and are not kept.
struct Ps2LiveGraphicsChanges {
    struct Key { int id; std::string_view section, key; };
    static constexpr Key Keys[]{
        {1,"Audio","Volume"},{2,"Audio","FastVolume"},{3,"Audio","Mute"},
        {7,"Graphics","SyncToHostRefreshRate"},{8,"Graphics","UseVSyncForTiming"},
        {9,"Graphics","Widescreen"},{10,"Graphics","NoInterlace"},{11,"System","Cheats"},
        {17,"Graphics","Resolution"},{18,"Graphics","Aspect"},{19,"Graphics","Vsync"},
        {20,"Graphics","TextureFilter"},{21,"Graphics","PresentFilter"},{22,"Graphics","Deinterlace"},
        {23,"Graphics","Anisotropy"},{24,"Graphics","BlendAccuracy"},{25,"Graphics","TexturePreload"},
        {26,"Graphics","FXAA"},{27,"Graphics","IntegerScale"},{28,"Graphics","pcrtc_antiblur"},
        {29,"Graphics","SkipDuplicate"},{30,"Graphics","CAS"},{31,"Graphics","CASSharpness"},
        {33,"Graphics","ShowFPS"},{34,"Graphics","ShowSpeed"},{35,"Graphics","ShowVPS"},
        {36,"Graphics","ShowResolution"},{37,"Graphics","ShowCPU"},{38,"Graphics","ShowGPU"},
        {39,"Graphics","ShowIndicators"},{40,"Graphics","OsdShowFrameTimes"},
        {41,"Graphics","OsdShowVersion"},{42,"Graphics","OsdShowHardwareInfo"},{43,"Graphics","OsdShowInputs"}};
    static std::size_t Row(const Key& wanted){
        for(std::size_t k=0;k<Ps2Rows.size();++k)
            if(wanted.section==Ps2Rows[k].section&&wanted.key==Ps2Rows[k].key)return k;
        return Ps2Rows.size();
    }
    std::array<int,std::size(Keys)> values{};
    Ps2LiveGraphicsChanges(){values.fill(-1);}
    void Record(int encoded){
        if(encoded<0)return;
        for(std::size_t i=0;i<values.size();++i)
            if(Keys[i].id==encoded/256)values[i]=encoded%256;
    }
    bool Empty() const{
        return std::all_of(values.begin(),values.end(),[](int v){return v<0;});
    }
    void Clear(){values.fill(-1);}
    std::optional<std::string> Update(std::string_view original) const {
        std::string updated{original};
        for(std::size_t i=0;i<values.size();++i){
            int value=values[i];
            if(value<0)continue;
            if(Keys[i].id==18){
                constexpr int aspect[]{3,0,1,2,4,5};
                if(value>=6)return std::nullopt;
                value=aspect[value];
            }
            if(Keys[i].id==23){
                constexpr int levels[]{0,2,4,8,16};
                const auto it=std::find(std::begin(levels),std::end(levels),value);
                if(it==std::end(levels))return std::nullopt;
                value=static_cast<int>(it-std::begin(levels));
            }
            const auto k=Row(Keys[i]);
            if(k==Ps2Rows.size()||value<Ps2Rows[k].min||value>Ps2Rows[k].max)return std::nullopt;
            updated=UpdateGlobalPs2Scalar(updated,k,value);
        }
        return updated;
    }
};
}
