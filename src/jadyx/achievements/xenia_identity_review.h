// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
namespace Jadyx::AchievementView {
struct XeniaIdentityReview {
    std::string profile,account;
    std::int64_t revision=0;
    std::uint64_t generation=0;
    bool detach=false;
    bool operator==(const XeniaIdentityReview&) const = default;
};
// Caller serializes access. Offers are process-local and originate only
// from a verified engine callback followed by successful guest release.
class XeniaIdentityOffers {
public:
    std::uint64_t Reset(){offer_.reset();return ++generation_;}
    void Publish(XeniaIdentityReview offer){
        if(offer.generation!=generation_||offer.detach||offer.profile.empty()||
           offer.account.size()!=16||offer.account=="0000000000000000")return;
        for(char c:offer.account)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return;
        offer_=std::move(offer);
    }
    std::optional<XeniaIdentityReview> Review(const std::string& profile,std::int64_t revision) const{
        if(!offer_||offer_->profile!=profile||offer_->revision!=revision)return {};
        return offer_;
    }
    bool Matches(const XeniaIdentityReview& review) const{
        return !review.detach&&offer_&&*offer_==review;
    }
private:
    std::uint64_t generation_=0;
    std::optional<XeniaIdentityReview> offer_;
};
}
