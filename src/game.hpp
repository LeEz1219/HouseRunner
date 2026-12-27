#pragma once
#include "render.hpp"
#include "session.hpp"
#include "horror_render.hpp"
#include "fauna.hpp"
#include "title_accent.hpp"
#include "motion.hpp"
#include "audio.hpp"
#include "settings.hpp"
#include "roster.hpp"
#include "gpu.hpp"
#include <atomic>
#include <sstream>
inline const char* places[]={"Living room","Coffee table","Sofa passage","Plant cart","Work desk","TV console","Espresso bar","Kitchen","Pantry"};
inline const char* lights[]={"Bright","Theater","Night vision"};
inline const char* tiers[]={"Performance","Balanced","High"};
inline constexpr V mapSpots[]={{1.605f,.344f},{.346f,-.184f},{.674f,-.353f},{1.482f,-.305f},
 {2.039f,-.772f},{-.092f,.671f},{2.53f,.541f},{4.645f,.094f},{4.544f,-.492f}};
enum Page { Play,Pause,Map,Console,Cast,Bindings,Graphics,Title,Guide,SurvivalSetup,GameOver,ScareGuide };
inline constexpr Page tabs[]={Play,Cast,Bindings,Graphics,Map};
inline constexpr int resolutions[][2]={{640,360},{800,600},{960,540},{1024,768},{1280,720},{1280,800},{1366,768},{1440,900},{1600,900},{1680,1050},{1920,1080},{1920,1200},{2048,1152},{2560,1440},{2560,1600},{2880,1800},{3200,1800},{3440,1440},{3840,2160}};
inline constexpr int videoRows=10, bindRows=(ActionCount+1)/2;
inline constexpr int controlsOrder[]={Forward,Left,Back,Right,Sprint,Jump,Hover,Grip,Primary,Secondary,Respawn,Repair,TravelMap,Characters,
 Light1,Light2,Light3,ToggleHUD,Fullscreen,ToggleFPS,CycleQuality,ToggleSound,ToggleVSync,ToggleBlur,OpenConsole,PauseMenu,QuitGame,Ultimate,ClassTrait};
static_assert(std::size(controlsOrder)==ActionCount);
inline constexpr const char* mainLabels[]={"Exploration","Survival","Characters","Graphics","Controls & audio","Field guide","Quit"};
inline constexpr Page mainPages[]={Play,SurvivalSetup,Cast,Graphics,Bindings,Guide};
inline constexpr int mainCount=std::size(mainLabels);
inline constexpr float rowTop=-222,bindTop=-150,bindPitch=26.8f,videoPitch=47.f,menuTop=-37,menuPitch=42.5f;
// Four independent sliders occupy keyboard rows -4 through -1.
inline constexpr float sliderStart(int i){return -522.f+i*275;}
inline constexpr float sliderWidth=224;
inline float sliderPosition(const Settings& prefs,int i){
 return i==0?std::log(prefs.sensitivity/10.f)/std::log(40.f):prefs.slider(i)*.01f;
}
inline constexpr const char* heroSounds[]={"Charged shot","Secondary","Ultimate","Jump","Double jump","Wall grip","Flight","Hover","Charge","Footsteps","Quick shot","Class trait"};
static_assert(std::size(heroSounds)==HeroAudio::Trait+1);
// Whole milliseconds a menu frame should still sleep after presenting. With
// vsync the display sets the pace, and sleeping on top of it skips refreshes.
// Its 250 fps bound only matters if a driver returns without waiting.
inline U menuDelay(bool vsync,double elapsed){
 const double left=1./(vsync?250:60)-elapsed;
 return left>.001?U(left*1000):0;
}
inline int menuHit(float x,float y){
 if(x< -531||x> -170||y<menuTop||y>=menuTop+mainCount*menuPitch)return -1;
 return int((y-menuTop)/menuPitch);
}
// The keyboard and pointer share one list of focus targets. Drawing and
// input use the same logical coordinates, including on letterboxed screens.
namespace cycleUI {
 inline constexpr int firstRow=4,rows=7;
 inline constexpr float top=-14,pitch=83,height=77,track=114,width=338;
 inline constexpr float knobY(int i){return top+pitch*i+54;}
 inline constexpr int steps=(CycleSettings::maxSeconds-CycleSettings::minSeconds)/CycleSettings::stepSeconds;
 inline float position(int seconds){
  return float(seconds-CycleSettings::minSeconds)/(CycleSettings::maxSeconds-CycleSettings::minSeconds);
 }
 inline bool reset(float x,float y){return x>=398&&x<=511&&y>=-75&&y<=-40;}
}
inline int setupHit(float x,float y){
 if(x>=-531&&x<=-85){
  if(y>=-70&&y<116)return int((y+70)/62);
  if(y>=141&&y<195)return 3;
 }
 using namespace cycleUI;
 if(x>=4&&x<=517&&y>=top&&y<top+3*pitch){
  int phase=int((y-top)/pitch);
  if(y<top+pitch*phase+height)return firstRow+phase;
 }
 return -1;
}
inline constexpr int graphicsOrder[]={8,0,1,2,3,4,5,6,7,9};
inline constexpr const char* graphicsLabels[]={"Render resolution","Display mode","Detail preset","Vertical sync","Lens blur","FPS and timing","Sound","Room lighting","Graphics processor","NVG phosphor"};
struct UI;
struct Game {
 Renderer& r;
 Motion m;
 Fauna fauna;
 Session run;
 HorrorRender horror;
 int windTicks=0,initialLocation=1,explorationLight=0;
 bool newRecord=false,directorHud=false;
 void beginRun(bool live,int tier,uint32_t seed=0);
 void returnToTitle();
 void toggleNVG();
 void survivalLight();
 void refreshOnKill(int before);
 void ultimate();
 int traitLeft=0,traitCooldown=0,traitTotal=0,ultimatePose=0;
 float previewTrait=0,calmTime=0;
 bool activeTrait(int cls)const{return traitLeft>0&&roster[prefs.model].classId==cls;}
 void useTrait();
 void tickTrait();
 void endTrait();
 void applyTraitArt();
 void selectClass(int offset);
 void selectMember(int delta);
 void selectClick(float x,float y);
 int setupTier=1;
 int pendingTier() const{return row<3?row:setupTier;}
 void setupFocus(int next){setupTier=pendingTier();row=next;}
 void cycleStep(int phase,int delta);
 void setupClick(float x,float y);
 void endClick(float x,float y);
 int specimenId=0,clip=1,scareEntry=0;
 float auditionAge=-1;
 void previewScare(int id);
 void scareClick(float x,float y);
 void guideClip(int id);
 void guideClick(float x,float y);
 void guideStep(int delta);
 Damage d;
 Beast beast,preview;
 Settings prefs;
 bool persist=false,dragging=false,showBox=false;
 int sliderDrag=-1,soundChoice=2;
 void slide(int i,float x);
 void endSlide();
 void sampleHero(int action);
 void togglePreviewFlight();
 int row=0,binding=-1,candidate=0,scaleChoice=100,boxChoice=100;
 float yaw=.58f,previewAge=0,previewAttack=0;
 std::string gpu,warning;
 int activeGpu=0;
 bool front=false,restart=false,previewFlight=false;
 bool pendingGpu()const{return activeGpu!=prefs.gpu;}
 int aimDrag=-1;
 bool jumpDown=false,allowThrust=false,hoverDown=false,queuedJump=false,tapPrimed=false;
 U lastTap=0;
 float pressedFor=0,flightBlend=0;
 void resetGesture();
 void selectMain(int item);
 void cycleHero(int delta);
 void relaunch();
 void jumpKey(bool down,U now);
 void titleScene(float dt,int width,int height);
 std::string key(int a)const{return keyName(prefs.keys[a]);}
 // Personal bests compare the default 100% body and hitbox only.
 bool standardBody()const{return prefs.size==100&&prefs.hitbox==100;}
 // Preference writes flush to disk, so group them outside of play. Records,
 // restarts and exit write at once.
 static constexpr float saveQuiet=.5f,saveRetry=2.f;
 // unsaved stays set until a write succeeds. saveFailed marks a failed
 // streak, which the results card shows and later attempts repeat quietly.
 bool unsaved=false,saveFailed=false;
 float saveDelay=0;
 void saveSettings(){unsaved=persist;saveDelay=saveQuiet;}
 void settleSettings(float dt);
 bool flushSettings(bool quiet=false);
 bool equip(int who,int scale,int box,bool start=false);
 bool held(int action,const B* keys,U mouse)const;
 void choose(int index);
 void resizeDisplay(Window* win);
 void video(Window* win,int option,int delta);
 void click(Window* win,float x,float y);
 bool menuKey(Window* win,int scan,int action);
 void attack(bool secondary);
 // Clear eligibility for a record at another speed, body or hitbox size.
 void qualify();
 // Warn about, then stop ranking, time on the roof without a way to follow.
 void checkReach();
 // Survival presses made during recovery. Primary waits for as long as it is
 // held, secondary for the last secondaryBuffer ticks.
 bool primaryQueued=false,secondaryQueued=false;
 // Bit 0 is the fixed left button, bit 1 the bound key. The shot fires when
 // the last one is released.
 int primaryHeld=0;
 void queuedAttacks();
 void impacts(int count,int serial);
 void posePreview(float dt);
 void paint(UI& ui,float dt,int width,int height);
 Audio audio{};
 static constexpr float titleA=64.f*60/Score::bpm[0],titleB=64.f*60/Score::bpm[10];
 float titleSeconds=0,introSeconds=0;
 bool resultPortrait=false;
 // Combat inputs still arrive just after a defeat, and Space is both Jump and
 // confirm. The results card ignores confirms until it has been up this long.
 static constexpr float resultGuard=.6f;
 float resultAge=0;
 bool resultsReady()const{return resultAge>=resultGuard;}
 bool intro=false;
 int danger=0,dangerHold=0;
 int pressure();
 void updateDanger();
 int musicScene(float dt);
 void handleInput(Window* win,Event e);
 std::atomic<bool> muted{false};
 bool playing=true,fullscreen=false,stats=false,hud=true,charging=false,jump=false;
 bool sound=false,vsync=true,captured=true;
 int mode=0,frames=0,cursor=0,selected=0;
 Page page=Play;
 float age=0,dtBank=0,rate=1,elapsed=0,fps=0,noticeTime=0,vertical=0;
 std::string line,note;
 std::vector<std::string> log,history;
 explicit Game(Renderer& r):r(r),m(r.room),fauna(m),d(r.room){d.motion=&m;d.fauna=&fauna;fauna.audio=&audio.fauna;fauna.enabled=false;}
 void popup(std::string s){note=s;noticeTime=2;}
 void output(std::string s);
 void change(Page p);
 void travel(int id);
 void repair();
 void light(int i);
 void quality(int i);
 void fire(float radius,bool stomp);
 void command(std::string s);
 void input(Window* win,Event e);
 void animate(float dt);
 void tick(float dt,float walk,float strafe,bool sprint);
};
struct UI {
 TitleAccent titleAccent;
 U accent=0xffd4f464;
 void guide(Game& g,float x,float y);
 void showcaseScares(Game& g,float x,float y);
 void vitals(Game& g,float x,float y,const std::string& area);
 void meters(Game& g,float x,float y);
 void results(Game& g,float x,float y);
 struct Point {float x,y,u,v; U c;};
 std::vector<Point> v;
 Program prog;
 U font,plan,array,stream;
 float logicalScale=1;
 void disc(V p,float radius,U color,float pixelScale);
 float widths[3][96],w=1280,h=720;
 void init();
 void draw(Game& g,int width,int height);
 void rect(float x,float y,float width,float height,U c);
 void quad(Point a,Point b,Point c,Point d);
 void line(float x,float y,float X,float Y,float thickness,U c);
 void ring(float x,float y,float radius,float thickness,U c,float part=1);
 float length(const std::string& s,float size,int font);
 float text(const std::string& s,float x,float y,float size,U c,int face=1,int align=0,bool shadow=false);
 void title(Game& g,float x,float y);
 void panel(Game& g,float x,float y);
 void selectHero(Game& g,float x,float y);
 void badge(std::string key,float x,float y,bool on=false);
};
