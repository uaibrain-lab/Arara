// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace Service::Account {
// Account ABI has a 32-byte field. Preserve whole UTF-8 code points,
// reserve a terminating zero, reject control characters and malformed input.
inline std::array<std::uint8_t,32> PresentationName(std::string_view input){
    std::array<std::uint8_t,32> out{};
    std::size_t i=0,w=0;
    while(i<input.size()){
        const auto first=static_cast<unsigned char>(input[i]);
        unsigned count=0;std::uint32_t cp=0;
        if(first<0x80){count=1;cp=first;}
        else if(first>=0xc2&&first<=0xdf){count=2;cp=first&0x1f;}
        else if(first>=0xe0&&first<=0xef){count=3;cp=first&0xf;}
        else if(first>=0xf0&&first<=0xf4){count=4;cp=first&7;}
        else break;
        if(i+count>input.size())break;
        bool valid=true;
        for(unsigned j=1;j<count;++j){
            const auto ch=static_cast<unsigned char>(input[i+j]);
            if((ch&0xc0)!=0x80){valid=false;break;}
            cp=(cp<<6)|(ch&0x3f);
        }
        if(!valid||(count==2&&cp<0x80)||(count==3&&cp<0x800)||
           (count==4&&cp<0x10000)||(cp>=0xd800&&cp<=0xdfff)||cp>0x10ffff)break;
        if(cp>=32&&!(cp>=127&&cp<=159)){
            if(w+count>=out.size())break;
            for(unsigned j=0;j<count;++j)out[w++]=static_cast<unsigned char>(input[i+j]);
        }
        i+=count;
    }
    return out;
}
}
