// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arara/achievements/transfer.hpp"
#include "jadyx/storage/network_portal.h"
namespace Jadyx::AchievementView {
// Coordinator owns this adapter and Store, both outlive the portal.
// Stop/join portal before game launch. Local UI reads Review() and invokes
// Approve(serial) only after explicit controller confirmation while idle.
class ProfilePortal {
public:
    explicit ProfilePortal(arara::achievements::Store& store):store_(store),transfer_(store){}
    PortalProfiles View(){
        return {
            [this]{auto p=store_.active_profile();return p?transfer_.export_bytes(*p):std::string{};},
            [this](std::string_view owner,std::uint64_t n){return transfer_.begin(std::string(owner),n);},
            [this](std::string_view owner,std::uint64_t offset,std::string_view bytes){return transfer_.append(owner,offset,bytes);},
            [this](std::string_view owner){return transfer_.cancel(owner);},
            [this]{
                auto s=transfer_.status();
                constexpr const char* phase[]{"idle","receiving","review","applying","complete","failed"};
                return PortalProfileStatus{phase[static_cast<unsigned>(s.phase)],s.error,s.received,s.total};
            },
            [this]{transfer_.disconnect();}
        };
    }
    auto Review()const{return transfer_.status();}
    auto Approve(std::uint64_t serial){return transfer_.approve(serial);}
private:
    arara::achievements::Store& store_;
    arara::achievements::ProfileTransfer transfer_;
};
}
