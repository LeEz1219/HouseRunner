// The same observer builds against demo3.8 and demo3.9 without editing
// their code. Sample actors after each tick rather than reading new counters.
#include "player_bot.hpp"
#include "room_fixture.hpp"
#include <cstdlib>
#include <cstdio>
#include <memory>

namespace {
void replay(Renderer& renderer,int index){
    const int id=index%heroCount;
    const unsigned seed=83003+7919*index;
    auto state=std::make_unique<Game>(renderer);
    Game& g=*state;
    g.initialLocation=1;
    g.beginRun(true,1,seed);
    check(g.equip(id,100,100,true),"Could not equip hero");
    g.captured=true;
    PlayerBot bot(seed,1,true);
    auto& f=g.fauna;
    auto& stats=f.pace.stats;
    constexpr int dayTicks=600*tickRate;
    int previousHunts=0,previousStrikes=0,previousHits=0,previousPulses=0;
    int sight=0,hearing=0,report=0,close=0,elapsed=0,day=1;
    while(g.page==Play&&g.run.ticks<4*dayTicks){
        bot.step(g);
        bool saw=false,heard=false,search=false,near=false;
        for(const auto& a:f.actors)if(a.hp>0){
            saw|=a.visible;heard|=a.heard;
            search|=a.report>0&&a.state==Critter::Search;
            near|=a.state==Critter::Attack||(a.visible&&
                 (a.state==Critter::Alert||a.state==Critter::Chase)&&len(a.feet-g.m.pose.center)<.38f);
        }
        ++elapsed;sight+=saw;hearing+=heard;report+=search;close+=near;
        if(g.run.ticks%dayTicks==0||g.page!=Play){
            std::printf("%s,%u,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d\n",
                roster[id].name,seed,day++,double(elapsed)/tickRate,
                double(report)/tickRate,double(sight)/tickRate,double(hearing)/tickRate,
                double(close)/tickRate,f.director.pulses-previousPulses,stats.hunts-previousHunts,
                stats.attacks-previousStrikes,stats.hits-previousHits);
            previousPulses=f.director.pulses;previousHunts=stats.hunts;
            previousStrikes=stats.attacks;previousHits=stats.hits;
            elapsed=sight=hearing=report=close=0;
        }
    }
}
}
int main(int argc,char** argv){
    Renderer r;r.room=loadRoom();
    std::puts("hero,seed,day,observed_s,radio_search_s,sight_s,hearing_s,close_s,movement_pulses,chases,strikes,hits");
    if(argc<2)for(int index:{27,31})replay(r,index);
    for(int j=1;j<argc;j++){
        char* end=nullptr;
        long index=std::strtol(argv[j],&end,10);
        if(!argv[j][0]||*end||index<0||index>=99){
            std::fprintf(stderr,"Use one or more zero-based Medium trial indices from 0 to 98.\n");
            return 2;
        }
        replay(r,int(index));
    }
}
