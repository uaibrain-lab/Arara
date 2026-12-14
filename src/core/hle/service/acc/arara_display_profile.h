// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string_view>
#include <vector>
#include "core/hle/service/acc/profile_manager.h"
namespace Service::Account {
// Immutable session display identity shared by both account managers.
struct AraraDisplayProfile {
    Common::UUID uuid{};
    ProfileUsername username{};
    std::vector<u8> jpeg;
};
inline std::mutex arara_display_mutex;
inline std::shared_ptr<const AraraDisplayProfile> arara_display;
inline std::shared_ptr<const AraraDisplayProfile> AraraActiveDisplay(){
    std::lock_guard lock{arara_display_mutex};return arara_display;
}
inline bool AraraAccountSaveAllowed(const u128& user){
    const auto active=AraraActiveDisplay();
    if(!active)return true;
    // Same byte order as SaveDataFactory::GetFutureSaveDataPath.
    Common::UUID uuid{};
    for(std::size_t i=0;i<sizeof(uuid.uuid);++i)
        uuid.uuid[i]=reinterpret_cast<const u8*>(user.data())[i];
    return uuid==active->uuid;
}
inline std::shared_ptr<const AraraDisplayProfile> AraraDisplayFor(Common::UUID uuid){
    std::lock_guard lock{arara_display_mutex};
    if(arara_display&&arara_display->uuid==uuid)return arara_display;
    return {};
}
class AraraDisplayScope {
public:
    explicit AraraDisplayScope(AraraDisplayProfile profile){
        if(profile.uuid.IsInvalid()||profile.username[0]==0||profile.jpeg.size()>0x20000)
            throw std::invalid_argument("invalid Arara identity");
        auto value=std::make_shared<const AraraDisplayProfile>(std::move(profile));
        std::lock_guard lock{arara_display_mutex};
        if(arara_display)throw std::logic_error("guest identity already pinned");
        arara_display=std::move(value);
    }
    AraraDisplayScope(const AraraDisplayScope&)=delete;
    AraraDisplayScope& operator=(const AraraDisplayScope&)=delete;
    ~AraraDisplayScope(){std::lock_guard lock{arara_display_mutex};arara_display.reset();}
};
inline ProfileUsername AraraAccountName(std::string_view name){
    ProfileUsername out{};std::size_t written=0;
    for(std::size_t i=0;i<name.size();){
        auto c=static_cast<unsigned char>(name[i]);unsigned n=0,cp=0;
        if(c<0x80){n=1;cp=c;}
        else if(c>=0xc2&&c<=0xdf){n=2;cp=c&31;}
        else if(c>=0xe0&&c<=0xef){n=3;cp=c&15;}
        else if(c>=0xf0&&c<=0xf4){n=4;cp=c&7;}
        else throw std::invalid_argument("invalid profile UTF-8");
        if(i+n>name.size())throw std::invalid_argument("truncated profile UTF-8");
        for(unsigned j=1;j<n;++j){
            auto b=static_cast<unsigned char>(name[i+j]);
            if((b&0xc0)!=0x80)throw std::invalid_argument("invalid profile UTF-8");
            cp=(cp<<6)|(b&63);
        }
        if((n==2&&cp<0x80)||(n==3&&cp<0x800)||(n==4&&cp<0x10000)||
           cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||cp<32||cp==127)
            throw std::invalid_argument("invalid profile character");
        if(written+n<out.size()&&written==i)
            for(unsigned j=0;j<n;++j)out[written++]=static_cast<u8>(name[i+j]);
        i+=n;
    }
    if(!written)throw std::invalid_argument("empty profile name");
    return out;
}
std::vector<u8> EncodeAraraAvatar(int width,int height,const std::vector<u8>& rgba);
}
