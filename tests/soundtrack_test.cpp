// Exercise the actual game-thread director with the shipped collision mesh.
// The DSP and shuffle tests independently check what the audio thread plays.
#include "../src/game.hpp"
#include "room_fixture.hpp"
#include <memory>
int main()try{
 Renderer r;r.room=loadRoom();
 auto state=std::make_unique<Game>(r);
 auto& g=*state;
 g.initialLocation=1;
 auto scene=[&](int expected){check(g.musicScene(0)==expected,"unexpected score");};
 g.change(Title);scene(0);
 g.musicScene(35.6f);scene(10);g.musicScene(32);scene(0);
 for(Page page:{SurvivalSetup,Graphics,Bindings,Pause}){
  g.change(page);scene(5);
 }
 g.change(Cast);
 for(int i=0;i<heroCount;i++){g.candidate=i;scene(Score::firstTheme+i);}
 g.beginRun(false,1,311);scene(6);
 g.run.ticks=8*tickRate-1;scene(6);
 g.change(Pause);scene(5);g.change(Play);scene(1);
 g.musicScene(64.f*60/Score::bpm[1]+.01f);scene(Score::firstTheme+g.prefs.model);
 g.musicScene(32.f*60/Score::bpm[Score::firstTheme+g.prefs.model]);scene(1);
 g.beginRun(false,1,311);g.change(Map);scene(1);g.change(Play);scene(1);
 g.beginRun(false,1,311);scene(6);g.run.ticks=8*tickRate-1;
 g.run.ticks++;scene(1);g.change(Map);scene(1);
 g.prefs.cycle.seconds={60,90,30};
 g.beginRun(true,1,311);scene(6);
 check(g.run.clock.seconds==g.prefs.cycle.seconds,"Run ignored selected phase lengths");
 g.prefs.cycle={};
 auto& f=g.fauna;
 for(auto& a:f.actors)a.hp=0;
 g.m.pose.up={0,0,1};
 auto source=[&](int i,V offset,Critter::State mode){
  auto& a=f.actors[i];a={};a.hp=80;a.visible=true;a.state=mode;
  a.feet+=g.m.pose.center+offset-f.center(i);
 };
 auto sample=[&](int n){
  for(int i=0;i<n;++i){g.run.ticks+=6;g.updateDanger();}
 };
 source(0,{.02f,0,0},Critter::Chase);
 sample(1);scene(6); // grace
 f.grace=0;sample(1);scene(7); // danger can cut off the fanfare
 source(1,{.023f,.01f,0},Critter::Chase);sample(1);scene(7);
 source(2,{-.025f,0,0},Critter::Search);sample(1);scene(7);
 source(2,{-.025f,0,0},Critter::Attack);sample(1);scene(8);
 g.change(Bindings);scene(5);g.change(Play);scene(8);
 f.actors[2].hp=0;sample(29);scene(8);sample(1);scene(7);
 f.actors[0].visible=false;f.actors[1].state=Critter::Search;
 sample(54);scene(7);sample(1);scene(2); // no intro replay
 source(0,{0,0,.62f},Critter::Chase);
 source(1,{0,0,-.06f},Critter::Attack); // table blocks this one
 check(f.blocked(g.m.pose.center,f.center(1)),"fixture must start above a solid surface");
 sample(1);scene(2);
 bool green=g.prefs.greenNVG;g.video(nullptr,7,-1);
 check(g.prefs.greenNVG==green,"locked Survival lighting changed phosphor");
 g.run.ticks=60*tickRate-1;scene(2);
 ++g.run.ticks;scene(3);g.run.ticks=150*tickRate-1;scene(3);
 ++g.run.ticks;scene(4);g.run.ticks=180*tickRate-1;scene(4);
 ++g.run.ticks;scene(2);
 g.change(GameOver);scene(9);g.returnToTitle();scene(10);
 g.beginRun(true,2,311);scene(6);check(g.danger==0,"restart retained prior threats");
 // Run a real Medium encounter, no forced AI states or controls.
 g.beginRun(true,1,311);
 bool hunted=false;
 for(int i=0;i<60*tickRate&&g.page==Play;i++){
  g.tick(1.f/tickRate,0,0,false);
  hunted|=g.musicScene(0)==7||g.musicScene(0)==8;
 }
 check(hunted,"no natural encounter reached pursuit music");
 if(g.page==GameOver)scene(9);
 printf("PASS all 11 music routes and 33 character themes, cover, grace, flank geometry, hysteresis, pause, reset and live Medium pursuit (%d s)\n",int(g.run.ticks/tickRate));
 return 0;
}catch(const std::exception& e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}
