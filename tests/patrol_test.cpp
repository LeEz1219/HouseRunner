// In-apartment exposure test. Build with the patrol_test target. No player attacks,
// teleportation or invulnerability. Uses the actual movement and AI steps.
#include "room_fixture.hpp"
#include "../src/fauna.hpp"
#include "../src/session.hpp"
#include <cstdlib>
#include <set>

int main(int argc,char** argv){
 const int seconds=argc>1?std::clamp(std::atoi(argv[1]),1,3600):600;
 const int trials=argc>2?std::clamp(std::atoi(argv[2]),1,90):6;
 auto room=loadRoom();Motion m(room);Fauna f(m);
 puts("difficulty,seed,spawn,behavior,seconds,health,damage,attackers,hunters,radio,scares");
 for(int tier:{1,0,2})for(int trial=0;trial<trials;trial++){
  const unsigned seed=311+trial/2;
  const bool walk=trial%2;
  const int spawn=(trial/2+1)%9;
  m.travel(spawn);f.start(tier,seed);
  Session run;run.start(true,tier,seed);
  std::set<int> attackers,hunters;int hits=0,scares=0;
  constexpr float dt=1.f/tickRate;
  while(run.ticks<seconds*tickRate&&f.health>0){
   ++run.ticks;if(run.scares.tick())++scares;
   if(run.cycle()==0){f.day=run.days()+1;f.dawn();}
   f.daylightBlend=run.dusk();
   int t=run.ticks/tickRate;
   if(walk){
    // An unarmed wandering player turns at walls, varying the heading
    // every few seconds. No knowledge of NPC state or location.
    bool obstruction=m.ray(m.pose.center,m.pose.facing,.011f).piece>=0;
    if(run.ticks%24==0&&obstruction)m.look(1.4f,0);
    if(run.ticks%428==0)m.look(-.72f,0);
   }
   float speed=f.stun>0?.42f:1.f;
   m.step(dt,walk?speed:0,0,walk&&t%8==0,false);
   int before=f.health;f.step(dt,run.phase());
   if(before>f.health){attackers.insert(f.slayer);hits+=before-f.health;}
   for(int i=0;i<speciesCount;i++)
    if(f.actors[i].state==Critter::Chase)hunters.insert(i);
  }
  printf("%s,%u,%d,%s,%.3f,%d,%d,%zu,%zu,%d,%d\n",difficultyNames[tier],seed,spawn+1,
         walk?"walk":"idle",double(run.ticks)/tickRate,f.health,hits,attackers.size(),
         hunters.size(),f.director.alerts,scares);
  fflush(stdout);
 }
}
