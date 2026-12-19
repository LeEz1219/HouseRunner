#include "instruments.hpp"
#include "skill_icons.hpp"
#include "attack_hints.hpp"

namespace {
using namespace hud;
constexpr float classTop=-199,classStep=30,memberTop=79,memberStep=34;
constexpr int memberRows=5;
int firstMember(int id){
 const int last=std::max(0,classSize(roster[id].classId)-memberRows);
 return std::clamp(classRow(id)-memberRows/2,0,last);
}
constexpr float cardTop=-88,cardStep=48;
constexpr U tile=0xff30261b,muted=0xffbfaf9c;
U tint(V c){return 0xff000000u|U(c.x*255)|U(c.y*255)<<8|U(c.z*255)<<16;}
}
void Game::selectClass(int index){
 int cls=(index+classCount)%classCount;
 choose(roster[prefs.model].classId==cls?prefs.model:classMember(cls,0));
}
void Game::selectMember(int delta){
 int cls=roster[candidate].classId,n=classSize(cls);
 choose(classMember(cls,(classRow(candidate)+n+delta)%n));
}
void Game::selectClick(float x,float y){
 if(x>=-540&&x<=-303){
  if(y>=classTop&&y<classTop+classStep*classCount)selectClass(int((y-classTop)/classStep));
  else if(y>=memberTop&&y<memberTop+memberRows*memberStep){
   int row=firstMember(candidate)+int((y-memberTop)/memberStep),cls=roster[candidate].classId;
   if(row<classSize(cls))choose(classMember(cls,row));
  }
  return;
 }
 if(x>=-272&&x<=-145&&y>=-212&&y<=-180){showBox=!showBox;return;}
 if(x>=40&&x<=176&&y>=-212&&y<=-180){togglePreviewFlight();return;}
 if(x>=-283&&x<=187&&y>=-223&&y<=247)dragging=true;
 if(x>=210&&x<=540){
  if(y>=-152&&y<=-119){
   if(x<375)scaleChoice=std::clamp(scaleChoice+(x<291?-10:10),50,200);
   else boxChoice=std::clamp(boxChoice+(x<459?-5:5),75,125);
  }
  if(y>=cardTop&&y<cardTop+3*cardStep)sampleHero(int((y-cardTop)/cardStep));
  if(y>=56&&y<132)sampleHero(HeroAudio::Trait);
  if(y>=134&&y<179)sampleHero(soundChoice+(x<257?-1:x>=493?1:0));
  if(y>=187&&y<=247)equip(candidate,scaleChoice,boxChoice);
 }
 if(y>=264&&y<=306&&x>=288&&x<=540){scaleChoice=100;boxChoice=100;}
}
void UI::selectHero(Game& g,float x,float y){
 using namespace hud;
 const int id=g.candidate,cls=roster[id].classId;
 const auto& hero=roster[id];const auto& group=heroClasses[cls];
 const U hi=blend(accent,paper,.20f);
 instruments d{*this};
 float left=x-540;
 text("CLASSES",left,y-209,14,muted);
 text(std::to_string(heroCount)+" HEROES",left+235,y-209,14,hi,1,2);
 for(int c=0;c<classCount;c++){
  float t=y+classTop+classStep*c;bool on=cls==c;
  if(on)d.plate(left,t,left+237,t+29,7,hi,accent);
  else rect(left,t,237,29,c%2?0xff251c14:0xff2d2319);
  skillIcon(*this,classMember(c,0),3,left+19,t+14.5f,10.8f,on?ink:pale,on?ink:hi);
  text(heroClasses[c].name,left+39,t+20,16,on?ink:paper);
  text(std::to_string(classSize(c)),left+219,t+20,15,on?ink:muted,1,1);
 }
 d.edge(left,y+51,left+237,alpha(accent,142),alpha(accent,0));
 text(caps(group.name),left,y+70,14,hi);
 text(std::to_string(classRow(id)+1)+" / "+std::to_string(classSize(cls)),left+235,y+70,14,pale,1,2);
 const int start=firstMember(id);
 for(int j=start;j<std::min(classSize(cls),start+memberRows);j++){
  int who=classMember(cls,j);
  float t=y+memberTop+memberStep*(j-start);bool on=who==id;
  U c=tint(roster[who].accent);
  if(on){
   d.plate(left,t,left+237,t+31,6,blend(ink,c,.29f),blend(ink,c,.13f));
   rect(left,t+7,3,24,c);
  }
  d.orb(left+18,t+16,5.5f,c,c);
  text(roster[who].name,left+34,t+22,17,on?paper:pale);
  if(who==g.prefs.model)text("ACTIVE",left+226,t+21,12,mint,1,2);
  else if(on)text(">",left+225,t+21,17,hi,1,2);
 }
 const float a=x-283,b=y-223,e=x+187,f=y+247;
 quad({a,b,2,1,paper},{e,b,3,1,paper},{e,f,3,0,paper},{a,f,2,0,paper});
 for(int i:{0,1})for(int j:{0,1}){
  float cx=i?e:a,cy=j?f:b;
  line(cx,cy,cx+(i?-15:15),cy,2,hi);line(cx,cy,cx,cy+(j?-15:15),2,hi);
 }
 rect(a+11,b+11,127,32,g.showBox?accent:0xce201912);
 text(g.showBox?"H   Hide hitbox":"H   Show hitbox",a+74.5f,b+32,15,g.showBox?ink:paper,1,1);
 rect(e-147,b+11,136,32,g.previewFlight?accent:0xce201912);
 text(g.previewFlight?"Space   Land":"Space   Fly",e-79,b+32,15,g.previewFlight?ink:paper,1,1);
 if(g.showBox){
  int units=g.scaleChoice<75?1:g.scaleChoice>150?5:2;
  float distance=470.f*g.r.portraitFocal/88*100/g.scaleChoice*units;
  float right=e-20,left=right-distance;
  line(left,f-19,right,f-19,2,paper);
  for(float side:{left,right})line(side,f-23,side,f-15,2,paper);
  text(std::to_string(units)+" mm",(right+left)*.5f,f-30,14,paper,1,1,true);
 }else{
  const bool silent=g.muted||!g.prefs.music;
  string song=Score::themeTitle(id);
  float bx=a+21;
  for(int i=0;i<6;i++){
   float h=silent?2:3+12*std::abs(std::sin(4*g.previewAge+i*.72f));
   rect(bx+i*4,f-25-h*.5f,2.2f,h,silent?muted:hi);
  }
  text(song,bx+34,f-20,16,paper,1,0,true);
  text(silent?"MUTED":"HERO THEME",e-20,f-20,13,silent?muted:hi,1,2,true);
 }
 float l=x+210;
 d.label(caps(hero.name),l,y-184,47,329,paper,2);
 text(caps(hero.type),l,y-164,14,hi);
 for(int i=0;i<2;i++){
  float x0=l+169*i,cy=y-152;
  rect(x0,cy,161,33,tile);
  text("-",x0+13,cy+23,19,hi,1,1);text("+",x0+148,cy+23,19,hi,1,1);
  text(i?"Box":"Size",x0+30,cy+22,15,pale);
  text(std::to_string(i?g.boxChoice:g.scaleChoice)+"%",x0+129,cy+22,16,paper,1,2);
 }
 char mm[64];snprintf(mm,sizeof mm,"Collision diameter    %.2f mm",6.9*g.scaleChoice*g.boxChoice*.0001);
 text(mm,l,y-98,14,muted,0);
 const char* names[]={hero.primary,hero.secondary,hero.ultimate,group.trait};
 const int actions[]={Primary,Secondary,Ultimate,ClassTrait};
 for(int i=0;i<4;i++){
  bool trait=i==3,active=trait?g.previewTrait>0:(i==g.soundChoice&&g.previewAttack>0);
  float cy=y+cardTop+i*cardStep;
  U c=active?paper:hi;
  rect(l,cy,330,trait?74:45,active?blend(ink,accent,.28f):trait?blend(ink,accent,.12f):tile);
  if(trait)rect(l,cy,3,74,hi);
  skillIcon(*this,id,i,l+23,cy+22,15,paper,c);
  d.label(names[i],l+47,cy+19,17,186,trait?hi:paper);
  d.label(g.key(actions[i]),l+320,cy+18,14,81,c,1,2);
  if(!trait)d.label(attackHints[id][i],l+47,cy+37,14,274,pale,0);
  else{
   string detail=string("CLASS TRAIT    ")+std::to_string(group.duration)+"s active    "+(g.run.survival||g.front?std::to_string(group.cooldown)+"s recovery":"Free use");
   text(detail,l+47,cy+35,12,paper);
   string info=group.description;
   if(g.front||g.run.survival){
    if(hero.classId==CthulhuClass)info="Stun nearby targets in sight. Heal 10 HP each, up to 35 HP per Survival day.";
    if(hero.classId==FantasyClass)info="Fly without using fuel. Restore up to 35 HP per Survival day.";
   }
   size_t cut=info.size();
   while(cut&&length(info.substr(0,cut),14,0)>307){
    auto space=info.rfind(' ',cut-1);
    if(space==string::npos)break;
    cut=space;
   }
   d.label(info.substr(0,cut),l+11,cy+52,14,307,pale,0);
   if(cut<info.size())d.label(info.substr(cut+1),l+11,cy+68,14,307,pale,0);
  }
 }
 rect(l,y+134,330,44,0xff393023);
 for(int dir:{-1,1}){
  const float xx=l+165+dir*142;
  for(int j:{-1,1})d.line(xx-dir*3,y+156+j*6,xx+dir*3,y+156,2,hi);
  rect(l+165+118*dir,y+143,1,26,0xff584d41);
 }
 string cue=heroSounds[g.soundChoice];
 if(g.muted||!g.prefs.sfx)cue="Effects muted";
 const float tx=l+165-length(cue,16,1)*.5f+10;
 quad(pt(tx-22,y+150,hi),pt(tx-12,y+156,hi),pt(tx-22,y+162,hi),pt(tx-22,y+150,hi));
 text(cue,tx,y+162,16,paper);
 d.plate(l,y+187,l+330,y+247,11,hi,accent);
 d.label(string(g.front?"SELECT ":"PLAY AS ")+caps(hero.name),l+165,y+226,27,305,ink,2,1);
 if(g.noticeTime<=0)text("1 - 8   Class     /     Up & Down   Hero     /     Drag   Rotate     /     PgUp & PgDn   Sounds",x-540,y+291,16,pale);
 rect(x+288,y+264,252,42,tile);text("Reset size and hitbox",x+414,y+291,17,paper,1,1);
}
