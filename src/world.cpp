#include "world.hpp"

bool World::equip(int who,int scale,int box,bool start){
 if(who<0||who>=heroCount||scale<50||scale>200||box<75||box>125)return false;
 const float body=scale*.01f,reach=.00345f*scale*.01f*box*.01f;
 const bool leave=m.phasing&&(!start||who!=hero);
 // Test the spot Phase walk would return to before giving up the trait.
 if(!m.fits(body,reach,leave?m.phaseReturn():m.pose.center)){
  on({Signal::NoRoom});return false;
 }
 if(leave)endTrait();
 if(!m.resize(body,reach))return false;
 if(who!=hero)endTrait();
 hero=who;bodySize=scale;hitbox=box;
 ultimatePose=0;m.pose.attack=m.pose.charge=vertical=0;
 heavy=charging=primaryQueued=secondaryQueued=false;
 return true;
}
void World::start(bool live,int tier,uint32_t seed,const CycleSettings& clock){
 endTrait();ultimatePose=0;traitCooldown=traitTotal=0;
 run.start(live,tier,seed^0xadd409b5u,clock);over=false;
 flightBlend=vertical=0;rate=1;windTicks=0;
 releaseControls();charging=false;
 d.repair();m.travel(initialLocation);
 fauna.start(tier,seed);fauna.enabled=live;
 if(live){fauna.morning(run.clock.seconds[0]);survivalLight();}
 else{mode=explorationLight;fauna.daylightBlend=-1;}
}
void World::stop(){
 endTrait();ultimatePose=0;traitCooldown=0;
 run.survival=over=false;fauna.enabled=false;
 mode=explorationLight;fauna.daylightBlend=-1;
 d.repair();m.travel(initialLocation);
}
void World::moveTo(int spot){
 endTrait();traitCooldown=0;ultimatePose=0;
 releaseControls();flightBlend=0;charging=false;run.skills.refresh();
 m.travel(spot);fauna.onTravel();on({Signal::Travel,spot});
}
void World::survivalLight(){
 const int phase=run.phase();
 const bool changed=mode!=phase;
 fauna.updatePacing(phase,float(run.cycle())/tickRate);
 mode=phase;fauna.daylightBlend=run.dusk();
 on({Signal::Light,changed});
}

void World::releaseControls(){
 jump=jumpDown=allowThrust=queuedJump=tapPrimed=hoverDown=false;
 primaryQueued=secondaryQueued=false;primaryHeld=0;
 lastTap=0;pressedFor=0;
}
void World::jumpKey(bool down,unsigned now){
 if(!down){jumpDown=allowThrust=false;pressedFor=0;return;}
 if(jumpDown)return;
 // Event timestamps preserve double taps batched into a single rendered frame.
 const bool second=tapPrimed&&unsigned(now-lastTap)<=320;
 lastTap=now;tapPrimed=!second;
 jumpDown=true;allowThrust=second;pressedFor=0;
 if(m.pose.grounded||second){
  if(jump)queuedJump=second;
  jump=true;
 }
}
void World::toggleGrip(){
 if(m.flying)return;
 m.toggleGrip();on({Signal::Grip});
}
void World::primary(int button,bool down){
 primaryHeld=down?primaryHeld|button:primaryHeld&~button;
 if(down&&!charging){
  if(run.skills.primary)primaryQueued=true;
  else{charging=true;windTicks=0;}
 }
 if(!down&&!primaryHeld){
  primaryQueued=false;
  if(charging)attack(false);
 }
}
void World::secondary(){
 if(!run.skills.secondary)attack(true);
 else secondaryQueued=run.skills.secondary<=secondaryBuffer;
}

void World::qualify(){
 if(rate!=1||!standardBody())run.ranked=false;
}
void World::checkReach(){
 if(!run.ranked||m.pose.center.z<=Navigation::roofline){run.stranded=false;return;}
 if(run.ticks%(tickRate/2)==0){
  const bool before=run.stranded;
  run.stranded=!fauna.follows(m.pose.center);
  if(run.stranded&&!before)on({Signal::Stranded});
 }
 if(run.stranded&&++run.outside>=outsideTicks){
  run.ranked=false;on({Signal::Unranked});
 }
}
void World::impacts(int count,int serial){
 if(d.impactCount!=count)on({Signal::Impact,d.serial!=serial});
}
void World::refreshOnKill(int before){
 if(run.survival&&fauna.kills>before){
  fauna.heal(balance::levels[run.difficulty].killHeal*(fauna.kills-before));
  run.skills.refresh();traitCooldown=0;on({Signal::Kill});
 }
}
void World::attack(bool secondary){
 // Input events act between steps, so a hit must settle its own eligibility.
 qualify();
 if(secondary)secondaryQueued=false;
 if(activeTrait(AlienClass))endTrait();
 int count=d.impactCount,serial=d.serial;
 auto& p=m.pose;const int kills=fauna.kills;
 fauna.alarm(p.center);d.attack(hero,secondary,m.camera,p,m.size,m.radius);
 impacts(count,serial);
 heavy=secondary;on({Signal::Attack,secondary});
 if(run.survival){
  if(secondary)run.skills.secondary=secondaryTicks;else run.skills.primary=primaryTicks;
 }
 refreshOnKill(kills);
 p.attack=1;p.charge=0;charging=false;
}
void World::ultimate(){
 if(run.skills.ultimate)return;
 qualify();
 if(activeTrait(AlienClass))endTrait();
 const int kills=fauna.kills,serial=d.serial,count=d.impactCount;
 fauna.alarm(m.pose.center);
 d.ultimate(hero,m.camera,m.pose,m.size,m.radius);
 impacts(count,serial);
 ultimatePose=tickRate;heavy=true;on({Signal::Ultimate});
 m.pose.attack=1;
 charging=primaryQueued=false;m.pose.charge=0;
 if(run.survival)run.skills.ultimate=ultimateTicks;
 refreshOnKill(kills);
}
void World::queuedAttacks(){
 // Runs ahead of the step, where an exactly timed press would take effect.
 if(secondaryQueued&&!run.skills.secondary)attack(true);
 if(primaryQueued&&!run.skills.primary){primaryQueued=false;charging=true;windTicks=0;}
}
bool World::step(float dt,float walk,float strafe,bool sprint){
 auto& p=m.pose;
 queuedAttacks();
 // A single simulated step, attack or trait at another speed or body size
 // disqualifies the run. Settings changed and restored while paused do not.
 qualify();
 on({Signal::Step,0,dt});
 if(ultimatePose>0)--ultimatePose;
 ++run.ticks;run.skills.tick();
 if(run.scares.tick())on({Signal::Scare,run.scares.id});
 if(run.survival){
  if(run.cycle()==0){
   fauna.day=run.days()+1;fauna.morning(run.clock.seconds[0]);fauna.dawn();
   on({Signal::Day});
  }
  survivalLight();
 }
 p.attack=std::max(0.f,p.attack-dt/(heavy?.48f:.36f));
 if(charging){
  const int full=int(std::ceil(roster[hero].wind*tickRate));
  windTicks=std::min(full,windTicks+(activeTrait(RobotClass)?2:1));p.charge=float(windTicks)/full;
 }

 if(allowThrust&&jumpDown)pressedFor+=dt/rate;
 const bool request=jumpDown&&allowThrust&&pressedFor>=.14f;
 const bool recharging=run.skills.depleted;
 const bool thrust=run.survival&&!activeTrait(FantasyClass)?run.skills.power(request,sprint,hoverDown):request;
 if(recharging&&!run.skills.depleted)on({Signal::Recharged});
 if(jump&&!thrust&&m.canJump())on({Signal::Jump,!p.grounded});
 if(run.skills.depleted)allowThrust=false;
 float z=p.center.z;
 float factor=fauna.enabled&&fauna.stun>0&&!m.zoomies?.42f:1.f;
 m.step(dt,walk*factor,strafe*factor,sprint,jump,thrust,hoverDown);
 jump=queuedJump;queuedJump=false;
 flightBlend=clamp(flightBlend+dt*(m.flying?7.5f:-10.f),0.f,1.f);
 if(p.grounded)flightBlend=0;
 vertical=(p.center.z-z)/dt;
 int count=d.impactCount,serial=d.serial;
 int kills=fauna.kills;d.step(dt);impacts(count,serial);refreshOnKill(kills);
 const int priorHealth=fauna.health;
 fauna.step(dt,mode);
 tickTrait();
 checkReach();
 if(fauna.health>0){
  if(priorHealth>30&&fauna.health<=30)on({Signal::Critical});
  return true;
 }
 if(run.survival){
  over=true;on({Signal::Defeat});
 }else{
  const int slayer=fauna.slayer;
  moveTo(m.location);on({Signal::Downed,slayer});
 }
 return false;
}
