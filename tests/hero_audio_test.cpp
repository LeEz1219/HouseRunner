// Headless regression for the real 48 kHz SDL callback, including the score.
// Run from game root. Compile with -Isrc and link src/audio.cpp.
#include "audio.hpp"
#include <cstdio>
#include <cstdlib>
#include <set>
#include <vector>

namespace {
void check(bool pass,const char* reason){
    if(!pass){
        std::fprintf(stderr,"Hero audio failed: %s\n",reason);
        std::exit(1);
    }
}
using Samples=std::vector<float>;
Samples play(Audio& engine,int frames){
    Samples out(2*frames);
    for(int i=0;i<frames;i+=512)
        engine.render(out.data()+2*i,std::min(512,frames-i));
    return out;
}
double power(const Samples& samples){
    double e=0;
    for(float v:samples){
        check(std::isfinite(v)&&std::abs(v)<1,"bad output sample");
        e+=double(v)*v;
    }
    return e/samples.size();
}
uint64_t fingerprint(const Samples& a){
    uint64_t h=14695981039346656037ull;
    for(float v:a)h=(h^uint32_t(int32_t(32767*v)))*1099511628211ull;
    return h;
}
Samples live(int id,int action){
    Audio audio{};
    const bool flight=action==6||action==7;
    audio.flight(id,flight,action==7);
    audio.update(action==9?.135f:flight?.31f:0,!flight,action==8?.57f:0,0,false);
    switch(action){
    case 0: case 1: case 10:audio.attack(id,action==1,action==0?1.f:0.f);break;
    case 2:audio.ultimate(id);break;
    case 3:case 4:audio.jump(id,action==4);break;
    case 5:case HeroAudio::Release:audio.grip(id,action==5);break;
    case HeroAudio::Trait:audio.trait(id);break;
    case 13:
        audio.update(0,false,0,0,false);
        play(audio,9600);
        audio.update(0,true,0,0,false);
        break;
    }
    return play(audio,16384);
}
}
int main(){
    std::set<uint64_t> auditions,gameplay;
    Audio gallery{};
    gallery.update(0,true,0,0,true);
    check(!power(play(gallery,4096)),"score should start muted");
    for(int id=0;id<heroCount;++id){
        for(int action=0;action<=13;++action){
            auto sound=live(id,action);
            check(power(sound)>1.e-6,"missing live effect");
            if(!gameplay.insert(fingerprint(sound)).second){std::fprintf(stderr,"%d:%d ",id,action);check(false,"duplicate live effect");}
            if(action>HeroAudio::Trait)continue;
            gallery.previewHero(id,action);
            auto preview=play(gallery,action?20480:49152);
            if(power(preview)<=1.e-6){std::fprintf(stderr,"%d:%d ",id,action);check(false,"missing preview");}
            if(!auditions.insert(fingerprint(preview)).second){std::fprintf(stderr,"%d:%d ",id,action);check(false,"duplicate preview");}
            gallery.previewHero(-1,0);
            check(!power(play(gallery,512)),"preview leaked into menu");
        }
    }
    gallery.previewHero(4,1);gallery.previewHero(-1,0);gallery.previewHero(8,2);
    Audio justLast{};
    justLast.update(0,true,0,0,true);justLast.previewHero(8,2);
    check(play(gallery,4096)==play(justLast,4096),"wrong preview after rapid switches");
    play(gallery,96000);
    check(!power(play(gallery,512)),"preview did not expire");
    gallery.previewHero(heroCount,1);gallery.previewHero(2,999);
    check(!power(play(gallery,512)),"invalid preview played");
    Audio normal{},ducked{};
    normal.update(0,true,0,0,true);ducked.update(0,true,0,0,true);
    normal.score.set(50,0);ducked.score.set(50,0);
    play(normal,24000);play(ducked,24000);
    ducked.guidePreview.store(true);
    double reference=power(play(normal,24000));
    check(reference>.00001&&power(play(ducked,24000))<reference*.18,"guide score ducking");
    ducked.guidePreview.store(false);
    ducked.update(0,true,0,0,false);ducked.score.set(60,4);
    play(ducked,48000);
    check(power(play(ducked,24000))>.00005,"missing in-game score");
    float peak=0;
    for(int id=0;id<heroCount;++id){
        ducked.flight(id,true,id%2!=0);
        ducked.update(.43f,false,1,2,false);
        for(int tap=0;tap<10;++tap){
            ducked.attack(id,false,tap%2);
            if(tap%2==0)ducked.trait(id);
            if(tap%3==0){ducked.attack(id,true);ducked.ultimate(id);}
            auto buffer=play(ducked,4800);
            check(power(buffer)<.09,"excess level during rapid trigger sequence");
            for(auto v:buffer)peak=std::max(peak,std::abs(v));
        }
    }
    check(peak<.85f,"mix has insufficient headroom");
    std::printf("Hero audio OK: %zu live signatures, %zu previews, rapid switches, music, ducking, spam peak %.3f\n",
                gameplay.size(),auditions.size(),peak);
}
