#include "game.hpp"
#include "insignia.hpp"
#include <cctype>
using std::string;
void Game::output(string s){
 if(log.size()>=12)log.erase(log.begin());
 log.push_back(s.substr(0,100));
}
void Game::guideClip(int id){
 clip=std::clamp(id,0,5);previewAge=0;
 const int sounds[]={0,0,1,0,2,3};
 audio.fauna.play(specimenId,sounds[clip],.025f,0,1.4f);
}
void Game::change(Page p){
 endSlide();
 if(page==Cast)audio.previewHero(-1,0);
 if(page==ScareGuide)previewScare(-1);
 audio.guidePreview.store(p==Guide);
 if(p==Guide){yaw=.95f;guideClip(clip);}
 if(p!=Play){resetGesture();charging=false;m.pose.charge=0;}
 if(p==SurvivalSetup){front=true;if(candidate!=prefs.model)choose(prefs.model);}
 if(p==Title){
  front=true;choose(prefs.model);previewFlight=true;
 }
 if(p==Play&&front){
  front=false;r.seq=0;popup("Double-tap and hold "+key(Jump)+" to fly");
 }
 if(p==Map)selected=m.location;
 dragging=false;binding=-1;row=p==SurvivalSetup?run.difficulty:p==Bindings?-4:0;
 if(p==Cast){previewFlight=false;choose(prefs.model);scaleChoice=prefs.size;boxChoice=prefs.hitbox;}
 if(p!=Play)noticeTime=0;
 if(page==Console)SDL_StopTextInput();
 if(p==Console){
  line.clear();cursor=history.size();
  if(log.empty()){output("HouseRunner    /    V" HR_VERSION "    +    OpenGL");command("help");}
  SDL_StartTextInput();
 }
 // A one-shot fanfare ends on leaving gameplay. Map and console freeze
 // the simulation while the audio thread continues to advance.
 if(p!=Play)intro=false;
 if(p==Title&&page!=Title)titleSeconds=titleSeconds<titleA?0.f:titleA;
 if(p==GameOver){resultPortrait=false;resultAge=0;}
 const Page prior=page;
 page=p;captured=page==Play&&SDL_SetRelativeMouseMode(1)==0;
 if(page!=Play)SDL_SetRelativeMouseMode(0);
 if(p==GameOver)audio.event(Audio::GameOver);
 else if(p==Title&&(prior==Play||prior==GameOver))audio.event(Audio::Title);
 else if(p==Play&&intro)return; // beginRun owns the start cue
 else if(p==Play||p==Title||prior==ScareGuide)audio.event(Audio::Back);
 else if(p!=prior)audio.event(Audio::Confirm);
}
void Game::travel(int i){
 if(i<0||i>=9)return;
 if(run.survival){popup("Travel is disabled in Survival");return;}
 endTrait();traitCooldown=0;ultimatePose=0;
 resetGesture();flightBlend=0;charging=false;run.skills.refresh();dtBank=0;
 m.travel(i);fauna.onTravel();r.seq=0;audio.event(Audio::Travel);popup(places[i]);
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
void Game::fire(float radius,bool stomp){
 auto& p=m.pose;
 d.muzzle=p.center+(p.up+p.facing)*(.0045f*m.size);
 Hit hit=stomp?Hit{-1,p.center-p.up*m.radius,p.up,0}:d.targetRay(m.camera.eye,m.camera.forward,10);
 int before=d.removed;
 fauna.alarm(p.center);d.fire(hit,radius,stomp);
 if(d.removed!=before){
  for(int i=7;i>0;--i)r.breaches[i]=r.breaches[i-1];
  r.breaches[0]={hit.point,radius*1.27f};
 }
 r.impact={hit.point,stomp?.85f:1.4f};
 audio.event(stomp?Audio::Stomp:Audio::Blast);
 charging=false;p.charge=0;p.attack=1;
}
void Game::impacts(int count,int serial){
 if(d.impactCount==count)return;
 r.impact={d.impactPoint,1.12f};
 if(d.serial!=serial){
  audio.event(Audio::Break);
  for(int i=7;i>0;--i)r.breaches[i]=r.breaches[i-1];
  r.breaches[0]={d.impactPoint,d.impactRadius*1.27f};
 }
}
void Game::qualify(){
 if(rate!=1||!standardBody())run.ranked=false;
}
void Game::checkReach(){
 if(!run.ranked||m.pose.center.z<=Navigation::roofline){run.stranded=false;return;}
 if(run.ticks%(tickRate/2)==0){
  const bool before=run.stranded;
  run.stranded=!fauna.follows(m.pose.center);
  if(run.stranded&&!before){
   popup("Time out of the hunters' reach adds up across the run.");
   noticeTime=4;
  }
 }
 if(run.stranded&&++run.outside>=outsideTicks){
  run.ranked=false;popup("Out of reach for too long. This run is unranked.");noticeTime=4;
 }
}
void Game::attack(bool secondary){
 // Input events act between steps, so a hit must settle its own eligibility.
 qualify();
 if(secondary)secondaryQueued=false;
 if(activeTrait(AlienClass))endTrait();
 int count=d.impactCount,serial=d.serial;
 auto& p=m.pose;int id=prefs.model;int kills=fauna.kills;
 fauna.alarm(p.center);d.attack(id,secondary,m.camera,p,m.size,m.radius);
 impacts(count,serial);
 audio.attack(id,secondary,p.charge);
 beast.secondary=secondary;
 if(run.survival){
  if(secondary)run.skills.secondary=secondaryTicks;else run.skills.primary=primaryTicks;
 }
 refreshOnKill(kills);
 p.attack=1;p.charge=0;charging=false;
}
void Game::queuedAttacks(){
 // Runs ahead of the step, where an exactly timed press would take effect.
 if(secondaryQueued&&!run.skills.secondary)attack(true);
 if(primaryQueued&&!run.skills.primary){primaryQueued=false;charging=true;windTicks=0;}
}
void Game::tick(float dt,float walk,float strafe,bool sprint){
 auto& p=m.pose;
 if(page!=Play)return;
 queuedAttacks();
 // A single simulated step, attack or trait at another speed or body size
 // disqualifies the run. Settings changed and restored while paused do not.
 qualify();
 if(ultimatePose>0)--ultimatePose;
 age+=dt;noticeTime-=dt;++run.ticks;run.skills.tick();
 if(run.scares.tick())audio.scare(run.scares.id);
 if(run.survival){
  if(run.cycle()==0){
   fauna.day=run.days()+1;fauna.morning(run.clock.seconds[0]);fauna.dawn();
   popup("Day "+std::to_string(fauna.day)+"    /    Dawn recovery");
  }
  survivalLight();
 }
 p.attack=std::max(0.f,p.attack-dt/(beast.secondary?.48f:.36f));
 if(charging){
  const int full=int(std::ceil(roster[prefs.model].wind*tickRate));
  windTicks=std::min(full,windTicks+(activeTrait(RobotClass)?2:1));p.charge=float(windTicks)/full;
 }

 if(allowThrust&&jumpDown)pressedFor+=dt/rate;
 const bool request=jumpDown&&allowThrust&&pressedFor>=.14f;
 const bool recharging=run.skills.depleted;
 const bool thrust=run.survival&&!activeTrait(FantasyClass)?run.skills.power(request,sprint,hoverDown):request;
 if(recharging&&!run.skills.depleted)audio.event(Audio::Recharge);
 if(jump&&!thrust&&m.canJump())audio.jump(prefs.model,!p.grounded);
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
  if(priorHealth>30&&fauna.health<=30)audio.event(Audio::Critical);
  updateDanger();
 }
 if(fauna.health<=0&&run.survival){
  int& best=prefs.records[run.difficulty];
  newRecord=run.ranked&&run.ticks/tickRate>best;
  if(newRecord){best=int(run.ticks/tickRate);flushSettings();}
  audio.scare(-1);change(GameOver);
 }else if(fauna.health<=0){
  const string threat=fauna.slayer>=0?wildlife[fauna.slayer].name:"Wildlife";
  travel(m.location);popup(threat+" defeated you. Back at "+places[m.location]);
 }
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
 if(who<0||who>=heroCount||scale<50||scale>200||box<75||box>125)return false;
 const float body=scale*.01f,reach=.00345f*scale*.01f*box*.01f;
 const bool leave=m.phasing&&(!start||who!=prefs.model);
 // Test the spot Phase walk would return to before giving up the trait.
 if(!m.fits(body,reach,leave?m.phaseReturn():m.pose.center)){
  popup("Too little clearance. Move into open space to grow.");return false;
 }
 if(leave)endTrait();
 if(!m.resize(body,reach))return false;
 if(who!=prefs.model){endTrait();calmTime=0;}
 prefs.model=who;prefs.size=scale;prefs.hitbox=box;
 beast.size=m.size;beast.radius=m.radius;beast.model=who;
 ultimatePose=0;m.pose.attack=m.pose.charge=vertical=0;beast.secondary=charging=primaryQueued=secondaryQueued=false;r.seq=0;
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
void Game::paint(UI& ui,float dt,int width,int height){
 r.greenNVG=prefs.greenNVG;
 if(page==GameOver)resultAge+=dt;
 if(page==Title||page==SurvivalSetup)titleScene(dt,width,height);
 else if(page==ScareGuide){
  glClearColor(.016f,.027f,.036f,1);glClear(0x4000);
  if(auditionAge>=0){
   auditionAge+=dt;
   if(auditionAge>=1.45f)previewScare(-1);
   else horror.draw(scareEntry,auditionAge/1.45f,width,height);
  }
 }
 else if(page==Guide){
  previewAge+=dt;
  constexpr float periods[]={2.1f,1.09f,1.22f,.70f,1.10f,1.05f};
  float phase=std::fmod(previewAge/periods[clip],1.f);
  r.specimen(specimenId,clip,phase,yaw,width,height);
 }
 else if(page==Cast){
  posePreview(dt);r.boxRadius=showBox?3.45f*.01f*boxChoice:0;
  r.portrait(preview,candidate,yaw+.073f*sinf(previewAge*.84f),width,height);
  glClearColor(.016f,.027f,.036f,1);glClear(0x4000);
 }else{
  animate(page==Play?dt*rate:0);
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
    float width=i==9?.000135f:.00074f;
    if(len(rod)>.00001f)r.strikes.push_back({mouth+rod,rod,side*width,normal*width,
        i==9?V{.72f,.91f,1.f}:V{1,.31f,.42f},.41f});
   }
   r.fauna.push_back({i,a.clip,a.phase,wildlife[i].length,a.yaw,a.feet+V{0,0,a.hop},a.climb.tilt});
  }
  r.render(m.camera,beast,d,m.pose.grounded,mode,age,width,height);
  if(page==GameOver&&fauna.slayer>=0&&!resultPortrait){
   // A single strike portrait. Reuse the guide's shadowed studio pass
   // without changing the player's species, animation or sound selection.
   r.specimen(fauna.slayer,4,.45f,.83f,width,height);
   resultPortrait=true;
  }
  if(page==Play&&run.scares.id>=0)horror.draw(run.scares.id,run.scares.phase(),width,height);
 }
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
 if(cmd=="clear"){log.clear();return;}
 if(cmd=="resume"){change(Play);return;}
 if(cmd=="locations"){
  output("1 Living room    2 Coffee table    3 Sofa passage    4 Plant cart    5 Work desk");
  output("6 TV console    7 Espresso bar    8 Kitchen    9 Pantry");return;
 }
 if(cmd=="status"||cmd=="pos"||cmd=="stats"){
  V p=m.pose.center;char b[128];
  snprintf(b,sizeof b,"XYZ   %.5f   %.5f   %.5f m     /   %.1f mm/s     /   %s",p.x,p.y,p.z,m.pose.speed*1000,lights[mode]);output(b);
  snprintf(b,sizeof b,"%d destroyed assemblies   /   %d removed pieces   /   %d visible triangles",d.broken,d.removed,r.tris);output(b);return;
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
  const auto& stats=fauna.pace.stats;
  char b[128];
  snprintf(b,sizeof b,"Director %s   |   Menace %.0f   |   Current lull %.1f s   |   Longest %.1f s",
           directorHud?"on":"off",ai.menace,fauna.pace.sinceContact,stats.longGap);output(b);
  snprintf(b,sizeof b,"Radio %d   |   No detection %d   |   Orders %d   |   Withdrawals %d",
           stats.remoteCalls,stats.unsensedCalls,stats.remoteOrders,ai.withdrawals);output(b);
  snprintf(b,sizeof b,"Routes %d   |   Replans %d   |   Reassignments %d   |   Chases %d",
           stats.routes,stats.replans,stats.reroutes,stats.hunts);output(b);return;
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
  specimenId=id-1;change(Guide);return;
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
