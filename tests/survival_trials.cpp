// Full apartment simulation. A stationary defensive player uses the same attack,
// camera, room geometry, AI, destruction and fixed-step code as a normal run.
// Each tier shares the same sequence of seeds, locations and viewer policy.
#include "../src/game.hpp"
#include "room_fixture.hpp"
#include <cstdlib>
#include <memory>
int main(int argc,char** argv){
    const int count=argc>1?std::clamp(std::atoi(argv[1]),1,90):9;
    Renderer r;r.room=loadRoom();
    auto game=std::make_unique<Game>(r);
    auto& g=*game;
    constexpr float dt=1.f/tickRate;
    puts("difficulty,seed,spawn,seconds,health,damage,kills,taps,ultimates,scares,days");
    for(int tier:{1,0,2})for(int rep=0;rep<count;rep++){
        g.initialLocation=(rep+1)%9;
        unsigned seed=311+rep;
        g.beginRun(true,tier,seed);
        g.equip(0,100,100,true);
        int damage=0,taps=0,ults=0,scares=0;
        V last{};int alert=0;
        for(int j=0;j<g.run.dayTicks()&&g.page==Play;j++){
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
            if(hp>g.fauna.health)damage+=hp-g.fauna.health;
            if(g.run.scares.remaining==ScareTrack::duration)++scares;
        }
        printf("%s,%u,%d,%.3f,%d,%d,%d,%d,%d,%d,%d\n",difficultyNames[tier],seed,g.initialLocation+1,
               double(g.run.ticks)/tickRate,g.fauna.health,damage,g.fauna.kills,taps,ults,scares,g.run.days());
        fflush(stdout);
    }
}
