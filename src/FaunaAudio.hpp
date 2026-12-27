#pragma once
#ifdef HR_SIMULATION
#error "The simulation must not depend on sound"
#endif
#include "creature_sounds.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

// HouseRunner's existing SDL device drives this mixer at 48 kHz. No files,
// allocations, locks or game objects are accessed from the audio callback.
// One emitter per species. The game thread publishes triggers and positions.
class FaunaAudio final : public CreatureSounds {
public:
    enum Event { Motion, Alert, Attack, Hurt };
    static constexpr unsigned SpeciesCount=40, EventCount=4;
    static constexpr float Radius=1.5f;

    // Only call while SDL audio is stopped. Missing or damaged cues are silent
    // without disabling the remaining sounds.
    bool open(const std::string& directory) {
        bool complete=true;
        voices={};
        head.store(0);
        tail.store(0);
        for(unsigned s=0;s<SpeciesCount;++s) {
            for(unsigned e=0;e<EventCount;++e) {
                static const char* names[]={"motion","alert","attack","hurt"};
                std::string path=directory+"/"+(s<10?"0":"")+std::to_string(s)+"_"+names[e]+".wav";
                auto& clip=clips[s*EventCount+e];
                clip.clear();
                if(!readWav(path,clip)) complete=false;
            }
        }
        return complete;
    }

    // Signed listener-right projection in [-1,1]. Track once per game tick
    // so an ongoing sound follows its owner as the camera turns.
    void track(int species,float metres,float pan) noexcept override {
        if(unsigned(species)>=SpeciesCount) return;
        if(!std::isfinite(metres)||!std::isfinite(pan)) { metres=Radius; pan=0; }
        auto distance=uint32_t(std::clamp(metres,0.f,Radius)*(65535.f/Radius)+.5f);
        auto side=uint32_t((std::clamp(pan,-1.f,1.f)+1.f)*32767.5f+.5f);
        positions[species].store(distance|(side<<16),std::memory_order_relaxed);
    }

    void play(int species,int event,float metres,float pan,float gain=1.f) noexcept override {
        if(unsigned(species)>=SpeciesCount || unsigned(event)>=EventCount ||
           !std::isfinite(metres) || !std::isfinite(pan) || !std::isfinite(gain) ||
           metres>=Radius || gain<=0.f) return;
        track(species,metres,pan);
        const unsigned w=head.load(std::memory_order_relaxed);
        const unsigned next=(w+1)%QueueSize;
        if(next==tail.load(std::memory_order_acquire)) return;
        queue[w]={unsigned(species),unsigned(event),std::min(2.f,gain)};
        head.store(next,std::memory_order_release);
    }

    // Audio thread only. Initializes the interleaved scratch buffer before
    // Audio::render adds these channels into its room sends and soft limiter.
    void render(float* stereo,int frames,bool paused) noexcept {
        if(frames<=0) return;
        std::fill_n(stereo,2*frames,0.f);
        unsigned r=tail.load(std::memory_order_relaxed);
        const unsigned w=head.load(std::memory_order_acquire);
        if(paused) {
            voices={};
            tail.store(w,std::memory_order_release);
            return;
        }
        while(r!=w) {
            start(queue[r]);
            r=(r+1)%QueueSize;
        }
        tail.store(r,std::memory_order_release);

        for(auto& v:voices) {
            if(!v.clip) continue;
            const uint32_t where=positions[v.species].load(std::memory_order_relaxed);
            const float d=float(where&65535u)*(Radius/65535.f);
            const float p=float(where>>16)*(1.f/65535.f);
            const float amp=v.gain*attenuation(d);
            const float goalL=amp*std::sqrt(1.f-p), goalR=amp*std::sqrt(p);
            const float cutoff=.98f/(1.f+1.9f*d*d);
            if(v.frame==0.f) {v.left=goalL; v.right=goalR;}
            const auto& samples=*v.clip;
            for(int i=0;i<frames;++i) {
                const unsigned j=unsigned(v.frame);
                if(j+1>=samples.size()) { v.clip=nullptr; break; }
                const float x=samples[j]+(samples[j+1]-samples[j])*(v.frame-float(j));
                v.low+=cutoff*(x-v.low);
                // Approximately 4 ms of smoothing across position snapshots.
                v.left+=.005f*(goalL-v.left);
                v.right+=.005f*(goalR-v.right);
                stereo[2*i]+=v.low*v.left;
                stereo[2*i+1]+=v.low*v.right;
                v.frame+=v.step;
            }
        }
    }

private:
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    using Sample=std::vector<float>;
    struct Trigger { unsigned species,event; float gain; };
    struct Voice {
        const Sample* clip=nullptr;
        unsigned species=0;
        float frame=0,step=1,gain=0,left=0,right=0,low=0;
    };
    static constexpr unsigned QueueSize=128;
    std::array<Sample,SpeciesCount*EventCount> clips;
    std::array<std::atomic<uint32_t>,SpeciesCount> positions{};
    std::array<Trigger,QueueSize> queue{};
    std::atomic<uint32_t> head{0},tail{0};
    std::array<Voice,32> voices{};
    uint32_t random=0x76d32u;

    static float attenuation(float d) noexcept {
        // Full volume to 55 mm. -11 dB at 250 mm and -26 dB at 600 mm.
        if(d<=.055f) return 1.f;
        if(d<=.25f) return 1.f-.7182f*(d-.055f)/.195f;
        if(d<=.6f) return .2818f-.2317f*(d-.25f)/.35f;
        float fade=std::max(0.f,(Radius-d)/(Radius-.6f));
        return .0501f*fade*fade;
    }

    void start(const Trigger& tr) noexcept {
        const auto& clip=clips[tr.species*EventCount+tr.event];
        if(clip.empty()) return;
        static constexpr float levels[]={.12f,.26f,.48f,.32f};
        const float level=tr.gain*levels[tr.event];
        Voice* slot=&voices[0];
        for(auto& v:voices) {
            if(!v.clip) { slot=&v; break; }
            if(v.left+v.right<slot->left+slot->right) slot=&v;
        }
        if(slot->clip && slot->left+slot->right>level*1.415f) return;
        // Gentle pitch and timbre variation between repeated footsteps.
        random^=random<<13; random^=random>>17; random^=random<<5;
        const bool flying=(tr.species>=11 && tr.species<=15)||(tr.species>=32 && tr.species<=37);
        const float range=(tr.event==Motion && flying)?.012f:.042f;
        const float pitch=1.f+range*(float(random>>8)/8388608.f-1.f);
        *slot={&clip,tr.species,0,pitch,level,0,0,0};
    }

public:
    // PCM16 mono or stereo RIFF/WAVE, allowing ancillary metadata chunks. Limit a cue
    // to two seconds so a broken asset cannot force an unbounded allocation.
    static bool readWav(const std::string& path,std::vector<float>& out,unsigned channels=1) {
        if(channels!=1 && channels!=2) return false;
        std::ifstream stream(path,std::ios::binary|std::ios::ate);
        if(!stream) return false;
        auto len=stream.tellg();
        if(len<44 || len>std::streamoff(192000*channels+65536)) return false;
        std::vector<unsigned char> data(static_cast<size_t>(len));
        stream.seekg(0);
        if(!stream.read(reinterpret_cast<char*>(data.data()),len)) return false;
        auto u16=[&](size_t i) {return unsigned(data[i])|(unsigned(data[i+1])<<8);};
        auto u32=[&](size_t i) {return u16(i)|(u16(i+2)<<16);};
        auto tag=[&](size_t i,const char* s){return std::memcmp(data.data()+i,s,4)==0;};
        if(!tag(0,"RIFF") || !tag(8,"WAVE") || u32(4)!=data.size()-8) return false;
        bool pcm=false;
        for(size_t pos=12; pos+8<=data.size();) {
            const unsigned n=u32(pos+4);
            const size_t start=pos+8;
            if(n>data.size()-start) return false;
            if(tag(pos,"fmt ")) {
                if(n<16 || u16(start)!=1 || u16(start+2)!=channels || u32(start+4)!=48000 ||
                   u32(start+8)!=96000*channels || u16(start+12)!=2*channels || u16(start+14)!=16) return false;
                pcm=true;
            } else if(tag(pos,"data")) {
                if(!pcm || n<4*channels || n%(2*channels) || n>192000*channels) return false;
                out.resize(n/2);
                for(size_t i=0;i<out.size();++i) {
                    int s=int(u16(start+2*i));
                    out[i]=float(s>=32768?s-65536:s)/32768.f;
                }
                return true;
            }
            pos=start+n+(n&1u);
        }
        return false;
    }
};
