// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>
#include "jadyx/library/ps2_graphics_settings.h"

namespace Jadyx {
// The native rows are ordered by DualShock position, not by Nintendo labels.
// Keep capture transactional: only a complete, released sequence reaches storage.
inline constexpr std::size_t Ps2BindingCount=24;
inline constexpr auto Ps2BindingRows(unsigned port) {
    std::array<std::size_t,Ps2BindingCount> out{};
    out.fill(Ps2Rows.size());
    std::size_t n=0;
    for(std::size_t i=0;i<Ps2Rows.size()&&n<out.size();++i)
        if(Ps2Rows[i].page==Ps2Page::Controls&&Ps2Rows[i].type==Ps2Value::Binding&&
           Ps2Rows[i].pad==port&&Ps2Rows[i].macro==0) out[n++]=i;
    return out;
}
static_assert([]{for(unsigned p=1;p<=8;++p)if(Ps2BindingRows(p).back()==Ps2Rows.size())return false;return true;}());
struct Ps2BindingWizard {
    using Clock=std::chrono::steady_clock;
    enum class Phase {Idle, Neutral, Capture, Release, Review, ReviewRelease, Complete, CancelRelease, Cancelled};
    Phase phase{Phase::Idle};
    unsigned port{1};
    std::size_t step{};
    std::array<int,Ps2BindingCount> inputs{};
    int candidate{-1}, review_action{-1};
    bool blink{true}, duplicate{}, ambiguous{};
    std::wstring device_id;
    Clock::time_point deadline{};
    bool Active() const {return phase!=Phase::Idle;}
    void Start(unsigned p,std::wstring id,Clock::time_point now) {
        *this={}; port=p;device_id=std::move(id);inputs.fill(-1);
        phase=p>=1&&p<=8?Phase::Neutral:Phase::Cancelled;deadline=now+std::chrono::seconds(30);
    }
    void Cancel(){if(Active())phase=Phase::CancelRelease;}
    struct PadInputs { std::wstring id; std::array<double,Ps2BindingCount> values{}; };
    // Started without a controller, it takes the one that presses first: controller 2 is mapped
    // with controller 2 in hand, whichever of them opened the assistant.
    bool UpdateAny(const std::vector<PadInputs>& pads,Clock::time_point now) {
        if(pads.empty()){phase=Phase::Cancelled;return true;}
        if(device_id.empty()&&phase==Phase::Capture)
            for(const auto& pad:pads)
                if(std::any_of(pad.values.begin(),pad.values.end(),[](double v){return v>.75;})){device_id=pad.id;break;}
        if(!device_id.empty()){
            const auto own=std::find_if(pads.begin(),pads.end(),[&](const PadInputs& pad){return pad.id==device_id;});
            if(own==pads.end()){phase=Phase::Cancelled;return true;}
            return Update(own->values,now);
        }
        // Nobody chosen yet: a stick at rest slightly off centre on one of them must not hold the others.
        std::array<double,Ps2BindingCount> all{};
        for(const auto& pad:pads)for(std::size_t i=0;i<all.size();++i)
            if(pad.values[i]>.5)all[i]=std::max(all[i],pad.values[i]);
        return Update(all,now);
    }
    bool Update(const std::array<double,Ps2BindingCount>& values,Clock::time_point now) {
        const auto old=phase;const auto prior_step=step;const bool prior_blink=blink, prior_duplicate=duplicate, prior_ambiguous=ambiguous;
        blink=(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()/350)%2==0;
        const bool neutral=std::none_of(values.begin(),values.end(),[](double v){return v>.25;});
        // View+Menu cancels, but either button alone remains mappable.
        if(values[10]>.75&&values[11]>.75)Cancel();
        if((phase==Phase::Neutral||phase==Phase::Capture||phase==Phase::Release)&&now>=deadline)Cancel();
        if(phase==Phase::CancelRelease&&neutral)phase=Phase::Cancelled;
        else if(phase==Phase::Neutral&&neutral)phase=Phase::Capture;
        else if(phase==Phase::Capture){
            int found=-1;
            for(std::size_t i=0;i<values.size();++i)if(values[i]>.75){
                if(found>=0){found=-2;break;}found=static_cast<int>(i);
            }
            if(found==-2){
                ambiguous=true;duplicate=false;candidate=-1;phase=Phase::Release;
            }else if(found>=0){
                ambiguous=false;
                if(std::find(inputs.begin(),inputs.begin()+step,found)!=inputs.begin()+step){
                    duplicate=true;candidate=-1;
                }else{duplicate=false;candidate=found;}
                phase=Phase::Release;
            }
        }else if(phase==Phase::Release&&!neutral){
            if(candidate>=0)for(std::size_t i=0;i<values.size();++i)
                if(static_cast<int>(i)!=candidate&&values[i]>.75){candidate=-1;ambiguous=true;break;}
        }else if(phase==Phase::Release&&neutral){
            if(candidate>=0){
                inputs[step++]=candidate;candidate=-1;
                if(step==inputs.size()){phase=Phase::Review;deadline=now+std::chrono::minutes(2);}
                else{phase=Phase::Capture;deadline=now+std::chrono::seconds(30);}
            }else phase=Phase::Capture;
        }
        else if(phase==Phase::Review){
            if(now>=deadline)Cancel();
            else {
                int found=-1;
                for(std::size_t i=0;i<values.size();++i)if(values[i]>.75){
                    if(found>=0){found=-2;break;}found=static_cast<int>(i);
                }
                if(found>=0||found==-2){
                    // Physical A confirms, B cancels, X repeats the last mapping.
                    // Invalid/chorded presses must be released before retrying.
                    review_action=found>=0&&found<=2?found:-1;
                    phase=Phase::ReviewRelease;
                }
            }
        }else if(phase==Phase::ReviewRelease){
            if(now>=deadline)Cancel();
            else if(!neutral){
                if(review_action>=0)for(std::size_t i=0;i<values.size();++i)
                    if(static_cast<int>(i)!=review_action&&values[i]>.75){review_action=-1;break;}
            }else{
                if(review_action==0)phase=Phase::Complete;
                else if(review_action==1)phase=Phase::Cancelled;
                else if(review_action==2){
                    inputs[--step]=-1;candidate=-1;duplicate=false;ambiguous=false;
                    phase=Phase::Capture;deadline=now+std::chrono::seconds(30);
                }else phase=Phase::Review;
                review_action=-1;
            }
        }
        return old!=phase||prior_step!=step||prior_blink!=blink||prior_duplicate!=duplicate||prior_ambiguous!=ambiguous;
    }
};
}
