#include "game.hpp"
#include "insignia.hpp"
#include <cctype>
using std::string;
void Game::change(Page p){
 const Page prior=page;
 endSlide();
 screens[prior]->leave(*this);
 if(p!=Play){
  resetGesture();charging=false;m.pose.charge=0;noticeTime=0;
  // A one-shot fanfare ends on leaving gameplay. Map and console freeze
  // the simulation while the audio thread continues to advance.
  intro=false;
 }
 dragging=false;row=0;
 screens[p]->enter(*this,prior);
 page=p;captured=page==Play;
 if(p==GameOver)audio.event(Audio::GameOver);
 else if(p==Title&&(prior==Play||prior==GameOver))audio.event(Audio::Title);
 else if(p==Play&&intro)return; // beginRun owns the start cue
 else if(p==Play||p==Title||prior==ScareGuide)audio.event(Audio::Back);
 else if(p!=prior)audio.event(Audio::Confirm);
}
void Game::travel(int i){
 if(i<0||i>=9)return;
 if(run.survival)popup("Travel is disabled in Survival");
 else moveTo(i);
}
void Game::repair(){
 if(run.survival){popup("Repair is available in Exploration");return;}
 d.repair();fauna.reset();r.impact={};r.flare={};
 for(auto& b:r.breaches)b={};
 travel(m.location);popup("Apartment restored");
}
void Game::light(int i){
 if(i<0||i>2)return;
 if(run.survival){
  if(i==2)toggleNVG();else popup("The survival clock controls the lights");
  return;
 }
 explorationLight=mode=i;audio.event(Audio::Light);popup(lights[i]);
}
void Game::quality(int i){
 r.quality=i;r.seq=0;popup(tiers[i]);saveSettings();
}
// Light the edges of a new hole. The renderer keeps the last eight.
void Game::breach(V point,float radius){
 for(int i=7;i>0;--i)r.breaches[i]=r.breaches[i-1];
 r.breaches[0]={point,radius*1.27f};
}
void Game::fire(float radius,bool stomp){
 auto& p=m.pose;
 d.muzzle=p.center+(p.up+p.facing)*(.0045f*m.size);
 Hit hit=stomp?Hit{-1,p.center-p.up*m.radius,p.up,0}:d.targetRay(m.camera.eye,m.camera.forward,10);
 int before=d.removed;
 fauna.alarm(p.center);d.fire(hit,radius,stomp);
 if(d.removed!=before)breach(hit.point,radius);
 r.impact={hit.point,stomp?.85f:1.4f};
 const auto soundId=stomp?Audio::Stomp:Audio::Blast;
 if(stomp||hit.piece>=0||hit.foe>=0)audio.impact(soundId,hit.point.x,hit.point.y,hit.point.z,len(hit.point-p.center));
 else audio.event(soundId);
 charging=false;p.charge=0;p.attack=1;
}
void Game::tick(float dt,float walk,float strafe,bool sprint){
 if(page!=Play)return;
 if(step(dt,walk,strafe,sprint))updateDanger();
 r.impact.w=std::max(0.f,r.impact.w-6*dt);
}
void Game::animate(float dt){
 auto& p=m.pose;
 float clear=m.ray(p.center,-p.facing,.016f*m.size).distance/m.size;
 beast.flight=flightBlend;beast.hover=m.hovering;
 beast.update(p,dt,clear,vertical/m.size);
 applyTraitArt();
 r.flare={p.center+(p.up+p.facing)*(.0045f*m.size),.37f*p.charge+.14f*p.attack};
}
void Game::applyTraitArt(){
 float traitAge=traitLeft?heroClasses[roster[prefs.model].classId].duration-float(traitLeft)/tickRate:-1.f;
 if(traitLeft&&(activeTrait(GhostClass)||activeTrait(AlienClass))){
  const V tint=activeTrait(GhostClass)?V{.30f,.90f,1.f}:V{.6f,.98f,.47f};
  for(auto& part:beast.parts){
   float f=.30f+.21f*std::sin(traitAge*8+dot(part.center-beast.root,beast.up)*1280);
   part.color=mix(part.color,tint,f);
  }
 }
 Insignia::apply(beast,traitAge,ultimatePose>0?1.f-float(ultimatePose)/tickRate:-1.f);
}
void Game::settleSettings(float dt){
 if(!unsaved||page==Play)return;
 saveDelay-=dt;
 if(saveDelay<=0)flushSettings(saveFailed);
}
bool Game::flushSettings(bool quiet){
 if(!persist){unsaved=false;return true;}
 prefs.quality=r.quality;prefs.fullscreen=fullscreen;prefs.vsync=vsync;prefs.stats=stats;
 prefs.mute=muted.load();prefs.blur=r.aperture!=0;
 const bool pendingBest=newRecord&&prefs.pendingRecord(run.difficulty);
 int priorRecords[3]{};
 unsaved=saveFailed=!prefs.saveChanges(priorRecords);
 // A record set while the profile was unavailable may already be beaten.
 if(pendingBest&&priorRecords[run.difficulty]>=run.ticks/tickRate)newRecord=false;
 if(!saveFailed)return true;
 saveDelay=saveRetry;
 if(!quiet)popup("Unable to save preferences. Trying again.");
 return false;
}
bool Game::equip(int who,int scale,int box,bool start){
 if(!World::equip(who,scale,box,start))return false;
 if(who!=prefs.model)calmTime=0;
 prefs.model=who;prefs.size=scale;prefs.hitbox=box;
 beast.size=m.size;beast.radius=m.radius;beast.model=who;beast.secondary=heavy;r.seq=0;
 if(!start){
  change(front?Title:Play);popup(roster[who].name);saveSettings();
 }
 return true;
}
void Game::choose(int index){
 audio.previewHero(-1,0);
 candidate=(index+heroCount)%heroCount;previewTrait=0;yaw=candidate==1?-.58f:.58f;previewAge=previewAttack=0;
 preview=Beast{};preview.model=candidate;
}
void Game::sampleHero(int action){
 soundChoice=(action+int(std::size(heroSounds)))%int(std::size(heroSounds));
 previewTrait=soundChoice==HeroAudio::Trait?2.f:0;
 preview.secondary=soundChoice==1||soundChoice==2;
 previewAttack=soundChoice==0?1.3f:soundChoice==2?1.f:(preview.secondary||soundChoice==10)?.6f:0;
 if(soundChoice==6||soundChoice==7)previewFlight=true;
 audio.previewHero(candidate,soundChoice);
}
void Game::togglePreviewFlight(){
 previewFlight=!previewFlight;
 if(previewFlight)sampleHero(6);
 else audio.previewHero(-1,0);
}
void Game::posePreview(float dt){
 previewAge+=dt;
 previewAttack=std::max(0.f,previewAttack-dt);
 Pose p{{0,0,.00345f},{0,1,0},{0,0,1},0,0,0,true};
 preview.flight=clamp(preview.flight+(previewFlight?1:-1)*dt*5,0,1);
 preview.hover=previewFlight&&soundChoice!=6;p.grounded=preview.flight==0;
 if(!preview.secondary&&previewAttack>.6f)p.charge=clamp((1.3f-previewAttack)/.7f,0,1);
 else p.attack=clamp(previewAttack/(soundChoice==2?1.f:.6f),0,1);
 preview.update(p,dt);
 previewTrait=std::max(0.f,previewTrait-dt);
 Insignia::apply(preview,previewTrait>0?2.f-previewTrait:-1.f,
                 soundChoice==2&&previewAttack>0?1.f-previewAttack:-1.f);
}
void Game::apartment(float dt,int width,int height){
 animate(dt);
 r.fauna.clear();r.strikes.clear();r.webs.clear();
 if(fauna.enabled)for(int i=0;i<speciesCount;i++){
  const auto& a=fauna.actors[i];
  if(!a.hp&&a.age>=a.delay)continue;
  if((i==9||i==10||i==27)&&a.drop<=0)
   r.webs.push_back({i,0,0,wildlife[i].length,0,a.home});
  // The silk line and tongue extend toward the point acquired at windup.
  // Use that same point on a miss, so a successful dodge stays legible.
  if((i==9||i==18)&&a.state==Critter::Attack&&a.phase>.31f&&a.phase<.86f){
   float t=clamp(std::min((a.phase-.31f)/.25f,(.86f-a.phase)/.3f),0,1);
   V mouth=fauna.center(i)+a.forward*(.41f*wildlife[i].length);
   V delta=a.aim-mouth;
   V rod=unit(delta)*(.5f*m.ray(mouth,delta,len(delta)*t).distance);
   V side=unit(cross(rod,V{0,0,1})),normal=unit(cross(rod,side));
   float strandWidth=i==9?.000135f:.00074f;
   if(len(rod)>.00001f)r.strikes.push_back({mouth+rod,rod,side*strandWidth,normal*strandWidth,
       i==9?V{.72f,.91f,1.f}:V{1,.31f,.42f},.41f});
  }
  r.fauna.push_back({i,a.clip,a.phase,wildlife[i].length,a.yaw,a.feet+V{0,0,a.hop},a.climb.tilt});
 }
 r.render(m.camera,beast,d,m.pose.grounded,mode,age,width,height);
}
void Screen::scene(Game& g,float,int width,int height){g.apartment(0,width,height);}
void Game::paint(UI& ui,float dt,int width,int height){
 r.greenNVG=prefs.greenNVG;
 screen().scene(*this,dt,width,height);
 if(page!=Play)noticeTime-=dt;
 ui.draw(*this,width,height);
}
void Game::command(string s){
 for(char& c:s)c=std::tolower((unsigned char)c);
 std::istringstream in(s);string cmd,arg;in>>cmd;
 const bool prefixed=cmd.rfind("hr",0)==0; // HRBlast takes millimetres
 if(prefixed)cmd.erase(0,2);
 auto number=[&](float& x){return bool(in>>x)&&std::isfinite(x);};
 float f=0;
 if(cmd=="help"){
  output("stats   |   fps on/off   |   pos   |   status   |   locations   |   goto 1..9   |   respawn   |   repair");
  output("light bright/theater/nvg   |   quality performance/balanced/high   |   exposure -6..6");
  output("blast 0.18 (m)   |   HRBlast 180 (mm)   |   timescale 0.1..2   |   sensitivity 0.1..4   |   music / sfx / scares 0..100");
  output("fauna   |   fauna on/off/reset   |   guide 1..40   |   scare 1..30   |   phosphor");
  output("director [on/off]   |   hud on/off   |   clear   |   resume   |   quit     -     Use Up / Down for history.");
  return;
 }
 if(cmd=="quit"){playing=false;return;}
 if(cmd=="clear"){console.log.clear();return;}
 if(cmd=="resume"){change(Play);return;}
 if(cmd=="locations"){
  output("1 Living room    2 Coffee table    3 Sofa passage    4 Plant cart    5 Work desk");
  output("6 TV console    7 Espresso bar    8 Kitchen    9 Pantry");return;
 }
 if(cmd=="status"||cmd=="pos"||cmd=="stats"){
  V p=m.pose.center;char b[128];
  snprintf(b,sizeof b,"XYZ   %.5f   %.5f   %.5f m     /   %.1f mm/s     /   %s",p.x,p.y,p.z,m.pose.speed*1000,lights[mode]);output(b);
  snprintf(b,sizeof b,"%d destroyed assemblies   /   %d removed pieces   /   %d intact source triangles",d.broken,d.removed,r.tris);output(b);return;
 }
 if(cmd=="phosphor"){toggleNVG();output(prefs.greenNVG?"Green phosphor":"White phosphor");return;}
 if(cmd=="scare"){
  int id=0;
  if(!(in>>id)||id<1||id>30){output("Use scare 1..30.");return;}
  run.scares.id=id-1;run.scares.remaining=ScareTrack::duration;
  audio.scare(id-1);change(Play);return;
 }
 if(run.survival&&(cmd=="blast"||cmd=="repair"||cmd=="respawn"||cmd=="goto"||cmd=="travel")){
  output("Available in Exploration only.");return;
 }
 if(cmd=="director"){
  in>>arg;
  if(arg=="on"||arg=="off")directorHud=arg=="on";
  else if(!arg.empty()){output("Use director, director on or director off.");return;}
  if(!run.survival){output(string("Director overlay ")+(directorHud?"on":"off")+"    /    Start Survival for live data.");return;}
  const auto& ai=fauna.director;
  const auto& huntStats=fauna.pace.stats;
  char b[128];
  snprintf(b,sizeof b,"Director %s   |   Menace %.0f   |   Current lull %.1f s   |   Longest %.1f s",
           directorHud?"on":"off",ai.menace,fauna.pace.sinceContact,huntStats.longGap);output(b);
  snprintf(b,sizeof b,"Radio %d   |   No detection %d   |   Orders %d   |   Withdrawals %d",
           huntStats.remoteCalls,huntStats.unsensedCalls,huntStats.remoteOrders,ai.withdrawals);output(b);
  snprintf(b,sizeof b,"Routes %d   |   Replans %d   |   Reassignments %d   |   Chases %d",
           huntStats.routes,huntStats.replans,huntStats.reroutes,huntStats.hunts);output(b);return;
 }
 if(cmd=="fauna"){
  in>>arg;
  if(!arg.empty()&&run.survival){output("Survival controls the population.");return;}
  if(arg=="on"||arg=="off"){fauna.enabled=arg=="on";fauna.onTravel();}
  else if(arg=="reset"){repair();fauna.enabled=true;}
  else if(!arg.empty()){output("Use fauna, fauna on, fauna off or fauna reset.");return;}
  output(string(fauna.enabled?"Fauna active":"Fauna paused and hidden")+"   /   "+std::to_string(fauna.health)+" HP   /   "+std::to_string(fauna.kills)+" defeated");
  for(int i=0;i<speciesCount;i++){
   const auto& a=fauna.actors[i];
   if(!a.spawned||len(a.feet-m.pose.center)>.55f)continue;
   char msg[128];snprintf(msg,sizeof msg,"%02d    %s    /    %s    /    %d HP    /    %.0f mm",i+1,wildlife[i].name,behaviorNames[a.state],a.hp,len(a.feet-m.pose.center)*1000);
   output(msg);
  }
  return;
 }
 if(cmd=="guide"){
  int id=0;if(!(in>>id)||id<1||id>speciesCount){output("Use guide 1..40.");return;}
  guide.specimen=id-1;change(Guide);return;
 }
 if(cmd=="repair")repair();
 else if(cmd=="respawn")travel(m.location);
 else if(cmd=="goto"||cmd=="travel"){
  std::getline(in>>std::ws,arg);int i=0;
  for(;i<9;i++){string name=places[i];for(char& c:name)c=std::tolower((unsigned char)c);if(name==arg||arg==std::to_string(i+1))break;}
  if(i==9){output("Use locations for a list of destinations.");return;}
  travel(i);
 }else if(cmd=="light"||cmd=="quality"){
  in>>arg;int i=0;
  for(;i<3;i++){string key=cmd=="light"?lights[i]:tiers[i];for(char& c:key)c=std::tolower((unsigned char)c);
   if(key==arg||arg==std::to_string(i+1)||(cmd=="light"&&i==2&&arg=="nvg"))break;}
  if(i==3){output("Invalid preset. Use 1, 2 or 3.");return;}
  if(cmd=="light")light(i);else quality(i);
 }else if(cmd=="hud"||cmd=="hudmode"||cmd=="fps"||cmd=="stat"){
  in>>arg;
  if(arg!="0"&&arg!="1"&&arg!="on"&&arg!="off"&&arg!="fps"){output("Specify on or off.");return;}
  (cmd=="hud"||cmd=="hudmode"?hud:stats)=arg!="0"&&arg!="off";
 }else if(cmd=="exposure"&&number(f))r.exposure=clamp(f,-6,6);
 else if(cmd=="timescale"&&number(f)){
  rate=clamp(f,.1f,2);
  if(run.survival&&rate!=1)output("Survival records are off for this run if play resumes at this speed.");
 }
 else if(cmd=="sensitivity"&&number(f)){prefs.sensitivity=int(std::lround(100*clamp(f,.1f,4)));saveSettings();}
 else if((cmd=="music"||cmd=="sfx"||cmd=="scares")&&number(f)){
  prefs.slider(cmd=="music"?1:cmd=="sfx"?2:3)=int(std::lround(clamp(f,0,100)));
  saveSettings();
 }
 else if(cmd=="blast"&&number(f))fire(clamp(f*(prefixed?.001f:1.f),.005f,1.6f),false);
 else{output("Unknown command or invalid arguments. Type help.");return;}
 output("OK");
}
