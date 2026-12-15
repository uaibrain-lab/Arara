// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace Jadyx {
struct XeniaDisplaySettings {
    unsigned effect{},sharpness{50};
    bool overscan{},dither{};
};
inline constexpr std::size_t XeniaDisplayRows=4;
inline constexpr std::array<std::string_view,XeniaDisplayRows> XeniaDisplayKeys{
    "effect","sharpness","overscan","dither"};
inline constexpr std::array<unsigned,XeniaDisplayRows> XeniaDisplayMax{2,100,1,1};
inline XeniaDisplaySettings ParseXeniaDisplay(std::string_view text){
    XeniaDisplaySettings settings;
    while(!text.empty()){
        const auto end=text.find('\n');auto line=text.substr(0,end);
        text=end==std::string_view::npos?std::string_view{}:text.substr(end+1);
        if(line.ends_with('\r'))line.remove_suffix(1);
        const auto eq=line.find('=');
        if(eq==std::string_view::npos)continue;
        const auto key=line.substr(0,eq),val=line.substr(eq+1);
        unsigned n{};
        const auto r=std::from_chars(val.data(),val.data()+val.size(),n);
        if(r.ec!=std::errc{}||r.ptr!=val.data()+val.size())continue;
        for(std::size_t i=0;i<XeniaDisplayRows;++i){
            if(key!=XeniaDisplayKeys[i]||n>XeniaDisplayMax[i])continue;
            switch(i){case 0:settings.effect=n;break;case 1:settings.sharpness=n;break;
                case 2:settings.overscan=n!=0;break;case 3:settings.dither=n!=0;break;}
        }
    }
    return settings;
}
inline void CycleXeniaDisplay(XeniaDisplaySettings& s,std::size_t row,bool previous){
    switch(row){
    case 0:s.effect=(s.effect+(previous?2:1))%3;break;
    case 1:s.sharpness=previous?(s.sharpness==0?100:s.sharpness<5?0:s.sharpness-5):
        (s.sharpness>=100?0:s.sharpness>95?100:s.sharpness+5);break;
    case 2:s.overscan=!s.overscan;break;
    case 3:s.dither=!s.dither;break;
    }
}
inline std::string SerializeXeniaDisplay(const XeniaDisplaySettings& s){
    return "effect="+std::to_string(s.effect)+"\nsharpness="+std::to_string(s.sharpness)+
        "\noverscan="+std::to_string(s.overscan)+"\ndither="+std::to_string(s.dither)+"\n";
}
constexpr std::uint32_t XeniaDisplayFlags(const XeniaDisplaySettings& s,bool fps){
    return (s.overscan?1u:0u)|(s.dither?2u:0u)|(fps?4u:0u);
}
}
