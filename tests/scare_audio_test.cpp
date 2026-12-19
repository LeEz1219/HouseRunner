// Test the same interleaved stereo callback used by SDL without opening a device.
#include "audio.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace {
constexpr int Frames=512;
using Buffer=std::array<float,2*Frames>;
void check(bool pass,const char* label) {
    if(pass) return;
    std::fprintf(stderr,"Scare audio test failed: %s\n",label);
    std::exit(EXIT_FAILURE);
}
}

int main(){
    constexpr int Duration=69600; // 1.45 s at 48 kHz
    std::vector<float> pcm;
    std::set<std::uint64_t> hashes;
    Audio active,base;
    Buffer a{},b{};
    const auto compare=[&](){
        active.render(a.data(),Frames);
        base.render(b.data(),Frames);
        return a==b;
    };
    check(!active.openScares("assets/horror/missing"),"accepted missing bank");
    active.scare(0);
    check(compare(),"missing stinger changed mix");
    check(active.openScares("assets/horror/sounds"),"missing or malformed stereo WAV");
    check(!FaunaAudio::readWav("assets/horror/sounds/00.wav",pcm),"stereo accepted for mono emitter");
    check(!FaunaAudio::readWav("assets/fauna/wav/00_hurt.wav",pcm,2),"mono accepted for stereo stinger");
    for(int id=0;id<Audio::ScareCount;++id){
        const auto path=std::string("assets/horror/sounds/")+(id<10?"0":"")+std::to_string(id)+".wav";
        check(FaunaAudio::readWav(path,pcm,2)&&pcm.size()==Duration*2,"wrong clip duration");
        std::uint64_t hash=14695981039346656037ull;
        double rms=0,side=0;
        for(size_t j=0;j<pcm.size();++j) {
            const float v=pcm[j];
            check(std::isfinite(v)&&std::abs(v)<.95f,"invalid amplitude or clipping");
            rms+=v*v;
            if(j%2)side+=(v-pcm[j-1])*(v-pcm[j-1]);
            hash=(hash^std::uint32_t(std::int32_t(32768*v)))*1099511628211ull;
        }
        check(hashes.insert(hash).second,"duplicate stereo clip");
        check(side>120 && rms>2000 && rms<7500,"silent, excessive or mono audio");
        active.scare(id);
        double difference=0;
        for(int t=0;t<Duration;t+=Frames){
            if(t==Frames*8){
                active.update(0,true,0,0,true);base.update(0,true,0,0,true);
                for(int k=0;k<4;++k) check(compare(),"stinger in pause menu");
                active.update(0,true,0,0,false);base.update(0,true,0,0,false);
            }
            compare();
            for(int j=0;j<2*Frames;++j) {
                check(std::isfinite(a[j])&&std::abs(a[j])<1,"nonfinite or clipped game audio");
                if(t+j/2>=Duration) check(a[j]==b[j],"mix changed past clip end");
                difference+=(a[j]-b[j])*(a[j]-b[j]);
            }
            if(t==Frames*133)check(a!=b,"paused stinger failed to resume");
        }
        check(difference>1000 && compare(),"inaudible or stale cue");
    }
    active.update(0,true,0,0,true);base.update(0,true,0,0,true);
    active.scare(23);active.audition(2);check(!compare(),"No preview while paused");
    active.audition(-1);check(compare(),"Preview failed to stop");
    active.update(0,true,0,0,false);base.update(0,true,0,0,false);
    check(!compare(),"Preview replaced suspended scare");
    active.scare(-1);check(compare(),"Suspended scare failed to cancel");
    active.scare(9);check(!compare(),"stinger failed to start");
    active.scare(-1);check(compare(),"cancel failed");
    active.scare(Audio::ScareCount);active.scare(-19);
    check(compare(),"invalid ID played");
    std::puts("Scare audio OK: 30 unique stereo stingers, exact timing, pause, cancellation and limiter");
}
