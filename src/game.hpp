#pragma once
#include "render.hpp"
#include "session.hpp"
#include "horror_render.hpp"
#include "fauna.hpp"
#include "title_accent.hpp"
#include "motion.hpp"
#include "audio.hpp"
#include "settings.hpp"
#include "screens.hpp"
#include "roster.hpp"
#include "gpu.hpp"
#include <atomic>
#include <sstream>
inline const char* places[]={"Living room","Coffee table","Sofa passage","Plant cart","Work desk","TV console","Espresso bar","Kitchen","Pantry"};
inline const char* lights[]={"Bright","Theater","Night vision"};
inline const char* tiers[]={"Performance","Balanced","High"};
inline constexpr V mapSpots[]={{1.605f,.344f},{.346f,-.184f},{.674f,-.353f},{1.482f,-.305f},
 {2.039f,-.772f},{-.092f,.671f},{2.53f,.541f},{4.645f,.094f},{4.544f,-.492f}};
inline constexpr int resolutions[][2]={{640,360},{800,600},{960,540},{1024,768},{1280,720},{1280,800},{1366,768},{1440,900},{1600,900},{1680,1050},{1920,1080},{1920,1200},{2048,1152},{2560,1440},{2560,1600},{2880,1800},{3200,1800},{3440,1440},{3840,2160}};
inline constexpr const char* heroSounds[]={"Charged shot","Secondary","Ultimate","Jump","Double jump","Wall grip","Flight","Hover","Charge","Footsteps","Quick shot","Class trait"};
static_assert(std::size(heroSounds)==HeroAudio::Trait+1);
// Whole milliseconds a menu frame should still sleep after presenting. With
// vsync the display sets the pace, and sleeping on top of it skips refreshes.
// Its 250 fps bound only matters if a driver returns without waiting.
inline U menuDelay(bool vsync,double elapsed){
 const double left=1./(vsync?250:60)-elapsed;
 return left>.001?U(left*1000):0;
}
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
 Damage d;
 Beast beast,preview;
 Settings prefs;
 bool persist=false,dragging=false;
 int sliderDrag=-1,soundChoice=2;
 void slide(int i,float x){screen().slide(*this,i,x);}
 void endSlide();
 void sampleHero(int action);
 void togglePreviewFlight();
 int row=0; // the cursor of whichever menu is open
 int candidate=0;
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
 // Logical coordinates of a pointer event. False without a window.
 bool pointer(Window* win,int px,int py,float& x,float& y)const;
 void click(Window* win,float x,float y);
 // Esc and backquote on the pages between the title or a run and the player.
 bool menuKey(int code);
 // Bindings that work both in play and on the pause page.
 bool hotkey(Window* win,int action);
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
 // Pose the hero, collect the visible wildlife and render the room.
 void apartment(float dt,int width,int height);
 void paint(UI& ui,float dt,int width,int height);
 Audio audio{};
 static constexpr float titleA=64.f*60/Score::bpm[0],titleB=64.f*60/Score::bpm[10];
 float titleSeconds=0,introSeconds=0;
 bool intro=false;
 int danger=0,dangerHold=0;
 int pressure();
 void updateDanger();
 int musicScene(float dt);
 void handleInput(Window* win,Event e);
 std::atomic<bool> muted{false};
 bool playing=true,fullscreen=false,stats=false,hud=true,charging=false,jump=false;
 bool sound=false,vsync=true,captured=true;
 int mode=0,frames=0;
 Page page=Play;
 PlayScreen play;
 PauseScreen pause;
 MapScreen map;
 ConsoleScreen console;
 CastScreen cast;
 BindingsScreen bindings;
 GraphicsScreen graphics;
 TitleScreen title;
 GuideScreen guide;
 SetupScreen setup;
 ResultsScreen results;
 ScareScreen scareGuide;
 Screen* const screens[PageCount]={&play,&pause,&map,&console,&cast,&bindings,&graphics,
                                   &title,&guide,&setup,&results,&scareGuide};
 Screen& screen(){return *screens[page];}
 float age=0,dtBank=0,rate=1,elapsed=0,fps=0,noticeTime=0,vertical=0;
 std::string note;
 explicit Game(Renderer& r):r(r),m(r.room),fauna(m),d(r.room){d.motion=&m;d.fauna=&fauna;fauna.audio=&audio.fauna;fauna.enabled=false;}
 void popup(std::string s){note=s;noticeTime=2;}
 void output(std::string s){console.print(std::move(s));}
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
 void vitals(Game& g,float x,float y,const std::string& area);
 void meters(Game& g,float x,float y);
 void minimap(const Motion& motion);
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
 void fill(float x,float y,Box b,U c){rect(x+b.x,y+b.y,b.w,b.h,c);} // x and y are the centre
 void quad(Point a,Point b,Point c,Point d);
 void line(float x,float y,float X,float Y,float thickness,U c);
 void ring(float x,float y,float radius,float thickness,U c,float part=1);
 float length(const std::string& s,float size,int font);
 float text(const std::string& s,float x,float y,float size,U c,int face=1,int align=0,bool shadow=false);
 void badge(std::string key,float x,float y,bool on=false);
};
// The name of the part of the apartment around p, in capitals.
std::string areaName(V p);
