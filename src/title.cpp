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
constexpr const char* mainLabels[]={"Exploration","Survival","Characters","Graphics","Controls & audio","Field guide","Quit"};
constexpr Page mainPages[]={Play,SurvivalSetup,Cast,Graphics,Bindings,Guide};
constexpr int mainCount=std::size(mainLabels),survivalRow=1;
static_assert(std::size(mainPages)==mainCount-1); // Quit opens no page

constexpr float leftEdge=-531,rightEdge=532;
constexpr Rows menu{leftEdge,menuTop,361,menuPitch,mainCount};
// The hero below the portrait. The middle opens the character browser and
// the sides step through the heroes.
constexpr float heroX=283;
constexpr Box carousel{42,168,483,84};
constexpr float previousEnd=133,nextStart=434;

constexpr Rows difficulties{leftEdge,-70,446,62,3},phosphor{leftEdge,141,446,54,1};
constexpr Box back{leftEdge,206,151,47},resetClock{398,-75,113,35};

// The row of the setup screen under the pointer, or -1.
int setupRow(float x,float y){
 using namespace cycleUI;
 const int tier=difficulties.at(x,y);
 if(tier>=0)return tier;
 if(phosphor.at(x,y)==0)return phosphorRow;
 if(x>=4&&x<=517&&y>=top&&y<top+3*pitch){
  int phase=int((y-top)/pitch);
  if(y<top+pitch*phase+height)return firstRow+phase;
 }
 return -1;
}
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
 d.plate(x+resetClock.x,y+resetClock.y,x+resetClock.x+resetClock.w,y+resetClock.y+resetClock.h,6,0xff44382a,0xff382d22);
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
   const float center=sign==-1?bar-stepper:bar+width+stepper;
   d.plate(center-15,cy-14,center+15,cy+14,5,0xff473e33,0xff392e25);
   u.rect(center-6,cy-1,12,2,paper);
   if(sign>0)u.rect(center-1,cy-6,2,12,paper);
  }
 }
}
constexpr U white=0xfff6fbff,base=0xff1c140c,soft=0xffe0d8cb;
string uc(string s){for(char& c:s)c=char(std::toupper((unsigned char)c));return s;}
void arrow(UI& ui,float x,float y,int sign,U color){
 ui.line(x-4*sign,y-8,x+4*sign,y,2.7f,color);
 ui.line(x-4*sign,y+8,x+4*sign,y,2.7f,color);
}
// What both pages show: the room, the hero in a square of this size, the
// crest and the rule above the footer.
void backdrop(UI& ui,Game& g,float x,float y,float centre,float top,float side){
 const float left=x+leftEdge,right=x+rightEdge;
 // Centre-crop the background at the native image aspect.
 float su=std::min(1.f,ui.w/(ui.h*16.f/9)),sv=std::min(1.f,ui.h/(ui.w*9.f/16));
 float u=4.5f-.5f*su,t=.5f-.5f*sv;
 ui.quad({0,0,u,t,white},{ui.w,0,u+su,t,white},{ui.w,ui.h,u+su,t+sv,white},{0,ui.h,u,t+sv,white});
 // Floating motes in the foreground of the apartment.
 for(int j=0;j<44;j++){
  float a=x-120+std::fmod(j*279.13f,740.f);
  float b=y+192-std::fmod(725.3f*j+g.previewAge*(9+float(j%9)),488.f);
  float f=1.0f+.55f*(j%4);
  ui.rect(a,b,f,f,(ui.accent&0xffffffu)|0x62000000u);
 }
 float bob=std::sin(g.previewAge*2.35f)*5;
 const float t0=y+top+bob,l=x+centre-.5f*side;
 ui.quad({l,t0,2,1,0xffffffff},{l+side,t0,3,1,0xffffffff},{l+side,t0+side,3,0,0xffffffff},{l,t0+side,2,0,0xffffffff});
 // Flight crest and stacked wordmark.
 float a=left+18,b=y-302;
 for(int dir:{-1,1}){
  ui.line(a,b-10,a+dir*18,b+3,4,ui.accent);
  ui.line(a,b-1,a+dir*12,b+8,3,ui.accent);
  ui.line(a,b+7,a+dir*6,b+12,2.5f,ui.accent);
 }
 ui.text("A P A R T M E N T    /    0 1",left+54,b+6,15,soft);
 ui.text("V" HR_VERSION,right,b+6,15,white,1,2,true);
}
void footerRule(UI& ui,float x,float y){ui.rect(x+leftEdge,y+273,rightEdge-leftEdge,1,0x4affffff);}
}

void TitleScreen::select(Game& g,int item){
 if(item==mainCount-1)g.playing=false;
 else if(item==0)g.beginRun(false,g.run.difficulty);
 else if(item>0&&item<mainCount)g.change(mainPages[item]);
}
void TitleScreen::cycleHero(Game& g,int delta){
 int next=(g.prefs.model+delta+heroCount)%heroCount;
 if(g.equip(next,g.prefs.size,g.prefs.hitbox,true)){
  g.choose(next);g.preview.flight=1;g.saveSettings();
 }
}
void TitleScreen::enter(Game& g,Page from){
 g.front=true;g.choose(g.prefs.model);g.previewFlight=true;
 if(from!=Title)g.titleSeconds=g.titleSeconds<g.titleA?0.f:g.titleA;
}
void TitleScreen::key(Game& g,Window*,int k,int action){
 if(k==Key::Escape)return;
 if(k==Key::G)g.change(Guide);
 else if(const int d=Key::along(k))g.row=(g.row+d+mainCount)%mainCount;
 else if(const int d=Key::across(k))cycleHero(g,d);
 else if(Key::confirm(k))select(g,g.row);
 else if(action==Characters)g.change(Cast);
}
void TitleScreen::click(Game& g,Window*,float x,float y){
 if(!carousel.holds(x,y))select(g,menu.at(x,y));
 else if(x<previousEnd)cycleHero(g,-1);
 else if(x>nextStart)cycleHero(g,1);
 else g.change(Cast);
}
void TitleScreen::motion(Game& g,Window* win,const Event& e){
 float x,y;
 if(!g.pointer(win,e.motion.x,e.motion.y,x,y))return;
 const int item=menu.at(x,y);
 if(item>=0)g.row=item;
}
void TitleScreen::scene(Game& g,float dt,int width,int height){g.titleScene(dt,width,height);}
void TitleScreen::draw(UI& ui,Game& g,float x,float y){
 const float left=x+leftEdge,right=x+rightEdge,mid=x+heroX;
 const auto& hero=roster[g.preview.model];
 backdrop(ui,g,x,y,heroX,-306,571);
 auto word=[&](string name,float y0,U c){
  auto start=ui.v.size();ui.text(name,left-3,y0,135,c,2);
  for(size_t j=start;j<ui.v.size();++j)ui.v[j].x+=(y0-ui.v[j].y)*.093f;
 };
 word("HOUSE",y-180,white);
 word("RUNNER",y-76,ui.accent);
 const float rowHeight=menu.pitch-7;
 for(int j=0;j<mainCount;j++){
  bool on=g.row==j;
  float topY=y+menu.top(j);
  if(on){
   ui.rect(left,topY,menu.w,rowHeight,ui.accent);
   ui.rect(left-9,topY,4,rowHeight,ui.accent);
   arrow(ui,left+335,topY+rowHeight*.5f,1,base);
  }else ui.rect(left+2,topY+rowHeight-1,menu.w-4,1,0x33ffffff);
  ui.text(mainLabels[j],left+20,topY+rowHeight*.5f+8,23,on?base:white);
 }
 // Hero carousel, with explicit previous / next targets.
 float y0=y+207;
 for(int dir:{-1,1}){
  float X=mid+dir*192;
  ui.rect(X-22,y0-21,44,42,0x7b322b22);arrow(ui,X,y0,dir,ui.accent);
 }
 ui.text(uc(hero.name),mid,y0+5,42,white,2,1,true);
 const int cls=hero.classId;
 ui.text(uc(heroClasses[cls].name)+"    /    "+uc(hero.type),mid,y0+30,15,ui.accent,1,1,true);
 ui.text(std::to_string(g.preview.model+1)+"    /    "+std::to_string(heroCount),mid,y0+53,14,white,1,1,true);
 for(int s:{-1,1})ui.rect(mid+(s<0?-106:41),y0+47,65,1,0x7cffffff);
 footerRule(ui,x,y);
 if(!g.warning.empty())ui.text(g.warning,left,y+310,17,ui.accent);
 else if(g.noticeTime>0)ui.text(g.note,left,y+310,17,ui.accent);
 else if(g.row==0||g.row==1){
  ui.text(g.row?"SURVIVAL":"EXPLORATION",left,y+310,16,ui.accent,1,0,true);
  ui.text(g.row?"Set the light cycle and survive as many days as you can.":"Unlimited flight and attacks. Watch for jump scares.",left+133,y+310,16,white,0);
 }
 else{
  ui.text("FLIGHT",left,y+310,16,ui.accent,1,0,true);
  ui.text("Double-tap "+g.key(Jump)+" and hold to climb. Hold "+g.key(Hover)+" to hover.",left+77,y+310,16,white,0);
 }
 string gpu=g.gpu;while(!gpu.empty()&&ui.length(gpu,15,1)>377.f)gpu.pop_back();
 if(gpu!=g.gpu)gpu+="...";
 ui.text(gpu,right,y+310,15,soft,1,2);
}

int SetupScreen::pendingTier(const Game& g)const{return g.row<3?g.row:tier;}
void SetupScreen::focus(Game& g,int row){tier=pendingTier(g);g.row=row;}
void SetupScreen::step(Game& g,int phase,int delta){
 auto& clock=g.prefs.cycle;
 if(phase<0)clock=CycleSettings{};
 else if(phase<3){
  int& value=clock.seconds[phase];
  value=std::clamp(value+delta*CycleSettings::stepSeconds,
                   CycleSettings::minSeconds,CycleSettings::maxSeconds);
 }
 g.saveSettings();
}
void SetupScreen::enter(Game& g,Page){
 g.front=true;g.row=g.run.difficulty;
 if(g.candidate!=g.prefs.model)g.choose(g.prefs.model);
}
void SetupScreen::key(Game& g,Window*,int k,int){
 using namespace cycleUI;
 const bool onClock=g.row>=firstRow;
 g.endSlide();
 if(k==Key::Escape){g.change(Title);g.row=survivalRow;}
 else if(k==Key::Tab)focus(g,onClock?pendingTier(g):firstRow);
 else if(const int d=Key::along(k))focus(g,(g.row+d+rows)%rows);
 else if(const int d=Key::across(k)){
  if(onClock)step(g,g.row-firstRow,d);
  else g.toggleNVG();
 }else if(Key::confirm(k)){
  if(g.row<phosphorRow)g.beginRun(true,g.row);
  else if(g.row==phosphorRow)g.toggleNVG();
  else focus(g,pendingTier(g));
 }else if(k==Key::F1)step(g,-1,0);
 else if(k>=Key::One&&k<=Key::Three)g.beginRun(true,k-Key::One);
}
void SetupScreen::click(Game& g,Window*,float x,float y){
 using namespace cycleUI;
 const int row=setupRow(x,y);
 if(row>=0)focus(g,row);
 if(row>=firstRow){
  const int phase=row-firstRow;
  if(std::abs(y-knobY(phase))>20)return;
  if(x>=track-15&&x<=track+width+15){
   g.sliderDrag=phase;slide(g,phase,x);
  }else if(x>=track-55&&x<=track+width+55)step(g,phase,x<track?-1:1);
 }else if(row==phosphorRow)g.toggleNVG();
 else if(row>=0)g.beginRun(true,row);
 else if(resetClock.holds(x,y))step(g,-1,0);
 else if(back.holds(x,y)){g.change(Title);g.row=survivalRow;}
}
void SetupScreen::motion(Game& g,Window* win,const Event& e){
 float x,y;
 if(!g.pointer(win,e.motion.x,e.motion.y,x,y))return;
 const int row=setupRow(x,y);
 if(row>=0)focus(g,row);
}
void SetupScreen::wheel(Game& g,int turn){
 if(g.row<cycleUI::firstRow||!turn)return;
 g.endSlide();step(g,g.row-cycleUI::firstRow,turn>0?1:-1);
}
void SetupScreen::slide(Game& g,int phase,float x){
 float amount=clamp((x-cycleUI::track)/cycleUI::width,0,1);
 g.prefs.cycle.seconds[phase]=CycleSettings::minSeconds+
       int(std::lround(cycleUI::steps*amount))*CycleSettings::stepSeconds;
}
bool SetupScreen::repeats(const Game& g,int k)const{return g.row>=cycleUI::firstRow&&Key::across(k);}
void SetupScreen::scene(Game& g,float dt,int width,int height){g.titleScene(dt,width,height);}
void SetupScreen::draw(UI& ui,Game& g,float x,float y){
 const float left=x+leftEdge,right=x+rightEdge;
 const auto& hero=roster[g.preview.model];
 backdrop(ui,g,x,y,396,-321,256);
 ui.text("SURVIVAL",left-3,y-191,103,ui.accent,2);
 ui.text("Stay alive. Each dawn brings the fallen back.",left,y-151,20,white);
 ui.text("Set the light cycle before choosing a difficulty.",left,y-120,17,soft,0);
 ui.text("PLAYING AS",x+13,y-235,14,soft,1,0,true);
 hud::instruments d{ui};
 d.label(uc(hero.name),x+11,y-188,45,246,white,2);
 ui.text(uc(heroClasses[hero.classId].name),x+13,y-160,16,ui.accent,1,0,true);
 cyclePanel(ui,g,x,y);
 ui.text("SELECT TO START",left,y-86,14,ui.accent);
 for(int j=0;j<3;j++){
  const float topY=y+difficulties.top(j);
  const bool on=g.row==j;
  ui.rect(left,topY,difficulties.w,difficulties.pitch-7,on?ui.accent:0xbb201912);
  if(on)ui.rect(left-9,topY,4,55,ui.accent);
  ui.text(difficultyNames[j],left+18,topY+36,23,on?base:white);
  ui.text(std::to_string(Fauna::tierCount(j))+" adversaries",left+165,topY+34,17,on?base:soft);
  arrow(ui,left+419,topY+27,1,on?base:ui.accent);
 }
 ui.rect(left,y+phosphor.y,phosphor.w,phosphor.pitch,g.row==cycleUI::phosphorRow?ui.accent:0xbb201912);
 ui.text("NVG phosphor",left+18,y+175,20,g.row==cycleUI::phosphorRow?base:white);
 ui.text(g.prefs.greenNVG?"Green":"White",left+353,y+175,20,g.row==cycleUI::phosphorRow?base:ui.accent,1,1);
 for(int j:{-1,1})arrow(ui,left+353+j*65,y+168,j,g.row==cycleUI::phosphorRow?base:ui.accent);
 ui.text("Esc    Back",left,y+237,17,white);
 if(g.prefs.cycle.standard()&&g.standardBody()){
  const int best=g.prefs.records[pendingTier(g)],period=g.prefs.cycle.total();
  char score[80];
  snprintf(score,sizeof score,"%s best    %d d    %02d:%02d",difficultyNames[pendingTier(g)],
           best/period,(best%period)/60,best%60);
  ui.text(score,left+446,y+237,16,soft,1,2);
 }else ui.text(g.prefs.cycle.standard()?"Custom size    /    Records off":"Custom cycle    /    Records off",
            left+446,y+237,16,soft,1,2);
 footerRule(ui,x,y);
 bool focused=g.row>=cycleUI::firstRow;
 d.key("Tab",left+18,y+304,ui.accent);
 ui.text(focused?"Difficulty":"Light cycle",left+48,y+310,16,white);
 d.key("Up / Down",left+207,y+304,soft);
 ui.text("Select",left+266,y+310,16,white,0);
 d.key("Left / Right",left+396,y+304,soft);
 ui.text(focused?"Adjust "+std::to_string(CycleSettings::stepSeconds)+"s":"NVG filter",left+456,y+310,16,white,0);
 d.key("Enter",left+596,y+304,soft);
 ui.text(focused?"Done":g.row==cycleUI::phosphorRow?"Switch":"Start",left+630,y+310,16,white,0);
 ui.text(durationText(CycleSettings::minSeconds)+"   to   "+durationText(CycleSettings::maxSeconds)+" per phase",
      right,y+310,16,soft,1,2);
}
