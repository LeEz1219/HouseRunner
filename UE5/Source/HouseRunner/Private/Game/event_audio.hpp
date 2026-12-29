#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// One rack per audio callback. Its clock runs in output samples, including in
// menus. Its random streams never draw from gameplay, music or hero state.
template<unsigned Count>
class EventAudio {
public:
    enum Sound { Felt, Glass, Air, Growl, Drum, Ping };
    enum Bus { Interface, Transition, World, Pressure };
private:
    static constexpr float tau=6.28318530718f;
    static constexpr unsigned rate=48000;
    struct Take {
        uint64_t ready=0;
        unsigned bag=0, last=4;
    };
    struct Voice {
        int wait=0,left=0;
        unsigned id=0;
        Sound sound=Felt;
        Bus bus=Interface;
        float phase=0,partial=0,frequency=0,target=0,slide=0,gain=0;
        float rise=0,attack=0,fall=0,pan=0,drift=0,low=0,slow=0;
    };
    std::array<Voice,64> voices{};
    std::array<Take,Count> takes{};
    unsigned active=0,id=0;
    Bus bus=Interface;
    uint64_t clock=0,softUntil=0;
    uint32_t dice=0x3cf28571u,hiss=0xa8352d6fu;
    float limiter=0,stageGain=1;
    static uint32_t random(uint32_t& s){
        s^=s<<13;s^=s>>17;s^=s<<5;
        return s;
    }
    static float oscillate(float& phase,float hz){
        phase+=hz*(tau/rate);
        if(phase>=tau)phase-=tau;
        return phase;
    }
    static void release(Voice& v){
        // A short release avoids chopping through the middle of a waveform.
        if(v.wait)v.left=0;
        else v.left=std::min(v.left,384);
    }
public:
    // No repeats inside a four-take bag or across its boundary. Discarded
    // events consume no variation. Call only with a valid enum index.
    int begin(unsigned event,Bus route,unsigned cooldownMs){
        auto& t=takes[event];
        if(clock<t.ready)return -1;
        t.ready=clock+uint64_t(cooldownMs)*48;
        if(!t.bag)t.bag=15;
        unsigned available=t.bag&~(1u<<t.last);
        unsigned selected=random(dice)&3;
        while(!(available&(1u<<selected)))selected=(selected+1)&3;
        t.bag&=~(1u<<selected);t.last=selected;
        id=event;bus=route;
        for(unsigned i=0;i<active;++i){
            auto& v=voices[i];
            if(v.id==event || route==Transition ||
               (route==Pressure&&v.bus==Pressure))release(v);
        }
        return int(selected);
    }
    void duck(unsigned ms){softUntil=std::max(softUntil,clock+uint64_t(ms)*48);}
    bool ducked()const{return clock<softUntil;}
    float worldLevel()const noexcept{return stageGain;}
    void layer(Sound color,float start,float end,float volume,float seconds,
               float delay=0,float pan=0,float attack=.0016f,float travel=0){
        unsigned n=0;
        if(active<voices.size())n=active++;
        else{
            for(unsigned i=1;i<active;++i)
                if(!voices[i].left || voices[i].gain<voices[n].gain)n=i;
        }
        Voice& v=voices[n];v={};
        v.id=id;v.bus=bus;v.sound=color;
        v.wait=int(delay*rate+.5f);v.left=int(seconds*rate+.5f);
        v.frequency=start;v.target=end;v.slide=5.f/v.left;
        v.gain=volume;v.rise=1.f/(attack*rate);
        v.fall=std::exp(-(color==Air?4.2f:5.9f)/v.left);
        v.pan=pan;v.drift=travel/v.left;
    }
    void sample(float& left,float& right,bool paused,float scare){
        ++clock;
        stageGain+=((1.f-.73f*scare)-stageGain)*(scare>0?.004f:.00021f);
        float l=0,r=0;
        for(unsigned i=0;i<active;){
            Voice& v=voices[i];
            if(paused&&(v.bus==Pressure||v.bus==World))release(v);
            if(!v.left){v=voices[--active];continue;}
            ++i;
            if(v.wait){--v.wait;continue;}
            v.frequency+=(v.target-v.frequency)*v.slide;
            const float p=oscillate(v.phase,v.frequency);
            float x=0;
            switch(v.sound){
            case Felt:
                x=.8f*std::sin(p)+.2f*std::sin(2*p);break;
            case Glass:
                x=.7f*std::sin(p)+.3f*std::sin(oscillate(v.partial,v.frequency*2.731f));break;
            case Air:{
                float noise=float(random(hiss)>>8)/8388608.f-1;
                float k=std::min(.94f,v.frequency*(tau/rate));
                v.low+=k*(noise-v.low);
                v.slow+=.24f*k*(v.low-v.slow);
                x=(v.low-v.slow)*1.81f;break;
            }
            case Growl:
                x=std::sin(p+1.47f*std::sin(oscillate(v.partial,v.frequency*1.534f)));break;
            case Drum: x=std::sin(p+.53f*std::sin(p));break;
            case Ping: x=std::sin(p);break;
            }
            v.attack=std::min(1.f,v.attack+v.rise);
            x*=v.gain*v.attack*std::min(1.f,v.left/384.f);
            v.pan=std::clamp(v.pan+v.drift,-.96f,.96f);
            l+=x*(1-v.pan);r+=x*(1+v.pan);
            v.gain*=v.fall;
            --v.left;
        }
        limiter=std::max({std::abs(l),std::abs(r),limiter*.99959f});
        if(limiter<1.e-8f)limiter=0;
        float trim=stageGain/(1+std::max(0.f,limiter-.34f)*2.7f);
        left+=l*trim;right+=r*trim;
    }
};
