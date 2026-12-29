#include "game.hpp"

// Keep all spatial decisions on the simulation thread. The mixer only sees
// changes in the selected score and discrete SFX events.
int Game::pressure(){
 if(!fauna.enabled||fauna.grace>0||fauna.health<=0)return 0;
 std::array<V,speciesCount> bearings;
 int count=0;
 for(int i=0;i<speciesCount;++i){
  const auto& a=fauna.actors[i];
  if(a.hp<=0||a.drop>0)continue;
  if(a.state!=Critter::Attack&&a.state!=Critter::Recover&&
     !(a.state==Critter::Chase&&a.visible))continue;
  const V offset=fauna.center(i)-m.pose.center;
  if(dot(offset,offset)>.42f*.42f||fauna.blocked(m.pose.center,fauna.center(i)))continue;
  // Two pursuers in the same doorway still count as a chase. On a wall,
  // the plane of the feet changes. Use the player's current surface normal.
  V b=unit(offset-m.pose.up*dot(offset,m.pose.up),{});
  for(int k=0;k<count;k++)if(dot(bearings[k],b)<-.26f)return 2;
  bearings[count++]=b;
 }
 return count?1:0;
}

void Game::updateDanger(){
 // Sample at 20 Hz. Escalation is immediate. Brief hit-stun, attack
 // recovery or a momentary loss of sight shouldn't restart the track.
 if(run.ticks%6)return;
 int level=pressure();
 if(level>=danger)dangerHold=level==2?30:55;
 else if(dangerHold>0&&--dangerHold)return;
 if(level==danger)return;
 if(level>danger)audio.event(level==2?Audio::Surrounded:Audio::Chase);
 else if(!level)audio.event(Audio::Clear);
 danger=level;
 if(level)intro=false;
 dangerHold=level==2?30:55;
}

int Game::musicScene(float dt){
 static_assert(heroCount==Score::themeCount);
 if(page==GameOver)return 9;
 if(page==Cast)return Score::firstTheme+candidate;
 if(page==Title){
  titleSeconds+=dt;
  // One 16-bar chorus of each arrangement.
  if(titleSeconds>=titleA+titleB)titleSeconds=std::fmod(titleSeconds,titleA+titleB);
  return titleSeconds<titleA?0:10;
 }
 if(page!=Play&&page!=Map&&page!=Console)return 5;
 if(danger)return danger==2?8:7;
 if(intro){
  introSeconds+=dt;
  if(run.ticks<8*tickRate&&introSeconds<8)return 6;
  intro=false;
 }
 const int bed=run.survival?2+run.phase():1;
 const int theme=Score::firstTheme+prefs.model;
 // In calm play follow 16 bars of room ambience with the hero's own
 // eight-bar phrase. Pursuit and settings suspend this clock.
 const float roomLength=64.f*60/Score::bpm[bed],songLength=32.f*60/Score::bpm[theme];
 if(page==Play)calmTime=std::fmod(calmTime+dt,roomLength+songLength);
 return calmTime>=roomLength?theme:bed;
}
