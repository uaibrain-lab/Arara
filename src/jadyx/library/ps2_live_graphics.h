// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/library/engine_settings.h"
#include <array>
#include <optional>

namespace Jadyx {
// Store acknowledged changes only. Unconfirmed commands and other banks
// never modify this game's graphics profile.
struct Ps2LiveGraphicsChanges {
    std::array<int,15> values{};
    Ps2LiveGraphicsChanges(){values.fill(-1);}
    void Record(int encoded){
        if(encoded<0)return;
        const int id=encoded/256;
        if(id>=17&&id<=31)values[static_cast<std::size_t>(id-17)]=encoded%256;
    }
    bool Empty() const{
        return std::all_of(values.begin(),values.end(),[](int v){return v<0;});
    }
    void Clear(){values.fill(-1);}
    std::optional<std::string> Update(std::string_view original) const {
        constexpr std::array<std::string_view,15> keys{
            "Resolution","Aspect","Vsync","TextureFilter","PresentFilter","Deinterlace",
            "Anisotropy","BlendAccuracy","TexturePreload","FXAA","IntegerScale",
            "pcrtc_antiblur","SkipDuplicate","CAS","CASSharpness"};
        std::string updated{original};
        for(std::size_t i=0;i<keys.size();++i){
            int value=values[i];
            if(value<0)continue;
            if(i==1){
                constexpr int aspect[]{3,0,1,2,4,5};
                if(value>=6)return std::nullopt;
                value=aspect[value];
            }
            if(i==6){
                constexpr int levels[]{0,2,4,8,16};
                const auto it=std::find(std::begin(levels),std::end(levels),value);
                if(it==std::end(levels))return std::nullopt;
                value=static_cast<int>(it-std::begin(levels));
            }
            const auto k=Ps2ImageProfileIndex(keys[i]);
            if(k==Ps2Rows.size()||value<Ps2Rows[k].min||value>Ps2Rows[k].max)return std::nullopt;
            updated=UpdateGlobalPs2Scalar(updated,k,value);
        }
        return updated;
    }
};
}
