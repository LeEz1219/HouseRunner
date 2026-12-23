#include "instruments.hpp"
#include <cctype>
using std::string;

void Game::titleScene(float dt,int width,int height){
 // Cache the apartment itself. Only the live character and interface animate.
 if(!r.backdrop.fbo){
  Camera c=m.camera;c.show=false;
  c.eye.z+=.019f;
  c.forward=unit(c.forward+c.up*.12f);
  c.up=unit(cross(c.right,c.forward));
  Beast blank;blank.root=c.eye-c.forward*.045f;
  float blur=r.aperture;r.aperture=1.8f;
  r.render(c,blank,d,false,0,0,1280,720,&r.backdrop);
  r.aperture=blur;r.seq=0;
 }
 previewFlight=true;preview.flight=1;
 posePreview(dt);r.boxRadius=0;
 float angle=(candidate==1?.65f:-.65f)+.15f*std::sin(previewAge*.61f);
 r.portrait(preview,candidate,angle,width,height,true);
}

namespace {
std::string durationText(int seconds){
 char stamp[16];
 snprintf(stamp,sizeof stamp,"%02d:%02d",seconds/60,seconds%60);
 return stamp;
}
void cyclePanel(UI& u,Game& g,float x,float y){
 using namespace hud;
 using namespace cycleUI;
 instruments d{u};
 constexpr U colors[]={0xff76deff,0xff749aff,0xfffebf99};
 const string names[]={"Day","Afternoon","Night"};
 const string effects[]={"Bright to Theater","Theater lighting",
                         string("Lights off   /   ")+(g.prefs.greenNVG?"Green":"White")+" NVG"};
 const auto& clock=g.prefs.cycle;
 const float left=x-11,right=x+532;
 d.plate(left,y-89,right,y+245,15,0xfa2e2216,0xf5170f08);
 u.text("LIGHT CYCLE",x+13,y-51,25,paper,2);
 u.text(durationText(clock.total()),x+188,y-51,24,paper,1);
 u.text("TOTAL",x+268,y-52,14,pale);
 d.plate(x+398,y-75,x+511,y-40,6,0xff44382a,0xff382d22);
 d.key("F1",x+423,y-58,paper);
 u.text("Reset",x+447,y-52,16,paper);
 // The strip shows the exact time share. Each track below has the
 // same fixed range, so changing one slider never moves either sibling.
 float start=x+13;
 for(int i=0;i<3;i++){
  float span=490.f*clock.seconds[i]/clock.total();
  d.edge(start,y-31,start+span,colors[i],blend(colors[i],ink,.16f),5);
  start+=span+4;
  float t=y+top+i*pitch,cy=y+knobY(i),bar=x+track;
  U tint=colors[i];
  bool selected=g.row==firstRow+i;
  u.rect(x+4,t,513,height,selected?blend(ink,tint,.18f):0x9d2b2016);
  if(selected)u.rect(x+4,t,3,height,tint);
  d.orb(x+37,t+38,24,ink,ink);
  d.arc(x+37,t+38,23,1,0,360,alpha(tint,95));
  d.sun(x+37,t+38,i,tint);
  u.text(names[i],x+74,t+29,20,paper);
  u.text(effects[i],x+193,t+28,16,pale,0);
  u.text(durationText(clock.seconds[i]),x+493,t+29,21,tint,1,2);
  const float knob=bar+position(clock.seconds[i])*width;
  u.rect(bar,cy-2,width,4,0xff625445);
  d.edge(bar,cy-2,knob,blend(tint,paper,.16f),tint,4);
  d.orb(knob,cy,11,ink,ink);
  d.orb(knob,cy,9,selected?paper:tint,selected?paper:tint);
  d.orb(knob,cy,3.5f,ink,ink);
  for(int sign:{-1,1}){
   const float center=sign==-1?bar-29:bar+width+29;
   d.plate(center-15,cy-14,center+15,cy+14,5,0xff473e33,0xff392e25);
   u.rect(center-6,cy-1,12,2,paper);
   if(sign>0)u.rect(center-1,cy-6,2,12,paper);
  }
 }
}
}

void UI::title(Game& g,float x,float y){
 constexpr U white=0xfff6fbff,base=0xff1c140c,soft=0xffe0d8cb;
 const float left=x-531,right=x+532,mid=x+283;
 auto uc=[](string s){for(char& c:s)c=char(std::toupper((unsigned char)c));return s;};
 auto arrow=[&](float X,float Y,int sign,U color){
  line(X-4*sign,Y-8,X+4*sign,Y,2.7f,color);
  line(X-4*sign,Y+8,X+4*sign,Y,2.7f,color);
 };
 // Centre-crop the background at the native image aspect.
 float su=std::min(1.f,w/(h*16.f/9)),sv=std::min(1.f,h/(w*9.f/16));
 float u=4.5f-.5f*su,t=.5f-.5f*sv;
 quad({0,0,u,t,white},{w,0,u+su,t,white},{w,h,u+su,t+sv,white},{0,h,u,t+sv,white});
 const auto& hero=roster[g.preview.model];
 // Floating motes in the foreground of the apartment.
 for(int j=0;j<44;j++){
  float a=x-120+std::fmod(j*279.13f,740.f);
  float b=y+192-std::fmod(725.3f*j+g.previewAge*(9+float(j%9)),488.f);
  float f=1.0f+.55f*(j%4);
  rect(a,b,f,f,(accent&0xffffffu)|0x62000000u);
 }
 float bob=std::sin(g.previewAge*2.35f)*5;
 const bool setup=g.page==SurvivalSetup;
 float side=setup?256.f:571.f,top=y+(setup?-321.f:-306.f)+bob,l=(setup?x+396:mid)-.5f*side;
 quad({l,top,2,1,0xffffffff},{l+side,top,3,1,0xffffffff},{l+side,top+side,3,0,0xffffffff},{l,top+side,2,0,0xffffffff});
 // Flight crest and stacked wordmark.
 float a=left+18,b=y-302;
 for(int dir:{-1,1}){
  line(a,b-10,a+dir*18,b+3,4,accent);
  line(a,b-1,a+dir*12,b+8,3,accent);
  line(a,b+7,a+dir*6,b+12,2.5f,accent);
 }
 text("A P A R T M E N T    /    0 1",left+54,b+6,15,soft);
 text("V" HR_VERSION,right,b+6,15,white,1,2,true);
 auto word=[&](string name,float y0,U c){
  auto start=v.size();text(name,left-3,y0,135,c,2);
  for(size_t j=start;j<v.size();++j)v[j].x+=(y0-v[j].y)*.093f;
 };
 if(g.page==SurvivalSetup){
  text("SURVIVAL",left-3,y-191,103,accent,2);
  text("Stay alive. Each dawn brings the fallen back.",left,y-151,20,white);
  text("Set the light cycle before choosing a difficulty.",left,y-120,17,soft,0);
  text("PLAYING AS",x+13,y-235,14,soft,1,0,true);
  hud::instruments d{*this};
  d.label(uc(hero.name),x+11,y-188,45,246,white,2);
  text(uc(heroClasses[hero.classId].name),x+13,y-160,16,accent,1,0,true);
  cyclePanel(*this,g,x,y);
  text("SELECT TO START",left,y-86,14,accent);
  for(int j=0;j<3;j++){
   const float topY=y-70+j*62;
   const bool on=g.row==j;
   rect(left,topY,446,55,on?accent:0xbb201912);
   if(on)rect(left-9,topY,4,55,accent);
   text(difficultyNames[j],left+18,topY+36,23,on?base:white);
   text(std::to_string(Fauna::tierCount(j))+" adversaries",left+165,topY+34,17,on?base:soft);
   arrow(left+419,topY+27,1,on?base:accent);
  }
  rect(left,y+141,446,54,g.row==3?accent:0xbb201912);
  text("NVG phosphor",left+18,y+175,20,g.row==3?base:white);
  text(g.prefs.greenNVG?"Green":"White",left+353,y+175,20,g.row==3?base:accent,1,1);
  for(int j:{-1,1})arrow(left+353+j*65,y+168,j,g.row==3?base:accent);
  text("Esc    Back",left,y+237,17,white);
  if(g.prefs.cycle.standard()&&g.standardBody()){
   const int best=g.prefs.records[g.pendingTier()],period=g.prefs.cycle.total();
   char score[80];
   snprintf(score,sizeof score,"%s best    %d d    %02d:%02d",difficultyNames[g.pendingTier()],
            best/period,(best%period)/60,best%60);
   text(score,left+446,y+237,16,soft,1,2);
  }else text(g.prefs.cycle.standard()?"Custom size    /    Records off":"Custom cycle    /    Records off",
             left+446,y+237,16,soft,1,2);
 }else{
 word("HOUSE",y-180,white);
 word("RUNNER",y-76,accent);
 const float rowHeight=menuPitch-7;
 for(int j=0;j<mainCount;j++){
  bool on=g.row==j;
  float topY=y+menuTop+menuPitch*j;
  if(on){
   rect(left,topY,361,rowHeight,accent);
   rect(left-9,topY,4,rowHeight,accent);
   arrow(left+335,topY+rowHeight*.5f,1,base);
  }else rect(left+2,topY+rowHeight-1,357,1,0x33ffffff);
  text(mainLabels[j],left+20,topY+rowHeight*.5f+8,23,on?base:white);
 }
 // Hero carousel, with explicit previous / next targets.
 float y0=y+207;
 for(int dir:{-1,1}){
  float X=mid+dir*192;
  rect(X-22,y0-21,44,42,0x7b322b22);arrow(X,y0,dir,accent);
 }
 text(uc(hero.name),mid,y0+5,42,white,2,1,true);
 const int cls=hero.classId;
 text(uc(heroClasses[cls].name)+"    /    "+uc(hero.type),mid,y0+30,15,accent,1,1,true);
 text(std::to_string(g.preview.model+1)+"    /    "+std::to_string(heroCount),mid,y0+53,14,white,1,1,true);
 for(int s:{-1,1})rect(mid+(s<0?-106:41),y0+47,65,1,0x7cffffff);
 }
 rect(left,y+273,right-left,1,0x4affffff);
 if(g.page==SurvivalSetup){
  hud::instruments d{*this};
  bool focused=g.row>=cycleUI::firstRow;
  d.key("Tab",left+18,y+304,accent);
  text(focused?"Difficulty":"Light cycle",left+48,y+310,16,white);
  d.key("Up / Down",left+207,y+304,soft);
  text("Select",left+266,y+310,16,white,0);
  d.key("Left / Right",left+396,y+304,soft);
  text(focused?"Adjust "+std::to_string(CycleSettings::stepSeconds)+"s":"NVG filter",left+456,y+310,16,white,0);
  d.key("Enter",left+596,y+304,soft);
  text(focused?"Done":g.row==3?"Switch":"Start",left+630,y+310,16,white,0);
  text(durationText(CycleSettings::minSeconds)+"   to   "+durationText(CycleSettings::maxSeconds)+" per phase",
       right,y+310,16,soft,1,2);
  return;
 }
 else if(!g.warning.empty())text(g.warning,left,y+310,17,accent);
 else if(g.noticeTime>0)text(g.note,left,y+310,17,accent);
 else if(g.row==0||g.row==1){
  text(g.row?"SURVIVAL":"EXPLORATION",left,y+310,16,accent,1,0,true);
  text(g.row?"Set the light cycle and survive as many days as you can.":"Unlimited flight and attacks. Watch for jump scares.",left+133,y+310,16,white,0);
 }
 else{
  text("FLIGHT",left,y+310,16,accent,1,0,true);
  text("Double-tap "+g.key(Jump)+" and hold to climb. Hold "+g.key(Hover)+" to hover.",left+77,y+310,16,white,0);
 }
 string gpu=g.gpu;while(!gpu.empty()&&length(gpu,15,1)>377.f)gpu.pop_back();
 if(gpu!=g.gpu)gpu+="...";
 text(gpu,right,y+310,15,soft,1,2);
}
