#include "audio.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr float dt = 1.f/48000.f;
constexpr float tau = 6.28318530718f;
inline float tone(float& phase, float hz) {
    phase += hz*(dt*tau);
    if (phase >= tau) phase -= tau;
    return std::sin(phase);
}
}

void Audio::update(float speed, bool grounded, float charge, int mode, bool paused) {
    // Values outside normal game ranges are limited before quantization.
    if(!std::isfinite(speed))speed=0;
    if(!std::isfinite(charge))charge=0;
    uint32_t v = uint32_t(std::clamp(speed,0.f,1.f)*4095.f+.5f);
    uint32_t q = uint32_t(std::clamp(charge,0.f,1.f)*4095.f+.5f);
    controls.store(v | (q<<12) | (uint32_t(grounded)<<24) | (uint32_t(paused)<<25) |
                   (uint32_t(std::clamp(mode,0,2))<<26), std::memory_order_relaxed);
}

void Audio::event(int id) {
    if (id >= Jump && id < CueCount)
        triggers.fetch_or(1u<<id, std::memory_order_release);
}

void Audio::levels(int sfx,int scares) noexcept {
    buses.store(unsigned(std::clamp(sfx,0,100))|(unsigned(std::clamp(scares,0,100))<<8),
                std::memory_order_relaxed);
}

void Audio::flight(int model,bool active,bool hover) {
    // Publish identity even when grounded. Footfalls, charge and landing
    // stay in sync with the equipped rig without a second control snapshot.
    const bool valid=unsigned(model)<HeroAudio::count;
    uint32_t v=valid?uint32_t(model)|(uint32_t(active)<<modelBits)|(uint32_t(active&&hover)<<(modelBits+1)):0;
    lift.store(v,std::memory_order_relaxed);
}

void Audio::dispatch(int id,int kind,float power){
    if(unsigned(id)>=HeroAudio::count||!std::isfinite(power))return;
    const auto q=uint32_t(std::clamp(power,0.f,1.f)*65535.f+.5f);
    actions[kind].store(uint32_t(id+1)|(q<<modelBits),std::memory_order_release);
}
void Audio::attack(int model,bool secondary,float power){
    dispatch(model,secondary?HeroAudio::Secondary:HeroAudio::Primary,power);
}
void Audio::jump(int model,bool second){
    dispatch(model,second?HeroAudio::DoubleJump:HeroAudio::Jump);
}
void Audio::grip(int model,bool locked){
    dispatch(model,locked?HeroAudio::Grip:HeroAudio::Release);
}
void Audio::ultimate(int model){dispatch(model,HeroAudio::Ultimate);}
void Audio::trait(int model){dispatch(model,HeroAudio::Trait);}

void Audio::previewHero(int model,int action) noexcept {
    if(model==-1)previewCommand.store(-1,std::memory_order_release);
    else if(unsigned(model)<HeroAudio::count&&unsigned(action)<=HeroAudio::Trait)
        previewCommand.store(model|(action<<modelBits),std::memory_order_release);
}

void Audio::samplePreview(float& left,float& right){
    // The character screen winds up for 0.7 s before the primary pose fires.
    // Looping actions play briefly and then fade. No game controls are changed.
    const int action=previewAction,t=previewFrame++;
    const bool drive=action==HeroAudio::Flight||action==HeroAudio::Hover;
    const bool walk=action==HeroAudio::Walk;
    const int length=(drive||walk||action==HeroAudio::Charge||action==HeroAudio::Primary)?96000:72000;
    float q=0;
    if(action==HeroAudio::Primary){
        if(t<33600)q=float(t+1)/33600;
        else if(t==33600)studio.trigger(previewId,action,1.f);
    }else if(action==HeroAudio::Charge)q=std::min(1.f,float(t+1)/57600);
    float l=0,r=0;
    studio.sample(previewId,walk?.135f:drive&&action==HeroAudio::Flight?.4f:0,
                  !drive,q,drive,action==HeroAudio::Hover,l,r);
    float level=std::min(1.f,float(length-t)/4800);
    left+=level*l;right+=level*r;
    if(previewFrame>=length)previewId=-1;
}

float Audio::noiseSample() {
    seed ^= seed<<13;
    seed ^= seed>>17;
    seed ^= seed<<5;
    return float(seed>>8)*(1.f/8388608.f)-1.f;
}

void Audio::batch(uint32_t mask,int mode,float charge){
    // Several game events can occur on a single tick. Prefer the event
    // carrying the most information, such as defeat over a final warning.
    auto has=[&](Cue c){return (mask&(1u<<c))!=0;};
    for(auto transition:{GameOver,RunStart,Title}){
        if(has(transition)){cue(transition,mode,charge);return;}
    }
    for(auto ui:{Back,Confirm,Adjust,Navigate,Menu})
        if(has(ui)){cue(ui,mode,charge);break;}
    for(auto danger:{Surrounded,Chase,Clear})
        if(has(danger)){cue(danger,mode,charge);break;}
    if(has(Kill))cue(Kill,mode,charge);
    else if(has(Recharge))cue(Recharge,mode,charge);
    if(has(Critical))cue(Critical,mode,charge);
    if(has(Break))cue(Break,mode,charge);
    for(int i=Jump;i<=Light;++i)if(mask&(1u<<i))cue(i,mode,charge);
}

void Audio::cue(int id,int mode,float power){
    // Cooldowns use rendered time. E.g. a long drag can trigger a soft
    // detent every 47 ms even when the mouse reports at 1000 Hz.
    struct Policy { FX::Bus bus; unsigned cooldown; };
    static constexpr Policy policy[]={
        {FX::World,54},{FX::World,83},{FX::World,137},{FX::Interface,127},
        {FX::World,58},{FX::Interface,81},{FX::Interface,62}, // legacy controls
        {FX::Transition,680},{FX::Interface,43},{FX::Interface,82},
        {FX::Interface,89},{FX::Interface,47},{FX::Transition,460},
        {FX::Pressure,920},{FX::Pressure,1150},{FX::Pressure,890},
        {FX::Transition,930},{FX::World,152},{FX::World,1010},
        {FX::World,107},{FX::World,306}
    };
    static_assert(std::size(policy)==CueCount);
    int take=rack.begin(id,policy[id].bus,policy[id].cooldown);
    if(take<0)return;
    layers(rack,id,mode,power,take);
}

void Audio::layers(FX& events,int id,int mode,float power,int take){
    // Four takes vary voicing, spacing, direction and the resonator itself.
    constexpr float pitch[]={1,1.122462f,.943874f,1.059463f};
    constexpr float spread[]={1,.81f,1.19f,.93f};
    constexpr float pan[]={-.32f,.19f,.37f,-.21f};
    const float f=pitch[take],s=spread[take],p=pan[take];
    auto bell=[&](float h,float volume,float length,float delay=0,float side=0){
        events.layer(FX::Glass,h,h*.996f,volume,length,delay,side);
    };
    auto ping=[&](float h,float volume,float length,float delay=0,float side=0){
        events.layer(FX::Felt,h,h,volume,length,delay,side,.003f);
    };
    auto air=[&](float h,float volume,float length,float delay=0,float side=0,float rise=.001f){
        events.layer(FX::Air,h,h*.56f,volume,length,delay,side,rise,-1.41f*side);
    };
    auto hit=[&](float h,float volume,float length,float delay=0,float side=0){
        events.layer(FX::Drum,h,h*.35f,volume,length,delay,side,.0026f);
    };
    switch(id){
    case Title:{
        // Soft mechanical latch, sliding panel and an open glass chord.
        events.duck(420);
        constexpr float top[]={659.26f,739.99f,987.77f,880};
        hit(288*f,.164f,.331f);
        air(2380*f,.237f,.633f,0,-p,.061f);
        ping(220,.123f,1.16f,.035f,p);
        bell(440,.119f,.895f,.09f*s,-.51f);
        bell(top[take],.093f,1.16f,.176f*s,.51f);
        ping(110,.158f,1.31f,.195f);
        break;
    }
    case Menu:
        ping(604*f,.087f,.125f,0,p);
        air(2110,.087f,.041f,.002f,-p);
        break;
    case Navigate:
        hit(1540*f,.119f,.063f,0,.46f*p);
        air(3940*f,.119f,.036f,0,-p);
        ping(960*f,.056f,.087f,.007f*s,p);
        break;
    case Confirm:
        // The reply is always higher. Back reverses this contour.
        hit(731*f,.103f,.119f);
        ping(587*f,.146f,.192f,.004f,-p);
        bell(880*f,.104f,.306f,.054f*s,p);
        break;
    case Back:
        ping(733*f,.113f,.171f,0,p);
        events.layer(FX::Felt,562*f,309*f,.142f,.228f,.047f*s,-p);
        air(1270,.096f,.139f,0,-p,.011f);
        break;
    case Adjust:
        // A short dry detent leaves music-slider changes easy to hear.
        hit(1043*f,.088f,.048f,0,p);
        air(3510*f,.066f,.026f,0,-p);
        bell(2170*f,.028f,.042f,.005f*s,p);
        break;
    case RunStart:{
        // A spring winding up, a release and a quick ascending signal.
        constexpr float top[]={523.25f,659.26f,783.99f,587.33f};
        events.duck(385);
        air(3710*f,.246f,.286f,0,p,.034f);
        events.layer(FX::Felt,163*f,387*f,.163f,.23f,0,-p,.007f);
        for(int j=0;j<3;++j)bell(1040+490*j,.046f,.107f,.031f*j*s,p*(j-1));
        hit(216*f,.297f,.592f,.128f);
        ping(392,.117f,.583f,.154f,-.37f);
        bell(top[take],.117f,.804f,.217f*s,.42f);
        break;
    }
    case Chase:
        // A rasp travels towards the listener, followed by a warning pair.
        events.duck(409);
        events.layer(FX::Growl,114*f,244*f,.167f,.459f,0,p,.013f,-p);
        air(1760*f,.217f,.396f,0,-p,.029f);
        for(int j=0;j<2;++j){
            float t=.093f*j*s;
            hit(238*f,.178f,.241f,t);
            bell((481+91*j)*f,.122f,.325f,t,.79f*(j?1:-1)*p);
        }
        break;
    case Surrounded:
        // Close dissonant horns on opposite sides, converging on three beats.
        events.duck(523);
        for(int j=0;j<2;++j){
            float side=j?.73f:-.73f;
            events.layer(FX::Growl,(212+23*j)*f,61*f,.144f,.879f,.037f*j,side,.029f,-side);
            air(948*f,.244f,.493f,.072f*j,side,.051f);
        }
        for(int j=0;j<3;++j){
            float t=.129f*j*s;
            hit((189-21*j)*f,.239f,.325f,t,p*(j-1));
            events.layer(FX::Felt,(664-87*j)*f,277*f,.106f,.233f,t,p*(1-j));
        }
        break;
    case Clear:
        // An exhale and a consonant resolution make the change unmistakable.
        air(2260*f,.157f,.501f,0,-p,.038f);
        events.layer(FX::Ping,448*f,391.995f,.106f,.528f,0,p,.029f);
        ping(523.25f,.101f,.767f,.11f*s,-p);
        ping(261.63f,.092f,.854f,.143f*s,p);
        break;
    case GameOver:{
        constexpr float third[]={220,246.94f,261.63f,196};
        events.duck(910);
        hit(122*f,.282f,.951f);
        air(875*f,.319f,.83f,0,p,.017f);
        bell(587.33f,.128f,.644f,0,-p);
        ping(349.23f,.17f,.823f,.164f*s,p);
        events.layer(FX::Glass,third[take],146.83f,.157f,1.38f,.341f*s,-p,.013f);
        ping(73.42f,.204f,1.69f,.396f*s);
        break;
    }
    case Kill:
        // A sharp impact followed by the same octave as a full recharge.
        hit(392*f,.178f,.214f);
        air(4160*f,.219f,.099f);
        bell(784*f,.119f,.247f,.021f*s,-p);
        ping(1568*f,.112f,.39f,.089f*s,p);
        break;
    case Recharge:
        events.layer(FX::Ping,499*f,784*f,.099f,.215f,0,-p,.014f);
        bell(1568*f,.087f,.416f,.083f*s,p);
        break;
    case Critical:
        // Two paired heart sounds with a quieter, higher pulse for small speakers.
        events.duck(437);
        for(int j=0;j<2;++j){
            float t=.396f*j*s;
            hit(158*f,.229f,.28f,t);
            hit(117*f,.142f,.234f,t+.11f*s);
            events.layer(FX::Felt,523*f,481*f,.077f,.31f,t,p*(j?1:-1),.019f);
        }
        break;
    case Break:{
        // Different density and damping for each scattering debris pattern.
        constexpr int count[]={5,8,4,6};
        hit(316*f,.172f,.246f);
        air(3210*f,.224f,.115f);
        for(int j=0;j<count[take];++j){
            float t=.011f+.004f*j*j*s;
            float h=(901+((j*797+take*431)%2371))*f;
            bell(h,.069f/(1+.27f*j),.138f*s,t,(j%2?1:-1)*(.28f+.073f*j));
            air(h,.068f,.052f,t+.003f,p);
        }
        break;
    }
    case Travel:
        for(int i=0;i<3;++i){
            float h=420.f*f*(1.f+.5f*i);
            events.layer(FX::Ping,h*.89f,h,.105f,.35f,.045f*i*s,.37f*(i-1),.006f);
        }
        break;
    case Light:
        hit(1760*f,.128f,.082f);
        air(2260,.118f,.063f,.002f,p);
        if(mode==2)events.layer(FX::Ping,500,1910*f,.084f,.53f,.011f,-p,.011f);
        else ping((mode?315:511)*f,.074f,.118f,.018f);
        break;
    // Compatibility cues for console actions. Character-specific attacks,
    // grip and jumps remain on the independent hero synthesizer.
    case Jump:
        air(1340*f,.138f,.098f);
        events.layer(FX::Ping,180*f,580*f,.081f,.19f);
        break;
    case Grip:
        bell(1750*f,.082f,.085f,0,-p);
        air(2450*f,.139f,.098f,.024f*s,p);
        break;
    case Blast:
    case Stomp:
        hit((id==Stomp?128:250+190*power)*f,.423f,.617f);
        air(1140*f,.414f,.331f);
        air(4500*f,.238f,.079f);
        if(id==Blast)events.layer(FX::Felt,(1730+730*power)*f,124,.176f,.25f);
        for(int j=0;j<9;++j)bell(3400*f-213*j,.059f,.076f,.009f+.003f*j*j,p*(j%2?-1:1));
        break;
    }
}

void Audio::prepareImpacts(){
    // Pre-render only the original three short world effects. This avoids
    // synthesizing a transient on the game thread at the moment of fracture.
    for(int index=0;index<3;++index){
        const Cue id=index==0?Break:index==1?Blast:Stomp;
        FX source;
        for(int take=0;take<4;++take){
            source.begin(id,FX::World,0);
            layers(source,id,0,0.f,take);
            auto pcm=std::make_shared<std::vector<float>>(id==Break?22560:30240);
            for(float& value:*pcm){
                float left=0,right=0;
                source.sample(left,right,false,0.f);
                value=.5f*(left+right);
            }
            contacts[index].takes[take]=std::move(pcm);
        }
    }
}

void Audio::impact(Cue id,float x,float y,float z,float distance){
    if(!fauna.spatial||(id!=Break&&id!=Blast&&id!=Stomp)||
        !std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)){
        event(id);return;
    }
    auto& slot=contacts[id==Break?0:id==Blast?1:2];
    const auto clock=sampleClock.load(std::memory_order_relaxed);
    if(clock<slot.ready)return;
    if(!slot.bag)slot.bag=15;
    const unsigned available=slot.bag&~(1u<<slot.last);
    contactSeed^=contactSeed<<13;contactSeed^=contactSeed>>17;contactSeed^=contactSeed<<5;
    unsigned take=contactSeed&3;
    while(!(available&(1u<<take)))take=(take+1)&3;
    const unsigned cooldown=id==Break?107u:id==Blast?83u:137u;
    const Runner::SpatialCue sound{slot.takes[take],-1,id,1.f,1.41421356f,{x,y,z},distance};
    if(!sound.pcm||!fauna.spatial->emit(sound)){
        event(id);
    }else{
        slot.bag&=~(1u<<take);
        slot.last=take;
    }
    slot.ready=clock+48u*cooldown;
}

bool Audio::openScares(const std::string& directory) {
    bool complete=true;
    activeScare=auditionId=-1;
    scareCursor=auditionCursor=0;
    auditionCommand.store(-2);
    scareCommand.store(-2);
    for(int i=0;i<ScareCount;++i) {
        const auto path=directory+"/"+(i<10?"0":"")+std::to_string(i)+".wav";
        stingers[i].clear();
        if(!FaunaAudio::readWav(path,stingers[i],2)) complete=false;
    }
    return complete;
}

void Audio::scare(int id) noexcept {
    if(id>=-1 && id<ScareCount)
        scareCommand.store(id,std::memory_order_release);
}

void Audio::audition(int id) noexcept {
    if(id>=-1&&id<ScareCount)auditionCommand.store(id,std::memory_order_release);
}

void Audio::render(float* stereo, int frames) {
    // Bound scratch storage even on devices requesting larger buffers.
    constexpr int block=1024;
    while(frames>block){
        render(stereo,block);
        frames-=block;stereo+=2*block;
    }
    const int clip=auditionCommand.exchange(-2,std::memory_order_acquire);
    if(clip!=-2){
        auditionId=(clip>=0&&!stingers[clip].empty())?clip:-1;
        auditionCursor=0;
    }
    const int command=scareCommand.exchange(-2,std::memory_order_acquire);
    if(command!=-2) {
        activeScare=(command>=0 && !stingers[command].empty())?command:-1;
        scareCursor=0;
    }
    const auto pending = triggers.exchange(0, std::memory_order_acquire);
    const auto state = controls.load(std::memory_order_relaxed);
    const float speed = float(state&4095)/4095.f;
    const float charge = float((state>>12)&4095)/4095.f;
    const bool grounded = (state>>24)&1, paused = (state>>25)&1;
    const int mode = (state>>26)&3;
    const auto drive = lift.load(std::memory_order_relaxed);
    const int id=int(drive&modelMask);
    const bool flying=(drive>>modelBits)&1, hovering=(drive>>(modelBits+1))&1;
    if(paused&&!wasPaused)hero=HeroAudio{};
    wasPaused=paused;
    if(pending)batch(pending,mode,charge);
    for(size_t j=0;j<actions.size();++j){
        const auto packed=actions[j].exchange(0,std::memory_order_acquire);
        if(packed&&!paused)hero.trigger(int(packed&modelMask)-1,int(j),float(packed>>modelBits)/65535);
    }
    const int select=previewCommand.exchange(-2,std::memory_order_acquire);
    if(select!=-2){
        previewId=select>=0?int(select&modelMask):-1;
        if(previewId>=0){
            previewFrame=0;previewAction=select>>modelBits;
            studio=HeroAudio{};
            if(previewAction!=HeroAudio::Primary)
                studio.trigger(previewId,previewAction);
        }
    }
    if(!paused&&select==-2)previewId=-1;
    const bool preview=guidePreview.load(std::memory_order_relaxed);
    // A cold start inherits saved values exactly, including silence. Ramp
    // later changes over at most 6 ms, and reach hard zero at the end.
    const auto levels=buses.load(std::memory_order_relaxed);
    const float effects=(levels&255u)*.01f,scares=(levels>>8)*.01f;
    if(firstBuffer&&frames>0){fxGain=effects;scareGain=scares;firstBuffer=false;}
    constexpr float fadeStep=1.f/288;
    fauna.render(stereo,frames,paused&&!preview,wildlifeSend.data());
    for (int i=0;i<frames;++i) {
        gain += ((paused?0.f:1.f)-gain)*.0014f;
        ambient += ((mode==0?.014f:mode==1?.009f:.004f)-ambient)*.00018f;
        infrared += ((mode==2?.007f:0.f)-infrared)*.00025f;
        const float noiseL=noiseSample(), noiseR=noiseSample();
        fanL += .049f*(noiseL-fanL);
        fanR += .052f*(noiseR-fanR);
        float bed = ambient*(tone(humA,59.94f)+.52f*tone(humB,120.19f)+.24f*tone(humC,179.85f));
        float l=bed+ambient*2.f*fanL+infrared*noiseSample();
        float r=bed+ambient*2.f*fanR+infrared*noiseSample();
        if(!paused)hero.sample(id,speed,grounded,charge,flying,hovering,l,r);
        if(!preview){l+=stereo[2*i];r+=stereo[2*i+1];}
        // Two unrelated delays and mild cross-feedback suggest a small interior.
        float a=roomL[(head-1399u)&4095u], b=roomR[(head-2131u)&4095u];
        // Direct wildlife voices are positioned by UE. Only their reflected
        // energy returns through this stereo bed. The guide bypasses the room.
        roomL[head]=l+.29f*b+(paused?0.f:wildlifeSend[2*i]);
        roomR[head]=r+.25f*a+(paused?0.f:wildlifeSend[2*i+1]);
        head=(head+1)&4095u;
        l=(l+.22f*a)*gain; r=(r+.22f*b)*gain;
        if(preview){l+=stereo[2*i];r+=stereo[2*i+1];}
        // Keep the score running in menus. Duck on actual audition and
        // encounter activity, with faster attack than recovery.
        fxGain+=std::clamp(effects-fxGain,-fadeStep,fadeStep);
        scareGain+=std::clamp(scares-scareGain,-fadeStep,fadeStep);
        const float alert=(paused?auditionId>=0:activeScare>=0)?scareGain:0.f;
        const float effectDuck=preview||previewId>=0?.71f:rack.ducked()?.43f:0.f;
        const float duck=1.f-std::max(.83f*alert,effectDuck*fxGain);
        musicGain+=(duck-musicGain)*(duck<musicGain?.0031f:.00011f);
        float ml=0,mr=0;
        score.sample(ml,mr);
        // Play interface events on the output side of the room's pause
        // envelope so title, settings and defeat cues never disappear.
        rack.sample(l,r,paused,alert);
        if(paused&&previewId>=0)samplePreview(l,r);
        // The effects bus includes both studios, fauna, reverb, ambience
        // and UI events. The independent stingers and music follow it.
        l=l*fxGain+ml*musicGain;r=r*fxGain+mr*musicGain;
        // These cues have baked stereo movement and reverb. Bypass the room
        // delay so that a paused apparition cannot bleed into a menu.
        // Gallery playback uses a separate cursor. Opening a preview
        // during a paused scare preserves both its timer and its audio.
        if(paused&&auditionId>=0){
            const auto& sample=stingers[auditionId];
            l+=.74f*scareGain*sample[auditionCursor++];
            r+=.74f*scareGain*sample[auditionCursor++];
            if(auditionCursor==sample.size())auditionId=-1;
        }
        if(!paused && activeScare>=0) {
            const auto& cue=stingers[activeScare];
            l+=.74f*scareGain*cue[scareCursor++];
            r+=.74f*scareGain*cue[scareCursor++];
            if(scareCursor==cue.size()) activeScare=-1;
        }
        stereo[i*2]=l/(1+std::abs(l));
        stereo[i*2+1]=r/(1+std::abs(r));
    }
    if(frames>0)sampleClock.fetch_add(frames,std::memory_order_relaxed);
    rackLevel.store(rack.worldLevel(),std::memory_order_relaxed);
}
