// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace Jadyx::Startup {
inline constexpr unsigned SampleRate=48000;
inline constexpr unsigned Channels=2;
inline constexpr double ChimeSeconds=3.4;
inline constexpr unsigned SampleCount=static_cast<unsigned>(SampleRate*ChimeSeconds);

// The opening's own sound, made here: no asset, no codec. It follows arara_intro.h, whose picture is
// 0.42 s ahead: wooden notes climb as the facets open, then the wing beat lets out air and a warm D
// major chord with a ninth, which the small room around it carries away under the name.
// Interleaved stereo.
inline std::vector<std::int16_t> MakeChime(){
    constexpr double Tau=2*std::numbers::pi,Rate=SampleRate;
    std::vector<float> left(SampleCount),right(SampleCount);
    const auto at=[](double seconds){return static_cast<unsigned>(seconds*SampleRate);};
    const auto rise=[](double t,double length){return t>=length?1.0:0.5-0.5*std::cos(std::numbers::pi*t/length);};

    // A struck bar of wood: the fundamental rings, what is above it is gone in a moment.
    const auto bar=[&](double start,double frequency,double level,double pan,double ring){
        const double l=std::cos((pan+1)*std::numbers::pi/4),r=std::sin((pan+1)*std::numbers::pi/4);
        const unsigned first=at(start),last=std::min(SampleCount,at(start+ring*7));
        for(unsigned i=first;i<last;++i){
            const double t=(i-first)/Rate,phase=Tau*frequency*t;
            const double value=level*rise(t,.005)*(std::exp(-t/ring)*std::sin(phase)+
                .20*std::exp(-t/(ring*.35))*std::sin(2*phase+.3)+.11*std::exp(-t/(ring*.09))*std::sin(3.93*phase));
            left[i]+=static_cast<float>(value*l);right[i]+=static_cast<float>(value*r);
        }
    };
    constexpr double D3=146.832,A3=220.0,D4=293.665,E4=329.628,Fs4=369.994,A4=440.0,D5=587.330,Fs5=739.989;
    bar(.00,A3,.15,-.45,.34);bar(.12,D4,.15,-.15,.34);bar(.24,E4,.15,.15,.34);bar(.37,A4,.16,.42,.38);
    bar(.80,D5,.13,-.20,.62);bar(.92,Fs5,.085,.30,.70);

    // The chord swells with the beat. Each voice is two, a hair apart, so it breathes instead of standing still.
    struct Voice{double frequency,level,pan;};
    constexpr std::array voices{Voice{D3/2,.150,0},Voice{D3,.085,-.2},Voice{A3,.070,.25},Voice{E4,.046,-.5},Voice{Fs4,.044,.5},Voice{A4,.030,.1}};
    const unsigned swell=at(.74);
    for(const auto& voice:voices){
        const double l=std::cos((voice.pan+1)*std::numbers::pi/4),r=std::sin((voice.pan+1)*std::numbers::pi/4);
        for(unsigned i=swell;i<SampleCount;++i){
            const double t=(i-swell)/Rate,envelope=rise(t,.16)*std::exp(-t/.85);
            if(t>.2&&envelope<1e-4)break;
            const auto tone=[&](double frequency){
                const double phase=Tau*frequency*t;
                return std::sin(phase)+.24*std::exp(-t/.5)*std::sin(2*phase)+.07*std::exp(-t/.3)*std::sin(3*phase);
            };
            const double a=tone(voice.frequency*.9988),b=tone(voice.frequency*1.0012),level=voice.level*envelope;
            left[i]+=static_cast<float>(level*l*(a+.55*b));right[i]+=static_cast<float>(level*r*(b+.55*a));
        }
    }

    // The wings: soft air, down and up. Noise through a band that opens and closes, a little apart on each side.
    std::uint32_t seed=0x41524152u;
    const auto noise=[&]{seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return double(seed)/2147483648.0-1.0;};
    const auto air=[&](double start,double length,double low,double high,double level){
        double band[2]{},under[2]{},soft[2]{};
        const unsigned first=at(start),count=at(length);
        for(unsigned i=0;i<count&&first+i<SampleCount;++i){
            const double way=double(i)/count,shape=std::sin(std::numbers::pi*std::pow(way,.6));
            const double f=2*std::sin(std::numbers::pi*(low+(high-low)*shape)/Rate);
            float* out[]{&left[first+i],&right[first+i]};
            for(int c=0;c<2;++c){
                under[c]+=f*band[c];
                band[c]+=f*(noise()-under[c]-1.1*band[c]);
                soft[c]+=f*(band[c]-soft[c]); // No hiss above the band.
                *out[c]+=static_cast<float>(level*shape*shape*soft[c]*(c?.75+.25*way:1-.25*way));
            }
        }
    };
    air(.66,.34,260,1500,.085);air(.98,.42,220,900,.045);

    // A small warm room: eight damped echoes and two diffusers a side.
    const auto room=[&](const std::vector<float>& in,unsigned spread){
        std::vector<float> wet(SampleCount);
        for(const unsigned length:{1687u,1601u,2053u,2251u}){
            std::vector<float> line(length+spread);
            float damped=0;
            for(unsigned i=0,k=0;i<SampleCount;++i,k=k+1==line.size()?0:k+1){
                const float out=line[k];
                damped=out*.58f+damped*.42f;
                line[k]=in[i]+damped*.80f;
                wet[i]+=out*.25f;
            }
        }
        for(const unsigned length:{241u,83u}){
            std::vector<float> line(length+spread/4);
            for(unsigned i=0,k=0;i<SampleCount;++i,k=k+1==line.size()?0:k+1){
                const float held=line[k],value=wet[i]+held*.5f;
                line[k]=value;wet[i]=held-value*.5f;
            }
        }
        return wet;
    };
    const auto wet_left=room(left,0),wet_right=room(right,37);

    std::vector<std::int16_t> samples(std::size_t{SampleCount}*Channels);
    const unsigned fade=at(.5);
    for(unsigned i=0;i<SampleCount;++i){
        // Ends at silence, and the loudest moment bends instead of breaking.
        const double out=i+fade<SampleCount?1.0:rise((SampleCount-1-i)/Rate,.5);
        const double l=left[i]+.30*(.8*wet_left[i]+.2*wet_right[i]),r=right[i]+.30*(.8*wet_right[i]+.2*wet_left[i]);
        samples[i*2]=static_cast<std::int16_t>(std::tanh(l*1.1)*.80*out*32767);
        samples[i*2+1]=static_cast<std::int16_t>(std::tanh(r*1.1)*.80*out*32767);
    }
    return samples;
}
}
