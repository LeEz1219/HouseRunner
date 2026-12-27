#include "instruments.hpp"
#include <chrono>

void Game::beginRun(bool live,int tier,uint32_t seed){
 if(!seed)seed=uint32_t(std::chrono::steady_clock::now().time_since_epoch().count())|1U;
 endTrait();ultimatePose=0;traitCooldown=traitTotal=0;calmTime=0;
 run.start(live,tier,seed^0xadd409b5u,prefs.cycle);
 danger=dangerHold=0;intro=true;introSeconds=0;
 age=dtBank=flightBlend=vertical=0;rate=1;windTicks=0;newRecord=false;
 resetGesture();charging=false;audio.scare(-1);
 d.repair();r.impact={};r.flare={};r.seq=0;
 for(auto& b:r.breaches)b={};
 m.travel(initialLocation);
 fauna.start(tier,seed);fauna.enabled=live;
 if(live){fauna.morning(run.clock.seconds[0]);survivalLight();}
 else{mode=explorationLight;fauna.daylightBlend=r.daylightBlend=-1;}
 change(Play);audio.event(Audio::RunStart);
 popup(live?"Survive until dawn    /    "+key(ClassTrait)+"   "+heroClasses[roster[prefs.model].classId].trait:"Double-tap and hold "+key(Jump)+" to fly");
}

void Game::returnToTitle(){
 endTrait();ultimatePose=0;traitCooldown=0;
 audio.scare(-1);run.survival=false;fauna.enabled=false;
 mode=explorationLight;r.daylightBlend=fauna.daylightBlend=-1;
 // Restore the spawn before fitting a different hero in the carousel.
 d.repair();m.travel(initialLocation);r.fauna.clear();r.webs.clear();r.strikes.clear();
 titleSeconds=titleSeconds<titleA?titleA:0.f;
 change(Title);
}

void Game::survivalLight(){
 const int phase=run.phase();
 if(mode!=phase){calmTime=0;r.seq=0;audio.event(Audio::Light);}
 fauna.updatePacing(phase,float(run.cycle())/tickRate);
 mode=phase;fauna.daylightBlend=r.daylightBlend=run.dusk();
}

void Game::toggleNVG(){
 prefs.greenNVG=!prefs.greenNVG;
 r.greenNVG=prefs.greenNVG;r.seq=0;saveSettings();
 if(page==Play)popup(prefs.greenNVG?"Green phosphor":"White phosphor");
}

void Game::refreshOnKill(int before){
 if(run.survival&&fauna.kills>before){
  fauna.heal(balance::levels[run.difficulty].killHeal*(fauna.kills-before));
  run.skills.refresh();traitCooldown=0;audio.event(Audio::Kill);
  popup("Kill    /    Abilities and flight recharged");
 }
}

void Game::ultimate(){
 if(run.skills.ultimate)return;
 qualify();
 if(activeTrait(AlienClass))endTrait();
 const int kills=fauna.kills,serial=d.serial,count=d.impactCount;
 fauna.alarm(m.pose.center);
 d.ultimate(prefs.model,m.camera,m.pose,m.size,m.radius);
 impacts(count,serial);
 audio.ultimate(prefs.model);
 ultimatePose=tickRate;beast.secondary=true;m.pose.attack=1;
 charging=primaryQueued=false;m.pose.charge=0;
 if(run.survival)run.skills.ultimate=ultimateTicks;
 refreshOnKill(kills);
}

void Game::cycleStep(int phase,int delta){
 if(page!=SurvivalSetup)return;
 if(phase<0)prefs.cycle=CycleSettings{};
 else if(phase<3){
  int& value=prefs.cycle.seconds[phase];
  value=std::clamp(value+delta*CycleSettings::stepSeconds,
                   CycleSettings::minSeconds,CycleSettings::maxSeconds);
 }
 saveSettings();
}
void Game::setupClick(float x,float y){
 using namespace cycleUI;
 const int id=setupHit(x,y);
 if(id>=0)setupFocus(id);
 if(id>=0&&id<3)beginRun(true,id);
 else if(id==3)toggleNVG();
 else if(id>=firstRow){
  const int phase=id-firstRow;
  if(std::abs(y-knobY(phase))>20)return;
  if(x>=track-15&&x<=track+width+15){
   sliderDrag=phase;slide(phase,x);
  }else if(x>=track-55&&x<=track+width+55)cycleStep(phase,x<track?-1:1);
 }else if(reset(x,y))cycleStep(-1,0);
 else if(x>=-531&&x<=-380&&y>=206&&y<=253){change(Title);row=1;}
}
void Game::endClick(float x,float y){
 if(!resultsReady()||y<102||y>161)return;
 if(x>=-280&&x<=-8)beginRun(true,run.difficulty);
 else if(x>=8&&x<=280)returnToTitle();
}

void UI::results(Game& g,float x,float y){
 using namespace hud;
 instruments d{*this};
 const int id=g.fauna.slayer;
 rect(0,0,w,h,0xbc100a06);
 const U coral=0xff7d6cff;
 d.plate(x-334,y-252,x+334,y+221,27,0xf931241a,0xfb15100b);
 d.edge(x-305,y-252,x+334,coral,alpha(coral,14),3);
 d.halo(x+186,y-128,150,0x334137ff);
 for(int j=0;j<3;j++){
  float p=x-280+12*j;
  line(p,y-194,p+6,y-207,6,alpha(coral,255-j*65));
 }
 text("SURVIVAL    /    "+caps(difficultyNames[g.run.difficulty]),x-232,y-195,16,pale);
 text("RUN OVER",x-282,y-105,87,paper,2);
 text("DEFEATED BY",x-280,y-70,14,coral);
 d.label(id<0?"Wildlife":wildlife[id].name,x-280,y-37,27,335,paper);
 if(id>=0&&g.resultPortrait){
  float a=x+110,b=y-221,side=175,u=x+197.5f,v=b+side*.5f;
  d.orb(u,v,94,0xff493b35,ink);
  // The studio pass is square. UVs 12..13 select the circular crop.
  quad({a,b,12,1,paper},{a+side,b,13,1,paper},
       {a+side,b+side,13,0,paper},{a,b+side,12,0,paper});
  for(int k=0;k<4;k++)d.arc(u,v,91,2.5f,k*90+5,80,coral);
  for(int k=0;k<4;k++)d.stroke(u,v,90,98,k*90,3,paper);
  d.label(wildlife[id].strike,u,y-20,16,208,coral,1,1);
 }
 d.edge(x-280,y-7,x+280,alpha(coral,185),0x27ffffff);
 int t=g.run.cycle()/tickRate;
 char time[48];snprintf(time,sizeof time,"%02d:%02d",t/60,t%60);
 for(int i=0;i<3;i++){
  float a=x-280+195*i;
  if(i)rect(a-26,y+14,1,64,0x42c6c1b9);
  text(i==0?"DAYS SURVIVED":i==1?"FINAL DAY":"KILLS",a,y+28,14,pale);
  text(i==0?std::to_string(g.run.days()):i==1?string(time):std::to_string(g.fauna.kills),a,y+73,40,paper,2);
 }
 if(g.newRecord&&g.saveFailed&&g.prefs.pendingRecord(g.run.difficulty)){
  // Later attempts continue in the background and restore the usual badge.
  d.plate(x-41,y-214,x+95,y-186,7,0xff413328,0xff2e241a);
  text("BEST NOT SAVED",x+27,y-195,14,coral,1,1);
 }else if(g.newRecord){
  d.plate(x-16,y-214,x+91,y-186,7,0xff29423c,0xff172c29);
  text("NEW BEST",x+37,y-195,14,mint,1,1);
 }else if(!g.run.ranked){
  // Custom clock, timescale or body size at some point in this run, or
  // too long on the roof where no hunter could follow.
  d.plate(x-16,y-214,x+91,y-186,7,0xff413328,0xff2e241a);
  text("UNRANKED",x+37,y-195,14,pale,1,1);
 }
 for(int i=0;i<2;i++){
  float a=x-280+i*288;
  bool on=g.row==i;
  d.plate(a,y+102,a+272,y+161,14,on?coral:0xff413328,on?0xff6857fe:0xff2e241a);
  text(i?"Main menu":"Try again",a+136,y+139,21,on?ink:paper,1,1);
 }
 text("Enter   Select      /      Esc   Main menu",x,y+197,15,pale,1,1);
}
