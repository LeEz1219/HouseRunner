// Offline check and sampler for the game's own stereo synthesizer.
// g++ -std=c++17 -O3 tests/score_test.cpp -o Build/work/score_test
// Build/work/score_test [showcase.wav]
// Build/work/score_test --themes themes.wav
#include "../src/score.hpp"
#include "../src/roster.hpp"
#include <string>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>

namespace {
constexpr int hz=48000;
void check(bool condition,const char* reason){
    if(!condition){
        std::fprintf(stderr,"Score check failed. %s\n",reason);
        std::exit(1);
    }
}

void silent(Score& score,int count){
    for(int i=0;i<count;++i){
        float l=1,r=-1;
        score.sample(l,r);
        check(l==0&&r==0,"A disabled music bus leaked audio");
    }
}
void checkDynamics(){
    Score s;
    silent(s,hz);
    float prevL=0,prevR=0;
    // Rapid level and scene changes include out-of-range control values.
    for(int scene:{0,10,5,6,1,4,2,7,8,7,9,-1,19,43,11,200,3,0}){
        for(int level:{40,100,12,101,2,87,-3,40}){
            s.set(level,scene);
            for(int n=0;n<10737;n++){
                float l,r;s.sample(l,r);
                check(std::isfinite(l+r),"Nonfinite output on a control change");
                check(std::max(std::abs(l-prevL),std::abs(r-prevR))<.14f,"Abrupt transition");
                prevL=l;prevR=r;
            }
        }
    }
    s.set(0,0);
    for(int i=0;i<hz;++i)s.sample(prevL,prevR);
    silent(s,hz);
}
void checkEscalation(){
    // The two E-based danger cues share a 144 BPM sixteenth clock. A
    // change should wait for that tick, then carry on with no fade gap.
    static_assert(Score::bpm[7]==144 && Score::bpm[8]==144);
    constexpr int tick=hz*15/Score::bpm[7];
    Score a,b;
    a.set(40,7);
    b.set(40,7);
    for(int i=0;i<2*hz+1;++i){
        float l,r,u,v;
        a.sample(l,r);b.sample(u,v);
        check(l==u&&r==v,"Two identical runs diverged");
    }
    b.set(40,8);
    int first=-1;
    for(int i=0;i<tick*2;++i){
        float l,r,u,v;
        a.sample(l,r);b.sample(u,v);
        if(first==-1&&(l!=u||r!=v))first=i;
    }
    constexpr int next=tick-(2*hz)%tick;
    check(first>=next-1&&first<=next+1,"Threat change lost the pulse");
    for(int n=0;n<32;++n){
        b.set(40,n%2?8:7);
        double energy=0;
        for(int j=0;j<tick;++j){
            float l,r;b.sample(l,r);
            energy+=l*l+r*r;
        }
        check(energy>.00004,"Silent beat during chase transition");
    }
}
void checkRoster(){
    static_assert(Score::themeCount==heroCount);
    std::set<std::string> titles;
    Score score;
    float l=0,r=0;
    for(int i=0;i<heroCount;++i){
        check(!std::strcmp(roster[i].name,Score::themeHero(i)),"Theme assigned to another hero");
        check(*Score::themeTitle(i)&&titles.insert(Score::themeTitle(i)).second,"Duplicate theme title");
        score.set(100,Score::firstTheme+i);
        double energy=0;
        for(int j=0;j<hz/6;++j){
            float a=l,b=r;
            score.sample(l,r);
            check(std::isfinite(l+r)&&std::max(std::abs(l-a),std::abs(r-b))<.16f,
                  "Abrupt carousel change");
            if(j>hz/10)energy+=l*l+r*r;
        }
        check(energy>.00002,"Theme took too long to start");
    }
    // Scroll faster than the output fade. Only the final selection should
    // be heard after the fade, never a queued series of discarded entries.
    for(int i=heroCount-1;i>=0;--i){
        score.set(60,Score::firstTheme+i);
        for(int j=0;j<hz/125;++j)score.sample(l,r);
    }
    score.set(0,Score::firstTheme);
    for(int j=0;j<hz/12;++j)score.sample(l,r);
    silent(score,hz/16);
}
void measure(){
    std::set<uint64_t> signatures;
    // Start each cue in isolation to compare melodies independent of any
    // preceding tail. Cover one arrangement and its first repeated bar.
    for(int scene=0;scene<Score::cueCount;++scene){
        Score score;
        score.set(40,scene);
        double energy=0,side=0,peak=0,dc=0;
        const int bars=scene<Score::firstTheme?65:33;
        const int total=hz*bars*4*60/Score::bpm[scene];
        uint64_t sig=14695981039346656037ull;
        for(int i=0;i<total;++i){
            float l,r;
            score.sample(l,r);
            check(std::isfinite(l+r),"Nonfinite output");
            energy+=l*l+r*r;
            side+=(l-r)*(l-r);
            peak=std::max(peak,double(std::max(std::abs(l),std::abs(r))));
            dc+=l+r;
            if(i<hz*8){
                sig^=uint16_t(int(l*32767));
                sig*=1099511628211ull;
            }
        }
        const double rms=std::sqrt(energy/(2*total));
        check(rms>.009 && rms<.039,"Music outside the intended level range");
        check(peak<.25,"Insufficient headroom");
        check(std::abs(dc/(2*total))<.0002,"DC bias");
        check(side>.02*energy,"Stereo image collapsed");
        check(signatures.insert(sig).second,"Duplicate cue");
        std::printf("Music scene %d   RMS %.5f   peak %.5f   side RMS %.5f\n",
                    scene,rms,peak,.5*std::sqrt(side/total));
    }
}

void little(std::ostream& out,unsigned value,int bytes){
    for(int i=0;i<bytes;++i)out.put(char((value>>(8*i))&255));
}
void showcase(const char* name,bool themes){
    // Two title pieces, settings, fanfare, free roam, the three times of
    // day, pursuit, surrounded and defeat. The fanfare is four bars.
    constexpr int base[]={0,10,5,6,1,2,3,4,7,8,9};
    static_assert(sizeof(base)/sizeof(base[0])==Score::firstTheme);
    const int count=themes?Score::themeCount:Score::firstTheme;
    auto order=[&](int i){return themes?Score::firstTheme+i:base[i];};
    auto length=[&](int id){return (themes||id==6?16:32)*60*hz/Score::bpm[id];};
    std::ofstream out(name,std::ios::binary);
    check(out.good(),"Failed to open preview output");
    int frames=0;
    for(int i=0;i<count;++i)frames+=length(order(i))+hz/3;
    out.write("RIFF",4);little(out,36+frames*4,4);out.write("WAVEfmt ",8);
    for(unsigned field:{16u,0x20001u,unsigned(hz),unsigned(4*hz),0x100004u})
        little(out,field,4);
    out.write("data",4);little(out,4*frames,4);
    int timestamp=0;
    for(int i=0;i<count;++i){
        const int scene=order(i);
        Score score;score.set(100,scene);
        const int play=length(scene);
        if(themes)std::printf("%.3f\t%s\t%s\n",double(timestamp)/hz,Score::themeHero(i),Score::themeTitle(i));
        else std::printf("Scene %d starts at %.3f s\n",scene,double(timestamp)/hz);
        for(int n=0;n<play+hz/3;++n){
            float l,r;
            score.sample(l,r);
            const float fade=themes?.77f:1.18f;
            const float gain=(themes?2.05f:1.76f)*std::clamp((play-n)/(fade*hz),0.f,1.f);
            for(float s:{l*gain,r*gain}){
                check(std::abs(s)<.999f,"Clipped export");
                little(out,uint16_t(int(std::round(32767*s))),2);
            }
        }
        timestamp+=play+hz/3;
    }
    out.close();check(out.good(),"Preview write failed");
}
}
int main(int argc,char** argv){
    if(argc==2)showcase(argv[1],false);
    else if(argc==3&&!std::strcmp(argv[1],"--themes"))showcase(argv[2],true);
    else if(argc>2)return 2;
    else{
        checkDynamics();
        checkEscalation();
        checkRoster();
        measure();
        std::puts("PASS: 11 scene cues and 33 hero themes, roster order, rapid carousel, level ramps, headroom, mute and synchronized pursuit");
    }
    return 0;
}
