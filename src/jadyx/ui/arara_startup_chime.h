// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace Jadyx::Startup {
inline constexpr unsigned SampleRate=48000;
inline constexpr unsigned SampleCount=SampleRate*13/10;
// Original three-note signature, with a soft attack and a warm harmonic tail.
// Mono PCM uses less than 128 KiB and needs no external assets or codecs.
inline std::vector<std::int16_t> MakeChime(){
    std::vector<std::int16_t> samples(SampleCount);
    constexpr double starts[]{0.0,0.14,0.31};
    constexpr double frequencies[]{329.6276,493.8833,659.2551};
    for(unsigned i=0;i<SampleCount;++i){
        const double time=double(i)/SampleRate;
        double value=0;
        for(unsigned n=0;n<3;++n){
            const double t=time-starts[n];
            if(t<0||t>=0.92)continue;
            const double envelope=std::min(t/0.025,1.0)*std::exp(-3.7*t)*std::clamp((0.92-t)/0.18,0.0,1.0);
            const double phase=2*std::numbers::pi*frequencies[n]*t;
            value+=0.13*envelope*(std::sin(phase)+0.22*std::sin(2*phase)+0.07*std::sin(3*phase));
        }
        samples[i]=static_cast<std::int16_t>(std::clamp(value,-1.0,1.0)*32767);
    }
    return samples;
}
}
