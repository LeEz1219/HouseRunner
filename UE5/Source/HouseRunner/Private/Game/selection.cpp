#include "instruments.hpp"
#include "skill_icons.hpp"
#include "attack_hints.hpp"

namespace {
using namespace hud;
constexpr int memberRows=5;
constexpr Rows classes{-540,-199,237,30,classCount},members{-540,79,237,34,memberRows};
constexpr Box portrait{-283,-223,470,470};
constexpr Box hitboxToggle{-272,-212,127,32},flightToggle{40,-212,136,32};
// The right column: two steppers, a card for each attack, the class trait,
// the sound on preview, and the button that equips the hero.
constexpr float columnX=210,columnWidth=330,columnMiddle=columnX+columnWidth*.5f;
constexpr Box steppers[]={{columnX,-152,161,33},{columnX+169,-152,161,33}};
constexpr float stepperMiddle[]={291,459}; // - on the left, + on the right
constexpr Rows cards{columnX,-88,columnWidth,48,3},traitCard{columnX,56,columnWidth,76,1},sounds{columnX,134,columnWidth,45,1};
constexpr float soundArrow=118; // from the middle to where an arrow begins
constexpr Box equipButton{columnX,187,columnWidth,60},resetSize{288,264,252,42};
int firstMember(int id){
 const int last=std::max(0,classSize(roster[id].classId)-memberRows);
 return std::clamp(classRow(id)-memberRows/2,0,last);
}
constexpr U tile=0xff30261b,muted=0xffbfaf9c;
U tint(V c){return 0xff000000u|U(c.x*255)|U(c.y*255)<<8|U(c.z*255)<<16;}
}

void CastScreen::selectClass(Game& g,int index){
 int cls=(index+classCount)%classCount;
 g.choose(roster[g.prefs.model].classId==cls?g.prefs.model:classMember(cls,0));
}
void CastScreen::selectMember(Game& g,int delta){
 int cls=roster[g.candidate].classId,n=classSize(cls);
 g.choose(classMember(cls,(classRow(g.candidate)+n+delta)%n));
}
void CastScreen::enter(Game& g,Page){
 g.previewFlight=false;g.choose(g.prefs.model);
 scale=g.prefs.size;box=g.prefs.hitbox;
}
void CastScreen::leave(Game& g){g.audio.previewHero(-1,0);}

void CastScreen::key(Game& g,Window*,int k,int action){
 if(g.menuKey(k))return;
 if(const int d=Key::along(k))selectMember(g,d);
 else if(k>=Key::One&&k<Key::One+classCount)selectClass(g,k-Key::One);
 else if(const int classStep=Key::across(k))selectClass(g,roster[g.candidate].classId+classStep);
 else if(k==Key::LeftBracket||k==Key::RightBracket)scale=std::clamp(scale+(k==Key::LeftBracket?-10:10),50,200);
 else if(k==Key::Minus||k==Key::Equals)box=std::clamp(box+(k==Key::Minus?-5:5),75,125);
 else if(k==Key::H)showBox=!showBox;
 else if(k==Key::Space)g.togglePreviewFlight();
 else if(k==Key::PageUp||k==Key::PageDown)g.sampleHero(g.soundChoice+(k==Key::PageDown?1:-1));
 else if(k==Key::Enter)g.equip(g.candidate,scale,box);
 else if(k==Key::Tab)g.change(Bindings);
 else if(action==ClassTrait)g.sampleHero(HeroAudio::Trait);
 else if(action==Primary||action==Secondary||action==Ultimate)g.sampleHero(action==Primary?0:action==Secondary?1:2);
 else if(action==Characters||action==PauseMenu)g.change(g.front?Title:Play);
}
void CastScreen::click(Game& g,Window*,float x,float y){
 if(clickTab(g,x,y))return;
 if(const int row=classes.at(x,y);row>=0)selectClass(g,row);
 else if(const int line=members.at(x,y);line>=0){
  const int memberRow=firstMember(g.candidate)+line,cls=roster[g.candidate].classId;
  if(memberRow<classSize(cls))g.choose(classMember(cls,memberRow));
 }
 else if(hitboxToggle.holds(x,y))showBox=!showBox;
 else if(flightToggle.holds(x,y))g.togglePreviewFlight();
 else if(portrait.holds(x,y))g.dragging=true;
 else if(const int card=cards.at(x,y);card>=0)g.sampleHero(card);
 else if(traitCard.at(x,y)==0)g.sampleHero(HeroAudio::Trait);
 else if(sounds.at(x,y)==0)g.sampleHero(g.soundChoice+(x<columnMiddle-soundArrow?-1:x>=columnMiddle+soundArrow?1:0));
 else if(equipButton.holds(x,y))g.equip(g.candidate,scale,box);
 else if(resetSize.holds(x,y))scale=box=100;
 else if(x>=columnX&&x<=columnX+columnWidth&&y>=steppers[0].y&&y<=steppers[0].y+steppers[0].h){
  // The gap between the two is split down the middle.
  if(x<columnMiddle)scale=std::clamp(scale+(x<stepperMiddle[0]?-10:10),50,200);
  else box=std::clamp(box+(x<stepperMiddle[1]?-5:5),75,125);
 }
}
void CastScreen::motion(Game& g,Window*,const Event& e){if(g.dragging)g.yaw-=e.motion.dx*.012f;}
void CastScreen::wheel(Game& g,int turn){if(turn)selectMember(g,turn>0?-1:1);}
void CastScreen::scene(Game& g,float dt,int width,int height){
 g.posePreview(dt);g.r.boxRadius=showBox?3.45f*.01f*box:0;
 g.r.portrait(g.preview,g.candidate,g.yaw+.073f*sinf(g.previewAge*.84f),width,height);
}

void CastScreen::content(UI& ui,Game& g,float x,float y){
 using namespace hud;
 const int id=g.candidate,cls=roster[id].classId;
 const auto& hero=roster[id];const auto& group=heroClasses[cls];
 const U hi=blend(ui.accent,paper,.20f);
 instruments d{ui};
 float left=x-540;
 ui.text("CLASSES",left,y-209,14,muted);
 ui.text(std::to_string(heroCount)+" HEROES",left+235,y-209,14,hi,1,2);
 for(int c=0;c<classCount;c++){
  float t=y+classes.top(c);bool on=cls==c;
  if(on)d.plate(left,t,left+classes.w,t+29,7,hi,ui.accent);
  else ui.rect(left,t,classes.w,29,c%2?0xff251c14:0xff2d2319);
  skillIcon(ui,classMember(c,0),3,left+19,t+14.5f,10.8f,on?ink:pale,on?ink:hi);
  ui.text(heroClasses[c].name,left+39,t+20,16,on?ink:paper);
  ui.text(std::to_string(classSize(c)),left+219,t+20,15,on?ink:muted,1,1);
 }
 d.edge(left,y+51,left+237,alpha(ui.accent,142),alpha(ui.accent,0));
 ui.text(caps(group.name),left,y+70,14,hi);
 ui.text(std::to_string(classRow(id)+1)+" / "+std::to_string(classSize(cls)),left+235,y+70,14,pale,1,2);
 const int start=firstMember(id);
 for(int j=start;j<std::min(classSize(cls),start+memberRows);j++){
  int who=classMember(cls,j);
  float t=y+members.top(j-start);bool on=who==id;
  U c=tint(roster[who].accent);
  if(on){
   d.plate(left,t,left+members.w,t+31,6,blend(ink,c,.29f),blend(ink,c,.13f));
   ui.rect(left,t+7,3,24,c);
  }
  d.orb(left+18,t+16,5.5f,c,c);
  ui.text(roster[who].name,left+34,t+22,17,on?paper:pale);
  if(who==g.prefs.model)ui.text("ACTIVE",left+226,t+21,12,mint,1,2);
  else if(on)ui.text(">",left+225,t+21,17,hi,1,2);
 }
 const float a=x+portrait.x,b=y+portrait.y,e=a+portrait.w,f=b+portrait.h;
 ui.quad({a,b,2,1,paper},{e,b,3,1,paper},{e,f,3,0,paper},{a,f,2,0,paper});
 for(int i:{0,1})for(int j:{0,1}){
  float cx=i?e:a,cy=j?f:b;
  ui.line(cx,cy,cx+(i?-15:15),cy,2,hi);ui.line(cx,cy,cx,cy+(j?-15:15),2,hi);
 }
 ui.fill(x,y,hitboxToggle,showBox?ui.accent:0xce201912);
 ui.text(showBox?"H   Hide hitbox":"H   Show hitbox",a+74.5f,b+32,15,showBox?ink:paper,1,1);
 ui.fill(x,y,flightToggle,g.previewFlight?ui.accent:0xce201912);
 ui.text(g.previewFlight?"Space   Land":"Space   Fly",e-79,b+32,15,g.previewFlight?ink:paper,1,1);
 if(showBox){
  // Project the actual scaled collision sphere over the native studio image.
  auto vectorAt=[&](int slot){const auto& v=g.r.portraitRig.data.params[slot];return V{v[0],v[1],v[2]};};
  int basis=Program::slot("basis");
  V offset=g.preview.root-vectorAt(Program::slot("eye"));
  float depth=std::max(.0001f,dot(offset,vectorAt(basis+2)));
  float zoom=portrait.w*.5f*g.r.portraitFocal/depth;
  float ox=(a+e)*.5f+zoom*dot(offset,vectorAt(basis)),oy=(b+f)*.5f-zoom*dot(offset,vectorAt(basis+1));
  float radius=zoom*g.r.boxRadius*.001f;
  ui.disc({ox,oy,0},radius,0x227fc7ff,ui.logicalScale);
  for(int i=0;i<96;i++){
   const float q=i*6.2831853f/96,q2=q+.06545f;
   ui.line(ox+std::cos(q)*radius,oy+std::sin(q)*radius,ox+std::cos(q2)*radius,oy+std::sin(q2)*radius,1.5f,ui.accent);
  }
  int units=scale<75?1:scale>150?5:2;
  float distance=470.f*g.r.portraitFocal/88*100/scale*units;
  float right=e-20,rulerLeft=right-distance;
  ui.line(rulerLeft,f-19,right,f-19,2,paper);
  for(float side:{rulerLeft,right})ui.line(side,f-23,side,f-15,2,paper);
  ui.text(std::to_string(units)+" mm",(right+rulerLeft)*.5f,f-30,14,paper,1,1,true);
 }else{
  const bool silent=g.muted||!g.prefs.music;
  string song=Score::themeTitle(id);
  float bx=a+21;
  for(int i=0;i<6;i++){
   float h=silent?2:3+12*std::abs(std::sin(4*g.previewAge+i*.72f));
   ui.rect(bx+i*4,f-25-h*.5f,2.2f,h,silent?muted:hi);
  }
  ui.text(song,bx+34,f-20,16,paper,1,0,true);
  ui.text(silent?"MUTED":"HERO THEME",e-20,f-20,13,silent?muted:hi,1,2,true);
 }
 float l=x+columnX;
 d.label(caps(hero.name),l,y-184,47,329,paper,2);
 ui.text(caps(hero.type),l,y-164,14,hi);
 for(int i=0;i<2;i++){
  float x0=x+steppers[i].x,cy=y+steppers[i].y;
  ui.fill(x,y,steppers[i],tile);
  ui.text("-",x0+13,cy+23,19,hi,1,1);ui.text("+",x0+148,cy+23,19,hi,1,1);
  ui.text(i?"Box":"Size",x0+30,cy+22,15,pale);
  ui.text(std::to_string(i?box:scale)+"%",x0+129,cy+22,16,paper,1,2);
 }
 char mm[64];snprintf(mm,sizeof mm,"Collision diameter    %.2f mm",6.9*scale*box*.0001);
 ui.text(mm,l,y-98,14,muted,0);
 const char* names[]={hero.primary,hero.secondary,hero.ultimate,group.trait};
 const int actions[]={Primary,Secondary,Ultimate,ClassTrait};
 for(int i=0;i<4;i++){
  bool trait=i==3,active=trait?g.previewTrait>0:(i==g.soundChoice&&g.previewAttack>0);
  float cy=y+cards.top(i);
  U c=active?paper:hi;
  ui.rect(l,cy,columnWidth,trait?traitCard.pitch-2:cards.pitch-3,active?blend(ink,ui.accent,.28f):trait?blend(ink,ui.accent,.12f):tile);
  if(trait)ui.rect(l,cy,3,74,hi);
  skillIcon(ui,id,i,l+23,cy+22,15,paper,c);
  d.label(names[i],l+47,cy+19,17,186,trait?hi:paper);
  d.label(g.key(actions[i]),l+320,cy+18,14,81,c,1,2);
  if(!trait)d.label(attackHints[id][i],l+47,cy+37,14,274,pale,0);
  else{
   string detail=string("CLASS TRAIT    ")+std::to_string(group.duration)+"s active    "+(g.run.survival||g.front?std::to_string(group.cooldown)+"s recovery":"Free use");
   ui.text(detail,l+47,cy+35,12,paper);
   string info=group.description;
   if(g.front||g.run.survival){
    if(hero.classId==CthulhuClass)info="Stun nearby targets in sight. Heal 10 HP each, up to 35 HP per Survival day.";
    if(hero.classId==FantasyClass)info="Fly without using fuel. Restore up to 35 HP per Survival day.";
   }
   size_t cut=info.size();
   while(cut&&ui.length(info.substr(0,cut),14,0)>307){
    auto space=info.rfind(' ',cut-1);
    if(space==string::npos)break;
    cut=space;
   }
   d.label(info.substr(0,cut),l+11,cy+52,14,307,pale,0);
   if(cut<info.size())d.label(info.substr(cut+1),l+11,cy+68,14,307,pale,0);
  }
 }
 ui.rect(l,y+sounds.y,sounds.w,sounds.pitch-1,0xff393023);
 for(int dir:{-1,1}){
  const float xx=l+165+dir*142;
  for(int j:{-1,1})d.line(xx-dir*3,y+156+j*6,xx+dir*3,y+156,2,hi);
  ui.rect(x+columnMiddle+soundArrow*dir,y+143,1,26,0xff584d41);
 }
 string cue=heroSounds[g.soundChoice];
 if(g.muted||!g.prefs.sfx)cue="Effects muted";
 const float tx=l+165-ui.length(cue,16,1)*.5f+10;
 ui.quad(pt(tx-22,y+150,hi),pt(tx-12,y+156,hi),pt(tx-22,y+162,hi),pt(tx-22,y+150,hi));
 ui.text(cue,tx,y+162,16,paper);
 d.plate(l,y+equipButton.y,l+equipButton.w,y+equipButton.y+equipButton.h,11,hi,ui.accent);
 d.label(string(g.front?"SELECT ":"PLAY AS ")+caps(hero.name),l+165,y+226,27,305,ink,2,1);
 if(g.noticeTime<=0)ui.text("1 - 8   Class     /     Up & Down   Hero     /     Drag   Rotate     /     PgUp & PgDn   Sounds",x-540,y+291,16,pale);
 ui.fill(x,y,resetSize,tile);ui.text("Reset size and hitbox",x+414,y+291,17,paper,1,1);
}
