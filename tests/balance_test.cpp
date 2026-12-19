// Build from the release root with
// g++ -std=c++17 -O2 tests/balance_test.cpp src/{motion,fauna,damage}.cpp -o /tmp/hr-balance
//
// Standard output summarizes the results. Pass --csv for one row per trial on
// standard output and the same summary on standard error. No GPU is required.
#include "combat_fixture.hpp"
#include <array>
#include <cstring>
#include <cstdio>
#include <vector>

using namespace combat;
namespace {
constexpr int tiers[]={1,0,2}; // Calibrate Medium first.
constexpr int lightModes=3;
constexpr const char* attacks[]={"tap","charge","secondary","ultimate"};
constexpr int damage[]={20,60,30,120};
bool csv=false;
FILE* out=stdout;

struct Trial {
    int ticks=0, casts=0, hpLost=0;
    bool won=false;
};

void record(const char* group,int tier,int light,int hero,int target,const char* skill,const Trial& trial){
    if(csv)std::printf("%s,%s,%s,%s,%s,%s,%d,%d,%d,%d\n",group,difficultyNames[tier],
                      light<0?"static":phaseNames[light],roster[hero].name,wildlife[target].name,
                      skill,trial.ticks,trial.casts,trial.hpLost,int(trial.won));
}

// Freeze movement, regeneration and AI to measure only full contacts.
// Use the game's damage path and advance its delayed attacks at 120 Hz.
// Time zero is initial input, so a first full charge includes the windup.
Trial stationary(Arena& g,int tier,int hero,int kind) {
    const Camera c=g.fixedTarget(tier,hero,kind==2);
    const int wind=kind==1?int(std::ceil(roster[hero].wind*tickRate)):0;
    const int interval=kind==3?ultimateTicks:kind==2?secondaryTicks:primaryTicks+wind;
    const int required=(g.f.maxHP+damage[kind]-1)/damage[kind];
    auto& p=g.m.pose;
    auto& a=g.f.actors[ant];
    Trial t;
    int fireAt=wind;
    const int deadline=fireAt+(required-1)*interval+2*tickRate;
    for(;t.ticks<=deadline;++t.ticks){
        if(t.ticks)g.d.step(dt);
        if(t.ticks==fireAt&&t.casts<required&&a.hp){
            ++t.casts;
            fireAt+=interval;
            p.charge=kind==1?1.f:0.f;
            if(kind==3)g.d.ultimate(hero,c,p,1,g.m.radius);
            else g.d.attack(hero,kind==2,c,p,1,g.m.radius);
            p.charge=0;
        }
        require(g.f.maxHP-a.hp<=damage[kind]*t.casts,"A volley exceeded its damage budget");
        if(!a.hp){t.won=true;break;}
    }
    if(!t.won||t.casts!=required||g.f.kills!=1){
        std::fprintf(stderr,"Unexpected %s %s %s: %d casts, %d HP left\n",difficultyNames[tier],
                     roster[hero].name,attacks[kind],t.casts,a.hp);
        throw std::runtime_error("Full-hit calibration failed");
    }
    record("full",tier,-1,hero,ant,attacks[kind],t);
    return t;
}

// One live adversary in an open arena. Fire four uncharged shots per second
// after 350 ms. The tracker uses the target's centre from 100 ms earlier.
// No movement, dodging, lead, splash optimization or abilities. The exercise
// measures targeting delay and enemy motion, not whole-run survival odds.
Trial tracking(Arena& g,int tier,int light,int hero,int target,unsigned seed){
    g.start(tier,seed);
    g.isolate(target,.13f);
    auto& f=g.f;
    auto& a=f.actors[target];
    f.daylightBlend=light==0?0.f:1.f;
    constexpr int lag=tickRate/10, reaction=35*tickRate/100, cadence=tickRate/4;
    static_assert(cadence>=primaryTicks);
    std::array<V,lag> history;
    history.fill(f.center(target));
    Trial t;
    for(;t.ticks<10*tickRate;++t.ticks){
        if(t.ticks){
            g.d.step(dt);
            f.step(dt,light);
        }
        if(a.hp<=0||f.health<=0)break;
        V& old=history[t.ticks%lag];
        if(t.ticks>=reaction&&(t.ticks-reaction)%cadence==0){
            const Camera c=g.aimAt(old);
            f.alarm(g.m.pose.center);
            g.d.attack(hero,false,c,g.m.pose,1,g.m.radius);
            ++t.casts;
            if(!a.hp)break;
        }
        old=f.center(target);
    }
    t.won=f.kills==1&&f.health>0;
    t.hpLost=100-f.health;
    record("tracking",tier,light,hero,target,attacks[0],t);
    return t;
}

struct Sample {
    int runs=0,hitsTaken=0,casts=0,hpLost=0;
    std::vector<int> wins;
    void add(Trial result){
        ++runs;
        if(result.won)wins.push_back(result.ticks);
        hitsTaken+=result.hpLost>0;
        casts+=result.casts;
        hpLost+=result.hpLost;
    }
    void report(const char* label){
        std::sort(wins.begin(),wins.end());
        auto percentile=[&](int pct){
            return wins.empty()?0.:wins[(wins.size()*pct+99)/100-1]/double(tickRate);
        };
        std::fprintf(out,"  %-10s  %4zu/%4d kills, median %.3f s, p90 %.3f s, %.2f casts/trial, "
                         "%.2f HP lost/trial, %d ended below 100 HP\n",
                     label,wins.size(),runs,percentile(50),percentile(90),double(casts)/runs,
                     double(hpLost)/runs,hitsTaken);
    }
};
}

int main(int argc,char** argv){
    csv=argc==2&&!std::strcmp(argv[1],"--csv");
    if(csv){
        out=stderr;
        std::puts("protocol,difficulty,phase,hero,subject,attack,ticks,casts,net_hp_lost,kill");
    }
    Arena g;
    for(int tier:tiers){
        const unsigned seed=17643;
        g.start(tier,seed);
        std::vector<int> selected;
        for(int id=0;id<speciesCount;++id)if(g.f.actors[id].hp>0)selected.push_back(id);
        std::fprintf(out,"%s: %zu spawned, %d HP. Full-hit casts and input-to-kill range over all %d heroes\n",
                     difficultyNames[tier],selected.size(),g.f.maxHP,heroes);
        for(int kind=0;kind<4;++kind){
            int lo=100*tickRate,hi=0,hits=0;
            for(int hero=0;hero<heroes;++hero){
                Trial t=stationary(g,tier,hero,kind);
                lo=std::min(lo,t.ticks);hi=std::max(hi,t.ticks);hits=t.casts;
            }
            std::fprintf(out,"  %-10s  %2d casts, %.3f to %.3f s\n",
                         attacks[kind],hits,lo/double(tickRate),hi/double(tickRate));
        }
        std::fprintf(out,"  Live tracking, 10 s limit per duel. Percentiles among kills only\n");
        Sample combined;
        for(int light=0;light<lightModes;++light){
            Sample phase;
            for(int hero=0;hero<heroes;++hero)for(int target:selected){
                Trial t=tracking(g,tier,light,hero,target,seed);
                phase.add(t);
                combined.add(t);
            }
            phase.report(phaseNames[light]);
        }
        combined.report("All phases");
    }
}
