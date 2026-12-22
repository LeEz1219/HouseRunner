#include "game.hpp"
#include "insignia.hpp"

// Active effects belong to the equipped class. Recovery belongs to the
// player, so changing hero during a Survival run cannot bypass the timer.
void Game::endTrait(){
 if(m.endPhase()){
  r.seq=0;
  popup("Phase ended    /    Returned to clear space");
 }
 m.zoomies=false;
 fauna.guarded=fauna.cloaked=d.empowered=false;
 traitLeft=0;
}

void Game::useTrait(){
 if(page!=Play||traitCooldown>0)return;
 qualify();
 const auto& hero=roster[prefs.model];
 const int cls=hero.classId;
 const auto& trait=heroClasses[cls];
 if(traitLeft&&cls!=GhostClass)endTrait();
 traitLeft=trait.duration*tickRate;
 traitCooldown=run.survival?trait.cooldown*tickRate:0;
 traitTotal=traitCooldown;
 if(cls==KaijuClass)d.empowered=true;
 if(cls==CthulhuClass){
  int stopped=0;
  if(fauna.enabled)for(int i=0;i<speciesCount;i++){
   auto& a=fauna.actors[i];
   if(!a.hp||len(fauna.center(i)-m.pose.center)>.32f*m.size||
      fauna.blocked(m.pose.center,fauna.center(i)))continue;
   ++stopped;
   fauna.enter(i,Critter::Hurt);
   a.dread=float(trait.duration);
   a.hop=0;a.visible=a.heard=false;
  }
  fauna.heal(10*stopped,true);
 }
 if(cls==FantasyClass){
  fauna.heal(35,true);
  run.skills.fuel=Abilities::capacity;run.skills.depleted=false;
 }
 if(cls==MarineClass||cls==GhostClass)fauna.guarded=true;
 if(cls==AlienClass){
  // The newest input wins. A shot still waiting would break the Veil.
  secondaryQueued=false;
  fauna.cloaked=true;fauna.noise=0;
  fauna.director.trail={};fauna.director.next=0;
  fauna.director.hasSector=fauna.director.needsScout=false;
  fauna.director.heading={};fauna.director.habit=0;
  for(int i=0;i<speciesCount;i++){
   auto& a=fauna.actors[i];
   if(!a.hp)continue;
   a.visible=a.heard=false;a.seen=a.report=0;
   a.track={};a.sense=0;
   if(a.state==Critter::Chase||a.state==Critter::Attack||
      a.state==Critter::Alert||a.state==Critter::Recover||a.state==Critter::Search)fauna.enter(i,Critter::Return);
  }
  danger=dangerHold=0;
 }
 if(cls==GhostClass)m.beginPhase();
 if(cls==PetClass){m.zoomies=true;fauna.stun=0;}
 d.traitEffect(cls,m.pose.center,m.size,hero.accent);
 audio.trait(prefs.model);
}
void Game::tickTrait(){
 if(traitCooldown>0)--traitCooldown;
 if(!traitLeft)return;
 if(activeTrait(RobotClass)){
  // Two extra steps per tick on weapons and passive jet recharge.
  for(int i=0;i<2;i++){
   run.skills.tick();
   if(!m.flying&&run.survival){
    bool empty=run.skills.depleted;
    run.skills.power(false,false,false);
    if(empty&&!run.skills.depleted)audio.event(Audio::Recharge);
   }
  }
 }
 if(m.zoomies)fauna.stun=0;
 if(!--traitLeft)endTrait();
}
void Game::applyTraitArt(){
 float elapsed=traitLeft?heroClasses[roster[prefs.model].classId].duration-float(traitLeft)/tickRate:-1.f;
 if(traitLeft&&(activeTrait(GhostClass)||activeTrait(AlienClass))){
  const V tint=activeTrait(GhostClass)?V{.30f,.90f,1.f}:V{.6f,.98f,.47f};
  for(auto& part:beast.parts){
   float f=.30f+.21f*std::sin(elapsed*8+dot(part.center-beast.root,beast.up)*1280);
   part.color=mix(part.color,tint,f);
  }
 }
 Insignia::apply(beast,elapsed,ultimatePose>0?1.f-float(ultimatePose)/tickRate:-1.f);
}
