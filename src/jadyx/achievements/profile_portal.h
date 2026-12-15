// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arara/achievements/transfer.hpp"
#include "jadyx/storage/network_portal.h"
#include <mutex>
#include <optional>
#include <limits>
namespace Jadyx::AchievementView {
// Coordinator owns this adapter and Store, both outlive the portal.
// Stop/join portal before game launch. Local UI reads Review() and invokes
// Approve(serial) only after explicit controller confirmation while idle.
class ProfilePortal {
public:
    explicit ProfilePortal(arara::achievements::Store& store):store_(store),transfer_(store){}
    struct AvatarReview {
        std::uint64_t serial{};
        std::string profile;
        arara::achievements::Image image;
    };
    std::optional<AvatarReview> ReviewAvatar() const {
        std::lock_guard lock{avatar_mutex_};return avatar_review_;
    }
    std::optional<AvatarReview> TryReviewAvatar() const {
        std::unique_lock lock{avatar_mutex_,std::try_to_lock};if(!lock.owns_lock())return {};return avatar_review_;
    }
    // Trusted local coordinator only, while idle, after showing exact preview
    // and target profile. Browser has no approval endpoint.
    bool ApproveAvatar(std::uint64_t serial){
        std::lock_guard lock{avatar_mutex_};
        if(!avatar_review_||avatar_review_->serial!=serial)return false;
        try{
            const auto active=store_.active_profile();
            if(!active||*active!=avatar_review_->profile){ClearAvatar("failed");return false;}
            auto key=store_.put_image(avatar_review_->image);
            store_.set_avatar(*active,key);
            ClearAvatar("complete");return true;
        }catch(...){ClearAvatar("failed");return false;}
    }
    bool RejectAvatar(std::uint64_t serial){
        std::lock_guard lock{avatar_mutex_};
        if(!avatar_review_||avatar_review_->serial!=serial)return false;
        ClearAvatar("idle");return true;
    }
    PortalProfiles View(){
        return {
            [this]{auto p=store_.active_profile();return p?transfer_.export_bytes(*p):std::string{};},
            [this](std::string_view owner,std::uint64_t n){std::lock_guard lock{avatar_mutex_};if(avatar_review_)return false;return transfer_.begin(std::string(owner),n);},
            [this](std::string_view owner,std::uint64_t offset,std::string_view bytes){return transfer_.append(owner,offset,bytes);},
            [this](std::string_view owner){return transfer_.cancel(owner);},
            [this]{
                auto s=transfer_.status();
                constexpr const char* phase[]{"idle","receiving","review","applying","complete","failed"};
                return PortalProfileStatus{phase[static_cast<unsigned>(s.phase)],s.error,s.received,s.total};
            },
            [this]{std::lock_guard lock{avatar_mutex_};transfer_.disconnect();ClearAvatar("idle");},
            [this](std::string_view owner,std::string_view bytes){return StageAvatar(owner,bytes);},
            [this](std::string_view owner){
                std::lock_guard lock{avatar_mutex_};
                if(avatar_review_&&avatar_owner_!=owner)return false;
                ClearAvatar("idle");return true;
            },
            [this]{std::lock_guard lock{avatar_mutex_};return avatar_phase_;}
        };
    }
    auto Review()const{return transfer_.status();}
    auto TryReview()const{return transfer_.try_status();}
    bool Reject(std::uint64_t serial){return transfer_.reject(serial);}
    auto Approve(std::uint64_t serial){return transfer_.approve(serial);}
private:
    bool StageAvatar(std::string_view owner,std::string_view bytes){
        std::lock_guard lock{avatar_mutex_};
        if(owner.empty()||bytes.size()!=256u*256u*4u||avatar_review_||
           avatar_serial_==std::numeric_limits<std::uint64_t>::max())return false;
        const auto phase=transfer_.status().phase;
        using arara::achievements::TransferPhase;
        if(phase==TransferPhase::receiving||phase==TransferPhase::review||phase==TransferPhase::applying)return false;
        const auto active=store_.active_profile();
        if(!active)return false;
        arara::achievements::Image image{256,256,{bytes.begin(),bytes.end()}};
        // Browser crop is RGB against an opaque neutral background.
        // Reject transparent or noncanonical uploads rather than trust MIME.
        for(std::size_t i=3;i<image.rgba.size();i+=4)if(image.rgba[i]!=255)return false;
        avatar_owner_=owner;
        avatar_review_=AvatarReview{++avatar_serial_,*active,std::move(image)};
        avatar_phase_="review";return true;
    }
    void ClearAvatar(const char* phase){
        avatar_review_.reset();avatar_owner_.clear();avatar_phase_=phase;
    }
    mutable std::mutex avatar_mutex_;
    std::optional<AvatarReview> avatar_review_;
    std::string avatar_owner_,avatar_phase_="idle";
    std::uint64_t avatar_serial_{};
    arara::achievements::Store& store_;
    arara::achievements::ProfileTransfer transfer_;
};
}
