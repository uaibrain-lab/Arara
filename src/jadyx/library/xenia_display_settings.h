// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace Jadyx {
// Global Xenia preferences: the first four are applied live, the last four at the next launch.
// The file keeps one `key=value` per line; older files with only the first four keys stay valid.
struct XeniaDisplaySettings {
    unsigned effect{},sharpness{50};
    bool overscan{},dither{};
    unsigned fps{};          ///< 0 = Auto, 30 or 60.
    bool vsync{true},async_shaders{true};
    int anisotropy{-1};      ///< -1 = Auto, 0 = off, 1..5 = 2x..16x.
    bool has_launch_fields{};///< True when the file stated any next-launch value.
};
inline constexpr std::size_t XeniaDisplayRows=8;
inline constexpr std::size_t XeniaFirstLaunchRow=4;
inline constexpr std::array<std::string_view,XeniaDisplayRows> XeniaDisplayKeys{
    "effect","sharpness","overscan","dither","fps","vsync","async","aniso"};
inline XeniaDisplaySettings ParseXeniaDisplay(std::string_view text){
    XeniaDisplaySettings settings;
    while(!text.empty()){
        const auto end=text.find('\n');auto line=text.substr(0,end);
        text=end==std::string_view::npos?std::string_view{}:text.substr(end+1);
        if(line.ends_with('\r'))line.remove_suffix(1);
        const auto eq=line.find('=');
        if(eq==std::string_view::npos)continue;
        const auto key=line.substr(0,eq),val=line.substr(eq+1);
        int n{};
        const auto r=std::from_chars(val.data(),val.data()+val.size(),n);
        if(r.ec!=std::errc{}||r.ptr!=val.data()+val.size())continue;
        for(std::size_t i=0;i<XeniaDisplayRows;++i){
            if(key!=XeniaDisplayKeys[i])continue;
            switch(i){
            case 0:if(n>=0&&n<=2)settings.effect=static_cast<unsigned>(n);break;
            case 1:if(n>=0&&n<=100)settings.sharpness=static_cast<unsigned>(n);break;
            case 2:if(n==0||n==1)settings.overscan=n!=0;break;
            case 3:if(n==0||n==1)settings.dither=n!=0;break;
            case 4:if(n==0||n==30||n==60){settings.fps=static_cast<unsigned>(n);settings.has_launch_fields=true;}break;
            case 5:if(n==0||n==1){settings.vsync=n!=0;settings.has_launch_fields=true;}break;
            case 6:if(n==0||n==1){settings.async_shaders=n!=0;settings.has_launch_fields=true;}break;
            case 7:if(n>=-1&&n<=5){settings.anisotropy=n;settings.has_launch_fields=true;}break;
            }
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
    case 4:s.fps=previous?(s.fps==0?60:s.fps==30?0:30):(s.fps==0?30:s.fps==30?60:0);break;
    case 5:s.vsync=!s.vsync;break;
    case 6:s.async_shaders=!s.async_shaders;break;
    case 7:s.anisotropy=(s.anisotropy+1+(previous?6:1))%7-1;break;
    default:return;
    }
    if(row>=XeniaFirstLaunchRow)s.has_launch_fields=true;
}
inline std::string SerializeXeniaDisplay(const XeniaDisplaySettings& s){
    return "effect="+std::to_string(s.effect)+"\nsharpness="+std::to_string(s.sharpness)+
        "\noverscan="+std::to_string(s.overscan)+"\ndither="+std::to_string(s.dither)+
        "\nfps="+std::to_string(s.fps)+"\nvsync="+std::to_string(s.vsync)+
        "\nasync="+std::to_string(s.async_shaders)+"\naniso="+std::to_string(s.anisotropy)+"\n";
}
constexpr std::uint32_t XeniaDisplayFlags(const XeniaDisplaySettings& s,bool fps){
    return (s.overscan?1u:0u)|(s.dither?2u:0u)|(fps?4u:0u);
}
/// Engine boot flags: bit 0 = VSync, bit 1 = asynchronous shaders (default 3).
constexpr std::uint32_t XeniaBootFlags(const XeniaDisplaySettings& s){
    return (s.vsync?1u:0u)|(s.async_shaders?2u:0u);
}
}
