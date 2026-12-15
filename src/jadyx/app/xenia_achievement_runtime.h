// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <chrono>
#include "xenia_observed_clock.h"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
namespace Jadyx {
// Independent of the optional SQLite core and the UWP engine headers.
class XeniaAchievementWorker {
public:
    using Admission = int (*)(void*,std::uint64_t,std::uint32_t);
    using Sink = int (*)(void*,std::uint32_t,std::uint64_t,std::uint32_t,
        std::uint32_t,std::uint32_t,std::uint32_t,const char*,const char*,
        const char*,const std::uint8_t*,std::uint32_t);
    struct Operations {
        std::function<bool(std::uint64_t,std::uint32_t)> begin;
        std::function<bool()> begin_time;
        std::function<void()> checkpoint,finish;
        std::function<void(std::chrono::milliseconds)> observe;
        Sink sink=nullptr;
        std::shared_ptr<void> context;
    };
    explicit XeniaAchievementWorker(Operations ops):ops_(std::move(ops)){}
    ~XeniaAchievementWorker(){Fault();Join();}
    XeniaAchievementWorker(const XeniaAchievementWorker&)=delete;
    static int Admit(void* ctx,std::uint64_t xuid,std::uint32_t title) noexcept {
        if(!ctx||!title)return 0;
        try{return static_cast<XeniaAchievementWorker*>(ctx)->Start(xuid,title)?1:0;}
        catch(...){return 0;}
    }
    static int Receive(void* ctx,std::uint32_t kind,std::uint64_t xuid,
        std::uint32_t title,std::uint32_t id,std::uint32_t points,std::uint32_t secret,
        const char* game,const char* label,const char* description,
        const std::uint8_t* icon,std::uint32_t size) noexcept {
        if(!ctx)return 0;
        auto& self=*static_cast<XeniaAchievementWorker*>(ctx);
        try{
            if(!self.admitted_.load()||!self.ops_.sink)return 0;
            return self.ops_.sink(self.ops_.context.get(),kind,xuid,title,id,points,secret,
                                  game,label,description,icon,size);
        }catch(...){return 0;}
    }
    void Observe(bool guest_running,bool count_time) {
        std::lock_guard lock(mutex_);
        if(stopping_)return;
        clock_.Observe(XeniaObservedClock::Clock::now(),guest_running&&count_time);
        if(guest_running&&!running_){running_=true;cv_.notify_one();}
    }
    void Running(){Observe(true,true);}
    void Released(){Stop(true);}
    void Fault(){Stop(false);}
    bool Finished() const noexcept{return finished_.load();}
    void Join(){if(thread_.joinable())thread_.join();}
private:
    bool Start(std::uint64_t xuid,std::uint32_t title){
        std::promise<bool> result;auto ready=result.get_future();
        {
            std::lock_guard lock(mutex_);
            if(started_||stopping_)return false;
            started_=true;
            try{thread_=std::thread([this,xuid,title,result=std::move(result)]() mutable {
                bool accepted=false;
                try{accepted=ops_.begin&&ops_.begin(xuid,title)&&xuid!=0;}catch(...){}
                admitted_.store(accepted);
                result.set_value(accepted);
                std::unique_lock lock(mutex_);
                if(!accepted){
                    // Time-only fallback is separate from trophy admission and
                    // starts only after the host observes a running guest.
                    if(!ops_.begin_time){finished_.store(true);return;}
                    cv_.wait(lock,[&]{return stopping_||running_;});
                    if(stopping_&&(!running_||!released_)){finished_.store(true);return;}
                    lock.unlock();
                    bool tracking=false;
                    try{tracking=ops_.begin_time();}catch(...){}
                    lock.lock();
                    if(!tracking){finished_.store(true);return;}
                }
                for(;;){
                    cv_.wait(lock,[&]{return stopping_||running_;});
                    if(stopping_)break;
                    if(cv_.wait_for(lock,std::chrono::seconds(1),[&]{return stopping_;}))break;
                    const auto elapsed=clock_.Elapsed();
                    lock.unlock();
                    try{if(ops_.observe)ops_.observe(elapsed);if(ops_.checkpoint)ops_.checkpoint();}catch(...){}
                    lock.lock();
                }
                const bool release=released_;
                const auto elapsed=clock_.Elapsed();
                lock.unlock();
                // Only a proven release permits ending a native session.
                if(release){
                    admitted_.store(false);
                    for(int attempt=0;attempt<3;++attempt){
                        try{if(ops_.observe)ops_.observe(elapsed);if(ops_.finish)ops_.finish();finished_.store(true);break;}
                        catch(...){}
                    }
                }
            });}catch(...){finished_.store(true);throw;}
        }
        return ready.get();
    }
    void Stop(bool released){
        std::lock_guard lock(mutex_);
        if(stopping_)return;
        stopping_=true;released_=released;admitted_.store(false);
        if(!started_)finished_.store(true);
        cv_.notify_one();
    }
    Operations ops_;
    XeniaObservedClock clock_;
    std::mutex mutex_;std::condition_variable cv_;std::thread thread_;
    bool started_=false,running_=false,stopping_=false,released_=false;
    std::atomic<bool> admitted_{false},finished_{false};
};
using XeniaAchievementProvider=std::function<std::shared_ptr<XeniaAchievementWorker>()>;
inline std::mutex xenia_achievement_provider_mutex;
inline XeniaAchievementProvider xenia_achievement_provider;
inline void RegisterXeniaAchievementProvider(XeniaAchievementProvider provider){
    std::lock_guard lock(xenia_achievement_provider_mutex);
    xenia_achievement_provider=std::move(provider);
}
inline std::shared_ptr<XeniaAchievementWorker> AcquireXeniaAchievementWorker(){
    XeniaAchievementProvider provider;
    {std::lock_guard lock(xenia_achievement_provider_mutex);provider=xenia_achievement_provider;}
    return provider?provider():nullptr;
}
// A failed engine release can leave a raw callback pointer alive.
inline std::shared_ptr<XeniaAchievementWorker> xenia_faulted_achievement_worker;
}
