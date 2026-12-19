// Headless callback test. Append --sampler output.wav to render the events.
#include "audio.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <vector>

namespace {
constexpr int Rate=48000;
using Stereo=std::vector<float>;
using A=Audio;
void check(bool valid,const char* why){
    if(!valid){
        std::fprintf(stderr,"Event audio failed: %s\n",why);
        std::exit(EXIT_FAILURE);
    }
}
Stereo render(Audio& a,int frames){
    Stereo samples(2*frames);
    for(int j=0;j<frames;j+=512)
        a.render(samples.data()+2*j,std::min(512,frames-j));
    return samples;
}
bool interfaceEvent(int id){
    switch(id){
    case A::Title: case A::Menu: case A::Navigate: case A::Confirm:
    case A::Back: case A::Adjust: case A::Travel: case A::Light:
    case A::GameOver:return true;
    default:return false;
    }
}
// Remove only the quiet room tone by subtracting a control render with the
// same movement state. Music stays at its unconfigured default of zero.
Stereo isolated(Audio& active,Audio& control,int id,int frames){
    bool paused=interfaceEvent(id);
    active.update(0,true,0,0,paused);
    control.update(0,true,0,0,paused);
    active.event(id);
    auto a=render(active,frames),b=render(control,frames);
    for(size_t i=0;i<a.size();++i)a[i]-=b[i];
    return a;
}
uint64_t fingerprint(const Stereo& a){
    double power=0;
    uint64_t h=14695981039346656037ull;
    for(auto s:a){
        check(std::isfinite(s)&&std::abs(s)<.81f,"nonfinite or excessive sample");
        power+=s*s;
        h=(h^uint32_t(int32_t(32767*s)))*1099511628211ull;
    }
    check(power>.21,"event missing or inaudible");
    return h;
}
void variationTest(){
    std::set<uint64_t> hashes;
    for(int event=0;event<A::CueCount;++event){
        Audio a{},b{};
        // Exercise the mixer itself, including the paused interface path.
        for(int k=0;k<4;++k){
            int duration=event==A::GameOver?104000:event==A::Title?80000:
                         (event==A::RunStart||event==A::Chase||event==A::Surrounded||event==A::Clear||event==A::Critical)?60000:48000;
            const auto samples=isolated(a,b,event,duration);
            check(hashes.insert(fingerprint(samples)).second,"repeated event render");
            for(size_t j=samples.size()-128;j<samples.size();++j)
                check(std::abs(samples[j])<1.e-6f,"event outlived its envelope");
        }
    }
    // A noise layer can change the PCM digest even for the same take.
    // Verify take indices independently over 100 bag boundaries.
    EventAudio<1> rack{};
    int last=-1;
    for(int n=0;n<100;++n){
        std::set<int> bag;
        for(int j=0;j<4;++j){
            int next=rack.begin(0,EventAudio<1>::Interface,0);
            check(next>=0&&next<4&&next!=last&&bag.insert(next).second,"variation bag repeated");
            last=next;
        }
    }
    std::printf("PASS: %zu distinct event renders, paused controls, 100 shuffle bags\n",hashes.size());
}
void behaviorTest(){
    Audio repeated{},single{};
    repeated.update(0,true,0,0,true);
    single.update(0,true,0,0,true);
    repeated.event(-1);repeated.event(A::CueCount);repeated.event(99);
    check(render(repeated,512)==render(single,512),"invalid event played");
    repeated.event(A::Menu);repeated.event(A::Navigate);repeated.event(A::Confirm);
    single.event(A::Confirm);
    check(render(repeated,512)==render(single,512),"confirmation duplicated");
    for(int j=0;j<6;++j){
        for(int k=0;k<200;++k)repeated.event(A::Confirm);
        check(render(repeated,512)==render(single,512),"debounce failed");
    }
    render(repeated,16000);render(single,16000);
    repeated.event(A::Confirm);
    check(render(repeated,512)!=render(single,512),"confirmation never rearmed");
    Audio defeat{},justDefeat{};
    defeat.update(0,true,0,0,true);justDefeat.update(0,true,0,0,true);
    for(auto cue:{A::Chase,A::Critical,A::Menu,A::GameOver})defeat.event(cue);
    justDefeat.event(A::GameOver);
    check(render(defeat,8192)==render(justDefeat,8192),"defeat priority failed");
    Audio live{},still{};
    live.event(A::Surrounded);render(live,4096);render(still,4096);
    live.update(0,true,0,0,true);still.update(0,true,0,0,true);
    render(live,512);render(still,512);
    check(render(live,16384)==render(still,16384),"threat leaked into pause");
    Audio stress{};
    stress.score.set(100,3);
    float peak=0;
    for(int i=0;i<164;++i){
        stress.flight(i%heroCount,true,i%3==0);
        stress.update(.36f,false,.76f,1,false);
        if(i%9==0)stress.attack(i%heroCount,false,1);
        for(auto cue:{A::Adjust,A::Break,A::Critical,A::Surrounded,A::Kill,A::Light})
            stress.event(cue);
        for(float v:render(stress,512)){
            check(std::isfinite(v)&&std::abs(v)<.88f,"event overload");
            peak=std::max(peak,std::abs(v));
        }
    }
    std::printf("PASS: input rejection, cooldowns, defeat priority, pause release, mixed stress peak %.3f\n",peak);
}
void volumeTest(){
    // Check gain before the linked output's soft saturation. It remains
    // enabled at all settings, so comparing post-limiter RMS is imprecise.
    auto linear=[](float x){return x/(1-std::abs(x));};
    auto scaled=[&](const Stereo& full,const Stereo& other,float ratio){
        double energy=0;
        for(size_t j=0;j<full.size();j++){
            float v=linear(full[j]);
            check(std::abs(linear(other[j])-v*ratio)<3.e-6f,"incorrect bus level");
            energy+=v*v;
        }
        check(energy>.1,"empty reference for bus comparison");
    };
    auto silent=[](const Stereo& pcm){
        check(std::all_of(pcm.begin(),pcm.end(),[](float v){return v==0;}),"muted bus leaked");
    };
    for(bool paused:{false,true}){
        A full{},quarter{},muted{};
        for(auto a:{&full,&quarter,&muted}){
            check(a->openScares("assets/horror/sounds"),"missing scare bank");
            a->update(0,true,0,0,paused);
            if(paused)a->audition(4);else a->scare(4);
        }
        full.levels(0,101);quarter.levels(0,25);muted.levels(-9,0);
        scaled(render(full,16384),render(quarter,16384),.25f);
        silent(render(muted,16384));
        // The supposedly muted clip must still advance its playhead.
        muted.levels(0,100);
        render(muted,512);render(full,512);
        check(render(muted,4096)==render(full,4096),"unmute restarted scare");
        muted.levels(0,0);render(muted,512);silent(render(muted,8192));
    }
    for(bool paused:{false,true}){
        A full{},half{},muted{};
        for(auto a:{&full,&half,&muted}){
            check(a->fauna.open("assets/fauna/wav"),"missing fauna bank");
            a->fauna.play(5,FaunaAudio::Attack,.02f,.4f,1);
            a->update(.29f,false,.62f,2,paused);
            a->guidePreview=paused;
            if(paused){
                a->previewHero(32,HeroAudio::Trait);
                a->event(A::Adjust);
            }else{
                a->flight(31,true,true);
                a->attack(16,true);a->trait(31);
                a->event(A::Break);
            }
        }
        full.levels(104,0);half.levels(50,100);muted.levels(0,100);
        scaled(render(full,10240),render(half,10240),.50f);
        silent(render(muted,10240));
        full.levels(0,100);render(full,512);silent(render(full,4096));
    }
    A music{},withMutedEvents{};
    for(auto a:{&music,&withMutedEvents}){
        a->levels(0,0);a->score.set(57,0);a->update(0,true,0,0,true);
    }
    check(withMutedEvents.openScares("assets/horror/sounds"),"missing audition bank");
    withMutedEvents.audition(12);withMutedEvents.event(A::GameOver);
    withMutedEvents.previewHero(31,HeroAudio::Ultimate);
    auto reference=render(music,24000);
    scaled(reference,render(withMutedEvents,24000),1.f);
    std::puts("PASS independent score, SFX and scare levels, saved silence, clip time, live ramps and gallery");
}
void sampler(const char* path){
    struct Item { int event,repeat,ms; };
    constexpr Item playlist[]={
        {A::Title,1,1630},{A::Navigate,4,215},{A::Confirm,1,520},{A::Back,1,540},
        {A::Adjust,4,164},{A::Light,1,440},{A::RunStart,1,1300},
        {A::Chase,1,1120},{A::Surrounded,1,1360},{A::Critical,1,1230},
        {A::Break,4,495},{A::Kill,2,616},{A::Recharge,1,730},{A::Clear,1,1450},
        {A::GameOver,1,2360}
    };
    Audio audio{},control{};
    Stereo mix;
    float peak=0;
    for(auto item:playlist)for(int j=0;j<item.repeat;++j){
        auto shot=isolated(audio,control,item.event,item.ms*48);
        fingerprint(shot);
        for(float v:shot)peak=std::max(peak,std::abs(v));
        mix.insert(mix.end(),shot.begin(),shot.end());
    }
    std::ofstream out(path,std::ios::binary);
    auto put=[&](uint32_t v,int n=4){
        for(int j=0;j<n;++j)out.put(char((v>>(8*j))&255u));
    };
    out<<"RIFF";put(36+mix.size()*2);out<<"WAVEfmt ";put(16);put(1,2);put(2,2);
    put(Rate);put(Rate*4);put(4,2);put(16,2);out<<"data";put(mix.size()*2);
    for(float sample:mix)put(uint16_t(std::lround(sample*26000/peak)),2);
    out.close();
    check(bool(out),"sampler write failed");
    std::printf("Event-only sampler: %.3f seconds, stereo PCM16\n",mix.size()/(2.*Rate));
}
}
int main(int argc,char** argv){
    variationTest();
    behaviorTest();
    volumeTest();
    if(argc==3&&std::string(argv[1])=="--sampler")sampler(argv[2]);
}
