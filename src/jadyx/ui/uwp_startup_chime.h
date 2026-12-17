// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "jadyx/ui/arara_startup_chime.h"
#include <future>
#include <xaudio2.h>
#include <wrl/client.h>

namespace Jadyx::Startup {
// PCM remains alive until DestroyVoice returns. The startup sound never owns
// a game voice or persists after the library canvas is destroyed.
class ChimePlayer {
public:
    ChimePlayer()=default;
    ChimePlayer(const ChimePlayer&)=delete;
    ChimePlayer& operator=(const ChimePlayer&)=delete;
    ~ChimePlayer(){Stop();}
    /// Ahead of Start: the sound takes longer to make than a frame of the opening lasts.
    void Prepare() noexcept {
        try{made=std::async(std::launch::async,MakeChime);}catch(...){}
    }
    bool Start() noexcept {
        Stop();
        try {
            samples=made.valid()?made.get():MakeChime();
            if(FAILED(XAudio2Create(engine.GetAddressOf(),0,XAUDIO2_DEFAULT_PROCESSOR))||
               FAILED(engine->CreateMasteringVoice(&master,XAUDIO2_DEFAULT_CHANNELS,SampleRate,0,nullptr,nullptr,AudioCategory_GameEffects))){
                Stop();return false;
            }
            WAVEFORMATEX format{};
            format.wFormatTag=WAVE_FORMAT_PCM;
            format.nChannels=Channels;
            format.nSamplesPerSec=SampleRate;
            format.wBitsPerSample=16;
            format.nBlockAlign=2*Channels;
            format.nAvgBytesPerSec=SampleRate*format.nBlockAlign;
            if(FAILED(engine->CreateSourceVoice(&source,&format))){Stop();return false;}
            XAUDIO2_BUFFER buffer{};
            buffer.Flags=XAUDIO2_END_OF_STREAM;
            buffer.AudioBytes=static_cast<UINT32>(samples.size()*sizeof(std::int16_t));
            buffer.pAudioData=reinterpret_cast<const BYTE*>(samples.data());
            if(FAILED(source->SubmitSourceBuffer(&buffer))||FAILED(source->Start())){
                Stop();return false;
            }
            return true;
        }catch(...){Stop();return false;}
    }
    void Stop() noexcept {
        if(source){source->Stop();source->DestroyVoice();source=nullptr;}
        if(master){master->DestroyVoice();master=nullptr;}
        engine.Reset();samples.clear();
    }
private:
    Microsoft::WRL::ComPtr<IXAudio2> engine;
    IXAudio2MasteringVoice* master{};
    IXAudio2SourceVoice* source{};
    std::vector<std::int16_t> samples;
    std::future<std::vector<std::int16_t>> made;
};
}
