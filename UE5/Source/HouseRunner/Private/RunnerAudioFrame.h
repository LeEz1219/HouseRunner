#pragma once

// Game-thread interface. The engine receives a share of immutable sample data,
// never a reference to a creature or the simulation's mutable state.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace Runner
{
struct AcousticPoint
{
    float x=0,y=0,z=0,metres=0;
};

struct AcousticFrame
{
    std::array<AcousticPoint,40> source{};
    AcousticPoint listener{};
    bool playing=false,muted=false,wildlife=true;
    int sfx=0;
    float impactLevel=1.f;
};

struct SpatialCue
{
    std::shared_ptr<const std::vector<float>> pcm;
    int species=0,event=0;
    float pitch=1,level=0;
    // A negative species identifies a fixed impact in world coordinates.
    AcousticPoint fixed{};
    float triggerDistance=-1.f;
    AcousticPoint location(const AcousticFrame& frame) const noexcept
    {
        if(species>=0)return frame.source[species];
        const float x=fixed.x-frame.listener.x;
        const float y=fixed.y-frame.listener.y;
        const float z=fixed.z-frame.listener.z;
        return {fixed.x,fixed.y,fixed.z,std::sqrt(x*x+y*y+z*z)};
    }

    static constexpr float Radius=1.5f;
    static float attenuation(float d) noexcept
    {
        // Source distances in metres. Full volume to 55 mm, -11 dB at
        // 250 mm and -26 dB at 600 mm, with a quadratic tail to silence.
        if(d<=.055f)return 1.f;
        if(d<=.25f)return 1.f-.7182f*(d-.055f)/.195f;
        if(d<=.6f)return .2818f-.2317f*(d-.25f)/.35f;
        const float fade=std::max(0.f,(Radius-d)/(Radius-.6f));
        return .0501f*fade*fade;
    }
};

struct SpatialOutput
{
    virtual ~SpatialOutput()=default;
    virtual void update(const AcousticFrame& frame)=0;
    // False retains this cue on the reference stereo path.
    virtual bool emit(const SpatialCue& cue)=0;
};

// Two amplitude bands per path. Evaluate the geometry on the game thread,
// then publish a coherent pair to the generator in one atomic write.
struct Transmission
{
    float bass=1.f,treble=1.f;
    uint32_t packed() const noexcept
    {
        auto fixed=[](float x){return uint32_t(std::clamp(x,0.f,1.f)*65535.f+.5f);};
        return fixed(bass)|(fixed(treble)<<16);
    }
    static Transmission unpack(uint32_t bits) noexcept
    {
        return {float(bits&65535u)/65535.f,float(bits>>16)/65535.f};
    }
    static Transmission combine(const std::array<Transmission,5>& paths) noexcept
    {
        // Center plus four short bent paths around a possible obstruction.
        // Combine power, not phase, so small edge changes stay bounded.
        float lo=0,hi=0;
        for(unsigned i=0;i<paths.size();++i){
            const float weight=i==0?.5f:.125f;
            lo+=weight*paths[i].bass*paths[i].bass;
            hi+=weight*paths[i].treble*paths[i].treble;
        }
        return {std::sqrt(lo),std::sqrt(hi)};
    }
};

struct SpatialVoice
{
    const SpatialCue cue;
    std::atomic<float> distance{0};
    std::atomic<float> impactLevel{1.f};
    std::atomic<uint32_t> path{0xffffffffu};
    std::atomic<int> volume{0};
    std::atomic<bool> releasing{false};
    std::atomic<bool> drained{false};
    static_assert(std::atomic<float>::is_always_lock_free && std::atomic<int>::is_always_lock_free);

    explicit SpatialVoice(const SpatialCue& sound) : cue(sound) {}
    void set(const AcousticFrame& frame) noexcept
    {
        const float d=cue.location(frame).metres;
        if(cue.species<0)impactLevel.store(frame.impactLevel,std::memory_order_relaxed);
        distance.store(std::clamp(d,0.f,cue.species<0?12.f:SpatialCue::Radius),std::memory_order_relaxed);
        volume.store(!frame.playing||frame.muted?-1:std::clamp(frame.sfx,0,100),std::memory_order_relaxed);
    }
};

// Owned by one UE generator. The 48 kHz clock, pitch interpolation and
// distance-dependent filtering are independent of game-thread frame times.
struct SpatialCursor
{
    float frame=0,low=0,amp=0,fader=0;
    float body=0;
    Transmission response{};
    bool finished=false;
    void render(const SpatialVoice& voice,float* out,int count) noexcept
    {
        if(finished){std::fill_n(out,count,0.f);return;}
        const auto& cue=voice.cue;
        const auto& samples=*cue.pcm;
        const float d=voice.distance.load(std::memory_order_relaxed);
        const int volume=voice.volume.load(std::memory_order_relaxed);
        // Heavy impacts carry further than animal calls, with a broad
        // nearfield and a softer roll-off reaching the far side of the room.
        const float target=cue.level*(cue.species<0
            ?voice.impactLevel.load(std::memory_order_relaxed)/std::sqrt(1.f+.82f*d*d):SpatialCue::attenuation(d));
        const float level=std::max(0,volume)*.01f;
        const float cutoff=.98f/(1.f+(cue.species<0?.035f:1.9f)*d*d);
        const bool release=voice.releasing.load(std::memory_order_relaxed);
        const auto path=Transmission::unpack(voice.path.load(std::memory_order_relaxed));
        if(frame==0){amp=target;fader=level;response=path;}
        constexpr float fade=1.f/288.f;
        int i=0;
        for(;i<count;++i){
            const unsigned j=unsigned(frame);
            if(j+1>=samples.size()){finished=true;break;}
            const float x=samples[j]+(samples[j+1]-samples[j])*(frame-float(j));
            low+=cutoff*(x-low);
            amp+=.005f*(target-amp);
            if(release){
                fader=std::max(0.f,fader-1.f/384.f);
                if(fader==0.f){finished=true;break;}
            }else fader+=std::clamp(level-fader,-fade,fade);
            // Low/high split at 1.6 kHz. A clear path is exactly transparent.
            // Smooth a change over approximately 22 ms to 95% at 48 kHz.
            body+=.1889613f*(low-body);
            response.bass+=.0028f*(path.bass-response.bass);
            response.treble+=.0028f*(path.treble-response.treble);
            const float heard=response.treble*low+(response.bass-response.treble)*body;
            const float y=heard*amp*fader;
            out[i]=volume<0?0.f:y/(1.f+std::abs(y));
            frame+=cue.pitch;
        }
        std::fill(out+i,out+count,0.f);
    }
};
}
