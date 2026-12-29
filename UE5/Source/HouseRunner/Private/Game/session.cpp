#include "game.hpp"
#include <chrono>

void Game::beginRun(bool live,int tier,uint32_t seed){
 if(!seed)seed=uint32_t(std::chrono::steady_clock::now().time_since_epoch().count())|1U;
 start(live,tier,seed,prefs.cycle);
 aimDrag=-1;calmTime=age=dtBank=0;newRecord=false;
 danger=dangerHold=0;intro=true;introSeconds=0;
 audio.scare(-1);
 r.impact={};r.flare={};r.seq=0;
 for(auto& b:r.breaches)b={};
 if(!live)r.daylightBlend=-1;
 change(Play);audio.event(Audio::RunStart);
 popup(live?"Survive until dawn    /    "+key(ClassTrait)+"   "+heroClasses[roster[prefs.model].classId].trait:"Double-tap and hold "+key(Jump)+" to fly");
}

// Back to the carousel. The spawn is restored before it fits another hero.
void Game::returnToTitle(){
 stop();audio.scare(-1);
 r.daylightBlend=-1;r.fauna.clear();r.webs.clear();r.strikes.clear();
 titleSeconds=titleSeconds<titleA?titleA:0.f;
 change(Title);
}

// How the game presents what the simulation reports.
void Game::on(const Signal& s){
 switch(s.kind){
  case Signal::Step:age+=s.seconds;noticeTime-=s.seconds;break;
  case Signal::Light:
   if(s.value){calmTime=0;r.seq=0;audio.event(Audio::Light);}
   r.daylightBlend=fauna.daylightBlend;break;
  case Signal::Day:popup("Day "+std::to_string(fauna.day)+"    /    Dawn recovery");break;
  case Signal::Scare:audio.scare(s.value);break;
  case Signal::Jump:audio.jump(hero,s.value);break;
  case Signal::Recharged:audio.event(Audio::Recharge);break;
  case Signal::Grip:audio.grip(hero,m.grip);break;
  case Signal::Attack:audio.attack(hero,s.value,m.pose.charge);beast.secondary=heavy;break;
  case Signal::Ultimate:audio.ultimate(hero);beast.secondary=heavy;break;
  case Signal::Trait:
   if(s.value==AlienClass)danger=dangerHold=0;
   audio.trait(hero);break;
  case Signal::PhaseWalkEnd:r.seq=0;popup("Phase ended    /    Returned to clear space");break;
  case Signal::Impact:
   r.impact={d.impactPoint,1.12f};
   if(s.value){
    audio.impact(Audio::Break,d.impactPoint.x,d.impactPoint.y,d.impactPoint.z,len(d.impactPoint-m.pose.center));
    breach(d.impactPoint,d.impactRadius);
   }
   break;
  case Signal::Kill:audio.event(Audio::Kill);popup("Kill    /    Abilities and flight recharged");break;
  case Signal::Critical:audio.event(Audio::Critical);break;
  case Signal::Travel:
   aimDrag=-1;dtBank=0;r.seq=0;
   audio.event(Audio::Travel);popup(places[s.value]);break;
  case Signal::NoRoom:popup("Too little clearance. Move into open space to grow.");break;
  case Signal::Stranded:popup("Time out of the hunters' reach adds up across the run.");noticeTime=4;break;
  case Signal::Unranked:popup("Out of reach for too long. This run is unranked.");noticeTime=4;break;
  case Signal::Downed:
   popup(std::string(s.value>=0?wildlife[s.value].name:"Wildlife")+" defeated you. Back at "+places[m.location]);break;
  case Signal::Defeat:{
   int& best=prefs.records[run.difficulty];
   newRecord=run.ranked&&run.ticks/tickRate>best;
   if(newRecord){best=int(run.ticks/tickRate);flushSettings();}
   audio.scare(-1);change(GameOver);
  }
 }
}

void Game::toggleNVG(){
 prefs.greenNVG=!prefs.greenNVG;
 r.greenNVG=prefs.greenNVG;r.seq=0;saveSettings();
 if(page==Play)popup(prefs.greenNVG?"Green phosphor":"White phosphor");
}
