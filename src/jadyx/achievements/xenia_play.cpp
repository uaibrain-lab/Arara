// SPDX-License-Identifier: GPL-3.0-or-later
#include "jadyx/achievements/xenia_play.h"
#include "jadyx/achievements/picture_decode.h"
#include "jadyx/library/x360_content.h"
#include <algorithm>
#include <cctype>
namespace Jadyx::AchievementView {
namespace A=arara::achievements;
namespace {
std::optional<A::Image> Decode(const std::vector<std::uint8_t>& bytes,UINT side){
    return DecodePicture(PictureFactory().Get(),{reinterpret_cast<const char*>(bytes.data()),bytes.size()},side);
}
}
XeniaPlay::XeniaPlay(Runtime& runtime,const std::string& profile,std::uint32_t title,std::uint64_t player)
    :adapter_(runtime.store,runtime.sessions,profile,title,player,[](const std::vector<std::uint8_t>& png){return Decode(png,128);}){}
std::shared_ptr<XeniaPlay> XeniaPlay::Begin(std::uint32_t title,std::uint64_t player,const std::string& name){
    try{
        auto& runtime=GetRuntime();
        const auto identity=runtime.store.active_identity();
        if(!identity||!title)return {};
        // The account is this profile's by construction (X360::PlayerFor); the store keeps the tie.
        auto account=X360::PlayerHex(player);
        std::transform(account.begin(),account.end(),account.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
        if(std::none_of(identity->native.begin(),identity->native.end(),[&](const auto& n){return n.platform=="xbox360"&&n.account==account;}))
            runtime.store.bind_native_identity(identity->profile.id,{"xbox360",account},identity->revision);
        std::shared_ptr<XeniaPlay> play{new XeniaPlay(runtime,identity->profile.id,title,player)};
        const auto game=A::XeniaAdapter::game_id(title);
        auto label=name.empty()?game:name;
        for(const auto& known:runtime.store.games(identity->profile.id))if(known.game_id==game&&!known.title.empty())label=known.title;
        for(const auto& row:runtime.store.achievement_rows(identity->profile.id,game,true))
            if(row.earned&&row.id.starts_with("xenia:"))play->known_.insert(static_cast<std::uint32_t>(std::strtoul(row.id.c_str()+6,nullptr,10)));
        play->adapter_.begin(NewProfileId(),label,UnixNow(),true);
        play->worker_=std::thread([raw=play.get()]{raw->Run();});
        {std::lock_guard lock(runtime.xenia_mutex);runtime.xenia=play;}
        return play;
    }catch(const std::exception& e){WriteDiag(std::string{"Xenia: achievements unavailable: "}+e.what());}
    return {};
}
XeniaPlay::~XeniaPlay(){Finish();}
int XeniaPlay::Receive(void* context,std::uint32_t kind,std::uint64_t xuid,std::uint32_t title,std::uint32_t id,
    std::uint32_t points,std::uint32_t secret,const char* game,const char* label,const char* description,
    const std::uint8_t* icon,std::uint32_t icon_size)noexcept{
    if(!context)return 0;
    auto& self=*static_cast<XeniaPlay*>(context);
    const int taken=A::XeniaAdapter::receive(&self.adapter_,kind,xuid,title,id,points,secret,game,label,description,icon,icon_size);
    if(taken!=1||kind!=2)return taken;
    try{
        XeniaAward award{label?label:"",points,{}};
        std::vector<std::uint8_t> png;
        if(icon&&icon_size)png.assign(icon,icon+icon_size);
        std::lock_guard lock(self.mutex_);
        if(!self.known_.insert(id).second||self.awards_.size()>=16)return taken;
        // Decoded here so the game's loop only draws. A small picture; without COM it goes without.
        if(!png.empty())if(auto image=Decode(png,64))award.icon=std::make_shared<const A::Image>(std::move(*image));
        self.awards_.push_back(std::move(award));
    }catch(...){}
    return taken;
}
std::optional<XeniaAward> XeniaPlay::TakeAward(){
    std::lock_guard lock(mutex_);
    if(awards_.empty())return std::nullopt;
    auto award=std::move(awards_.front());awards_.pop_front();
    return award;
}
void XeniaPlay::Run()noexcept{
    try{winrt::init_apartment(winrt::apartment_type::multi_threaded);}catch(...){}
    bool said=false;
    const auto save=[&](bool last){
        try{
            adapter_.observe_elapsed(std::chrono::seconds{played_.load()});
            if(last)adapter_.finish();else adapter_.checkpoint();
            return true;
        }catch(const std::exception& e){
            if(!said){WriteDiag(std::string{"Xenia: history write failed, will retry: "}+e.what());said=true;}
        }catch(...){}
        return false;
    };
    for(;;){
        std::unique_lock lock(mutex_);
        if(wake_.wait_for(lock,std::chrono::seconds{2},[&]{return stopping_;}))break;
        lock.unlock();
        save(false);
    }
    for(int attempt=0;attempt<5&&!save(true);++attempt)std::this_thread::sleep_for(std::chrono::milliseconds{100});
    if(const auto lost=adapter_.dropped())WriteDiag("Xenia: achievement events refused: "+std::to_string(lost));
}
void XeniaPlay::Finish(){
    {std::lock_guard lock(mutex_);stopping_=true;}
    wake_.notify_one();
    if(worker_.joinable())worker_.join();
}
}
