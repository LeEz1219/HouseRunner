#include "game.hpp"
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
