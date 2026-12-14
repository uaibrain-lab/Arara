// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arara/achievements/cues.hpp"
#include <xaudio2.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
namespace Jadyx::AchievementView {
// One optional instance on an MTA audio/control worker, never render or
// guest audio callback. No guest voice, global mixer or volume changes.
// Destroy on the owning worker before app suspend/engine handoff.
class AchievementAudio {
public:
    AchievementAudio()=default;
    AchievementAudio(const AchievementAudio&)=delete;
    AchievementAudio& operator=(const AchievementAudio&)=delete;
    ~AchievementAudio(){Reset();}
    void Configure(bool enabled,float volume){
        enabled_=enabled;volume_=std::isfinite(volume)?std::clamp(volume,0.f,1.f):0.f;
        if(!enabled_||volume_==0){Reset();return;}
        if(voice_)voice_->SetVolume(volume_);
    }
    bool Play(arara::achievements::ToastCue cue){
        using arara::achievements::ToastCue;
        if(!enabled_||volume_<=0||cue==ToastCue::none)return false;
        if(!voice_&&!Prepare())return false;
        XAUDIO2_VOICE_STATE state{};voice_->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
        if(state.BuffersQueued)return false; // Never stack sounds.
        const auto& pcm=cue==ToastCue::platinum?platinum_.samples:normal_.samples;
        if(pcm.empty())return false;
        XAUDIO2_BUFFER buffer{};
        buffer.Flags=XAUDIO2_END_OF_STREAM;
        buffer.AudioBytes=static_cast<UINT32>(pcm.size()*sizeof(std::int16_t));
        buffer.pAudioData=reinterpret_cast<const BYTE*>(pcm.data());
        if(FAILED(voice_->SubmitSourceBuffer(&buffer))||FAILED(voice_->Start())){
            Reset();return false;
        }
        return true;
    }
    void Reset(){
        if(voice_){voice_->Stop();voice_->DestroyVoice();voice_=nullptr;}
        if(master_){master_->DestroyVoice();master_=nullptr;}
        engine_.Reset();
    }
private:
    bool Prepare(){
        using namespace arara::achievements;
        try{
            if(normal_.samples.empty())normal_=make_cue(ToastCue::normal);
            if(platinum_.samples.empty())platinum_=make_cue(ToastCue::platinum);
            if(FAILED(XAudio2Create(engine_.GetAddressOf(),0,XAUDIO2_DEFAULT_PROCESSOR))||
               FAILED(engine_->CreateMasteringVoice(&master_,XAUDIO2_DEFAULT_CHANNELS,CueAudio::sample_rate,0,nullptr,nullptr,AudioCategory_GameEffects))){
                Reset();return false;
            }
            WAVEFORMATEX fmt{};
            fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=CueAudio::channels;
            fmt.nSamplesPerSec=CueAudio::sample_rate;fmt.wBitsPerSample=16;
            fmt.nBlockAlign=fmt.nChannels*fmt.wBitsPerSample/8;
            fmt.nAvgBytesPerSec=fmt.nSamplesPerSec*fmt.nBlockAlign;
            if(FAILED(engine_->CreateSourceVoice(&voice_,&fmt))||FAILED(voice_->SetVolume(volume_))){
                Reset();return false;
            }
            return true;
        }catch(...){Reset();return false;}
    }
    Microsoft::WRL::ComPtr<IXAudio2> engine_;
    IXAudio2MasteringVoice* master_{};
    IXAudio2SourceVoice* voice_{};
    arara::achievements::CueAudio normal_,platinum_;
    bool enabled_=true;
    float volume_=.65f;
};
}
