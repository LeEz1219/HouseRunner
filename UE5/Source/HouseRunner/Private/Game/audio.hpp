#pragma once
#ifdef HR_SIMULATION
#error "The simulation must not depend on sound"
#endif
#include "FaunaAudio.hpp"
#include "hero_audio.hpp"
#include "event_audio.hpp"
#include "score.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

// One producer (the game) and one consumer (the Unreal audio source). The callback owns all DSP
// state. Each control snapshot and each batch of trigger bits is atomic.
struct Audio {
    FaunaAudio fauna;
    Score score;
    std::atomic<bool> guidePreview{false};
    enum Cue {
        Jump, Blast, Stomp, Travel, Grip, Light, Menu,
        Title, Navigate, Confirm, Back, Adjust, RunStart, Chase, Surrounded,
        Clear, GameOver, Kill, Critical, Break, Recharge, CueCount
    };
    static_assert(CueCount<=32);
    void render(float* stereo, int frames);  // interleaved 48 kHz float
    void update(float speed, bool grounded, float charge, int mode, bool paused);
    void event(int id);
    void prepareImpacts();
    void impact(Cue id,float x,float y,float z,float distance=-1.f);
    float impactLevel() const noexcept{return rackLevel.load(std::memory_order_relaxed);}
    void attack(int model,bool secondary,float power=0);
    void ultimate(int model);
    void trait(int model);
    // Publish both effects levels together. The score owns its own fader.
    void levels(int sfx,int scares) noexcept;
    void jump(int model,bool second);
    void grip(int model,bool locked);
    // HeroAudio::Action numeric IDs. Use -1 for model to cancel.
    void previewHero(int model,int action) noexcept;
    void flight(int model,bool active,bool hover);
    static constexpr int ScareCount=30;
    bool openScares(const std::string& directory); // Call before starting the audio source.
    void audition(int id) noexcept;
    void scare(int id) noexcept; // -1 cancels a suspended stinger on exit or restart.

private:
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    std::atomic<uint32_t> controls{1u<<24}, triggers{0}, lift{0};
    HeroAudio hero,studio;
    std::atomic<int> previewCommand{-2};
    std::array<std::atomic<uint32_t>,HeroAudio::Release+1> actions{};
    int previewId=-1,previewAction=0,previewFrame=0;
    static constexpr unsigned modelBits=8, modelMask=(1u<<modelBits)-1;
    static_assert(HeroAudio::count<=modelMask);
    std::atomic<uint32_t> buses{100u|(100u<<8)};
    float musicGain=1.f,fxGain=1.f,scareGain=1.f;
    bool firstBuffer=true;
    bool wasPaused=false;
    void dispatch(int id,int kind,float power=1.f);
    void samplePreview(float& left,float& right);
    // A single non-positional stereo stinger at a time. Monster voice stealing
    // cannot interrupt it. Only the render callback advances the sample cursor.
    static_assert(std::atomic<int>::is_always_lock_free);
    std::atomic<int> scareCommand{-2},auditionCommand{-2};
    int auditionId=-1;
    std::size_t auditionCursor=0;
    std::array<std::vector<float>,ScareCount> stingers;
    int activeScare=-1;
    std::size_t scareCursor=0;
    using FX=EventAudio<CueCount>;
    FX rack;
    static void layers(FX& events,int id,int mode,float power,int take);
    // The stereo source owns the clock. The game thread consumes its
    // published frame count for the position-aware event cooldowns.
    std::atomic<uint64_t> sampleClock{0};
    std::atomic<float> rackLevel{1.f};
    struct ContactSound {
        std::array<std::shared_ptr<const std::vector<float>>,4> takes;
        uint64_t ready=0;
        unsigned bag=0,last=4;
    };
    std::array<ContactSound,3> contacts;
    uint32_t contactSeed=0x3cf28571u;
    void batch(uint32_t mask,int mode,float charge);
    std::array<float,4096> roomL{},roomR{};
    std::array<float,2048> wildlifeSend{};
    unsigned head = 0;
    uint32_t seed = 971527;
    float gain = 0, ambient = 0, infrared = 0;
    float fanL = 0, fanR = 0, humA = 0, humB = 0, humC = 0;
    float noiseSample();
    void cue(int id, int mode, float power);
};
