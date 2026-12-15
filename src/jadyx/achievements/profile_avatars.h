// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arara/achievements/store.hpp"
#include <array>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <algorithm>

namespace Jadyx::AchievementView {
// Original vector-like artwork. The same shapes drive the TV preview and
// the stored RGBA image, so every preset also works in profile backups.
struct AvatarShape { float x,y,w,h,r; unsigned rgb; };
struct AvatarPreset {
    std::wstring_view pt,en,es;
    unsigned background;
    std::array<AvatarShape, 12> shapes;
};
inline constexpr std::array<AvatarPreset,8> AvatarPresets{{
    {L"Arara",L"Macaw",L"Guacamayo",0x123e48,{{
        {18,23,65,66,32,0x28a7c4},{23,30,45,58,22,0xf2bd53},
        {44,15,39,41,19,0xe84f57},{59,24,20,24,10,0xf5e6cc},
        {68,33,22,19,9,0x18242e},{62,28,6,6,3,0x141c24},
        {17,52,23,43,11,0x175e9d},{29,64,15,30,7,0x347dc7}}}},
    {L"Raposa",L"Fox",L"Zorro",0x41304b,{{
        {20,12,24,45,10,0xe27a45},{56,12,24,45,10,0xe27a45},
        {26,20,12,23,6,0x703d48},{62,20,12,23,6,0x703d48},
        {16,31,68,56,28,0xe27a45},{23,51,54,35,17,0xffe4bf},
        {32,46,7,8,3,0x282331},{61,46,7,8,3,0x282331},
        {44,63,12,8,4,0x282331}}}},
    {L"Coruja",L"Owl",L"Búho",0x253b5b,{{
        {22,19,56,70,27,0xb08a65},{22,15,18,25,8,0xb08a65},{60,15,18,25,8,0xb08a65},
        {25,29,25,28,12,0xf3e8d6},{50,29,25,28,12,0xf3e8d6},
        {32,37,10,12,5,0x25313d},{58,37,10,12,5,0x25313d},
        {44,52,12,13,5,0xf6b854},{35,67,30,15,7,0xd1aa82}}}},
    {L"Gato",L"Cat",L"Gato",0x3b5360,{{
        {20,13,25,42,9,0xd6c4e5},{55,13,25,42,9,0xd6c4e5},
        {27,21,11,25,5,0xbe85ae},{62,21,11,25,5,0xbe85ae},
        {16,32,68,54,27,0xd6c4e5},{30,45,9,12,4,0x324151},
        {61,45,9,12,4,0x324151},{44,60,12,8,4,0xbe85ae},
        {20,65,17,3,1,0x8f789f},{63,65,17,3,1,0x8f789f}}}},
    {L"Astronauta",L"Astronaut",L"Astronauta",0x172d49,{{
        {12,16,6,6,3,0xd9e4fa},{80,22,5,5,2,0xd9e4fa},{76,72,8,8,4,0xd9e4fa},
        {22,20,56,62,28,0xf1f0e8},{28,32,44,32,16,0x23425e},
        {34,36,22,7,3,0x73b7df},{37,68,26,6,3,0xb8c5d4},
        {18,79,64,21,10,0xcbd5e4},{45,84,10,9,4,0xe97c68}}}},
    {L"Montanha",L"Mountain",L"Montaña",0x233d49,{{
        {64,14,20,20,10,0xf5c56c},{7,47,40,56,16,0x426f77},
        {29,27,44,76,20,0x6a94a0},{58,50,35,53,16,0x426f77},
        {35,32,31,17,8,0xdbe5e2},{0,80,100,20,0,0x244c52},
        {13,86,52,5,2,0x578b87}}}},
    {L"Robô",L"Robot",L"Robot",0x30405a,{{
        {46,10,8,18,4,0x9ac7e4},{43,8,14,14,7,0xf4c572},
        {16,34,12,32,6,0x95b8c8},{72,34,12,32,6,0x95b8c8},
        {23,23,54,58,15,0xc7d9e3},{29,34,42,25,10,0x233c56},
        {36,41,9,10,4,0x6ce2d5},{55,41,9,10,4,0x6ce2d5},
        {38,66,24,5,2,0x7e9aac}}}},
    {L"Lua",L"Moon",L"Luna",0x282943,{{
        {11,15,5,5,2,0xd7dbff},{79,13,5,5,2,0xd7dbff},{77,70,5,5,2,0xd7dbff},
        {21,23,59,59,29,0xf0d99f},{44,12,47,47,23,0x282943},
        {11,75,28,9,4,0x655b86},{63,83,25,7,3,0x655b86}}}}
}};
inline arara::achievements::Image MakePresetAvatar(std::size_t index) {
    if(index>=AvatarPresets.size())throw std::out_of_range("avatar preset");
    constexpr int N=256;
    arara::achievements::Image image{N,N,std::vector<std::uint8_t>(N*N*4)};
    const auto& preset=AvatarPresets[index];
    for(int y=0;y<N;++y)for(int x=0;x<N;++x){
        // Four subpixel samples keep rounded silhouettes smooth on a TV.
        unsigned sum[3]{};
        for(int sy=0;sy<2;++sy)for(int sx=0;sx<2;++sx){
            const float px=(x+(sx+.5f)*.5f)*100/N,py=(y+(sy+.5f)*.5f)*100/N;
            unsigned rgb=preset.background;
            for(const auto& s:preset.shapes){
                if(s.w<=0||s.h<=0)continue;
                const float r=std::min({s.r,s.w*.5f,s.h*.5f});
                const float dx=std::abs(px-s.x-s.w*.5f)-(s.w*.5f-r);
                const float dy=std::abs(py-s.y-s.h*.5f)-(s.h*.5f-r);
                const float ax=std::max(dx,0.f),ay=std::max(dy,0.f);
                if(std::sqrt(ax*ax+ay*ay)+std::min(std::max(dx,dy),0.f)<=r)rgb=s.rgb;
            }
            sum[0]+=(rgb>>16)&255;sum[1]+=(rgb>>8)&255;sum[2]+=rgb&255;
        }
        const auto off=static_cast<std::size_t>((y*N+x)*4);
        for(int c=0;c<3;++c)image.rgba[off+c]=static_cast<std::uint8_t>((sum[c]+2)/4);
        image.rgba[off+3]=255;
    }
    return image;
}
// Invoke on the serial host worker after controller confirmation, never in Draw.
inline std::string SelectPresetAvatar(arara::achievements::Store& store,
                                      const std::string& profile,std::size_t index){
    auto key=store.put_image(MakePresetAvatar(index));
    store.set_avatar(profile,key);
    return key;
}
} // namespace Jadyx::AchievementView
