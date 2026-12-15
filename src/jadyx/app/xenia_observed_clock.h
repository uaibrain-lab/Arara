// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <chrono>
namespace Jadyx {
// Only consecutive active host observations count; never charge a stalled
// loop, background interval, boot or teardown. This is not a trophy gate.
class XeniaObservedClock {
public:
    using Clock=std::chrono::steady_clock;
    void Observe(Clock::time_point now,bool active) noexcept {
        if(seen_&&active_&&active&&now>last_){
            const auto delta=now-last_;
            const auto limit=std::chrono::duration_cast<Clock::duration>(std::chrono::hours(24*365));
            if(delta<=std::chrono::seconds(1)&&elapsed_<limit)
                elapsed_+=delta>limit-elapsed_?limit-elapsed_:delta;
        }
        seen_=true;active_=active;last_=now;
    }
    std::chrono::milliseconds Elapsed() const noexcept {
        return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed_);
    }
private:
    Clock::time_point last_{};
    Clock::duration elapsed_{};
    bool seen_=false,active_=false;
};
}
