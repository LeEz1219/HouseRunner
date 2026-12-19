// Full apartment simulation. A stationary defensive player uses the same attack,
// camera, room geometry, AI, destruction and fixed-step code as a normal run.
// Same nine Medium starts as survival_trials.cpp. Nothing resets at dawn
// except the game’s usual new-day logic. Day-specific columns are deltas.
// From the game directory after make, compile with the following command.
// g++ -std=c++17 -O3 -DNDEBUG -fno-math-errno -pthread tests/medium_endurance.cpp $(find .build -maxdepth 1 -name '*.o' ! -name main.o) -l:libGL.so.1 -l:libSDL2-2.0.so.0 -o .build/medium_endurance
// .build/medium_endurance > docs/medium-endurance.csv
#include "../src/game.hpp"
#include "room_fixture.hpp"
#include <memory>
int main(){
    constexpr int tier=1,count=9;
    Renderer r;r.room=loadRoom();
    auto game=std::make_unique<Game>(r);
    auto& g=*game;
    constexpr float dt=1.f/tickRate;
    puts("difficulty,seed,spawn,seconds,health,damage,kills,taps,ultimates,scares,days,day,day_seconds,day_damage,day_kills,day_taps,day_ultimates,day_scares,day_min_health");
    for(int rep=0;rep<count;rep++){
        g.initialLocation=(rep+1)%9;
        unsigned seed=311+rep;
        g.beginRun(true,tier,seed);
        g.equip(0,100,100,true);
        int damage=0,taps=0,ults=0,scares=0;
        V last{};int alert=0;
        for(int day=1;day<=3&&g.page==Play;++day){
            const int startDamage=damage,startKills=g.fauna.kills,startTaps=taps,startUlts=ults,startScares=scares;
            const auto startTicks=g.run.ticks;
            int minimum=g.fauna.health;
            for(int j=(day-1)*g.run.dayTicks();j<day*g.run.dayTicks()&&g.page==Play;j++){
                if(j%12==0){
                    // Distant and occluded threats cannot be targeted. Reacquire
                    // from the HUD at 10 Hz. Allow a 400 ms startup reaction.
                    int i=g.fauna.focus;
                    if(i<0||g.run.scares.id>=0){alert=0;}
                    else{
                        auto& m=g.m;
                        if(alert>=1){
                            V target=unit(last-m.camera.eye);
                            const V view=m.camera.forward;
                            float yaw=std::atan2(dot(target,m.camera.right),dot(target,unit(V{view.x,view.y,0})));
                            float pitch=std::asin(clamp(target.z,-1,1))-std::asin(clamp(view.z,-1,1));
                            m.look(clamp(yaw,-.36f,.36f),clamp(pitch,-.23f,.23f));m.aim(0);
                            if(alert>=4){
                                auto& skill=g.run.skills;
                                if(!skill.ultimate&&len(last-m.pose.center)<.11f){
                                    g.ultimate();++ults;
                                }else if(!skill.primary&&j%36==0&&dot(m.camera.forward,target)>.97f){
                                    g.attack(false);++taps;
                                }
                            }
                        }
                        last=g.fauna.center(i);++alert;
                    }
                }
                int hp=g.fauna.health;
                g.tick(dt,0,0,false);
                minimum=std::min(minimum,g.fauna.health);
                if(hp>g.fauna.health)damage+=hp-g.fauna.health;
                if(g.run.scares.remaining==ScareTrack::duration)++scares;
            }
            printf("%s,%u,%d,%.3f,%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%d\n",
                   difficultyNames[tier],seed,g.initialLocation+1,double(g.run.ticks)/tickRate,
                   g.fauna.health,damage,g.fauna.kills,taps,ults,scares,g.run.days(),day,
                   double(g.run.ticks-startTicks)/tickRate,damage-startDamage,g.fauna.kills-startKills,
                   taps-startTaps,ults-startUlts,scares-startScares,minimum);
            fflush(stdout);
        }
    }
}
