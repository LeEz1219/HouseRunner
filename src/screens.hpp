#pragma once
// The twelve screens. Each one's input and drawing sit together in the file
// named above it.
#include "screen.hpp"
#include "settings.hpp"
#include <cmath>
#include <string>
#include <vector>

// play.cpp
struct PlayScreen : Screen {
 void enter(Game&,Page from)override;
 bool capture(Game&,Window*,const Press&)override;
 void motion(Game&,Window*,const Event&)override;
 void wheel(Game&,int turn)override;
 bool cues()const override{return false;}
 void scene(Game&,float dt,int width,int height)override;
 void draw(UI&,Game&,float x,float y)override;
};

// map.cpp
struct MapScreen : Screen {
 int selected=0;
 void enter(Game&,Page from)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 void draw(UI&,Game&,float x,float y)override;
};

// console.cpp
struct ConsoleScreen : Screen {
 std::string line;
 std::vector<std::string> log,history;
 int cursor=0; // the history entry on the input line
 void print(std::string text);
 void enter(Game&,Page from)override;
 void leave(Game&)override;
 bool capture(Game&,Window*,const Press&)override;
 void type(const char* text)override;
 bool repeats(const Game&,int)const override{return true;}
 bool cues()const override{return false;}
 void draw(UI&,Game&,float x,float y)override;
};

// panel.cpp. Pause, Characters, Controls and Graphics share a frame with a
// line for notices. All but Pause have a strip of tabs along the top.
struct PanelScreen : Screen {
 void draw(UI&,Game&,float x,float y)final;
protected:
 virtual void heading(UI&,Game&,float x,float y);
 virtual void content(UI&,Game&,float x,float y)=0;
 bool clickTab(Game&,float x,float y);
};
struct PauseScreen : PanelScreen {
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
protected:
 void heading(UI&,Game&,float x,float y)override;
 void content(UI&,Game&,float x,float y)override;
};
struct BindingsScreen : PanelScreen {
 int binding=-1; // the action waiting for its new key
 void enter(Game&,Page from)override;
 void leave(Game&)override{binding=-1;}
 bool capture(Game&,Window*,const Press&)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 void slide(Game&,int slider,float x)override;
 bool repeats(const Game&,int code)const override;
protected:
 void content(UI&,Game&,float x,float y)override;
};
struct GraphicsScreen : PanelScreen {
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
protected:
 void content(UI&,Game&,float x,float y)override;
};

// selection.cpp
struct CastScreen : PanelScreen {
 int scale=100,box=100; // the size and hitbox on offer, in percent
 bool showBox=false;
 void selectClass(Game&,int index);
 void selectMember(Game&,int delta);
 void enter(Game&,Page from)override;
 void leave(Game&)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 void motion(Game&,Window*,const Event&)override;
 void wheel(Game&,int turn)override;
 void scene(Game&,float dt,int width,int height)override;
protected:
 void content(UI&,Game&,float x,float y)override;
};

// title.cpp
struct TitleScreen : Screen {
 void select(Game&,int item);
 void cycleHero(Game&,int delta);
 void enter(Game&,Page from)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 void motion(Game&,Window*,const Event&)override;
 void scene(Game&,float dt,int width,int height)override;
 void draw(UI&,Game&,float x,float y)override;
};
struct SetupScreen : Screen {
 int tier=1; // the difficulty to return to from the clock sliders
 int pendingTier(const Game&)const;
 void focus(Game&,int row);
 void step(Game&,int phase,int delta); // phase -1 restores the standard clock
 void enter(Game&,Page from)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 void motion(Game&,Window*,const Event&)override;
 void wheel(Game&,int turn)override;
 void slide(Game&,int slider,float x)override;
 bool repeats(const Game&,int code)const override;
 void scene(Game&,float dt,int width,int height)override;
 void draw(UI&,Game&,float x,float y)override;
};

// guide.cpp
struct GuideScreen : Screen {
 int specimen=0,clip=1;
 void play(Game&,int id);
 void step(Game&,int delta);
 void enter(Game&,Page from)override;
 void leave(Game&)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 void motion(Game&,Window*,const Event&)override;
 void wheel(Game&,int turn)override;
 bool cues()const override{return false;}
 void scene(Game&,float dt,int width,int height)override;
 void draw(UI&,Game&,float x,float y)override;
};
struct ScareScreen : Screen {
 int entry=0;
 float age=-1; // seconds into the preview, or -1
 void preview(Game&,int id); // -1 stops it
 void leave(Game&)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 bool cues()const override{return false;}
 void scene(Game&,float dt,int width,int height)override;
 void draw(UI&,Game&,float x,float y)override;
};

// results.cpp
struct ResultsScreen : Screen {
 // Combat inputs still arrive just after a defeat, and Space is both Jump and
 // confirm. The card ignores confirms until it has been up this long.
 static constexpr float guard=.6f;
 float age=0;
 bool portrait=false; // the killer's picture has been rendered
 bool ready()const{return age>=guard;}
 void enter(Game&,Page from)override;
 void key(Game&,Window*,int code,int action)override;
 void click(Game&,Window*,float x,float y)override;
 void scene(Game&,float dt,int width,int height)override;
 void draw(UI&,Game&,float x,float y)override;
};

// Layout that the regression tests also use to aim their clicks.
inline constexpr int bindRows=(ActionCount+1)/2;
inline constexpr float rowTop=-222,bindTop=-150,bindPitch=26.8f,videoPitch=47.f,menuTop=-37,menuPitch=42.5f;
// Four independent sliders occupy keyboard rows -4 through -1.
inline constexpr float sliderStart(int i){return -522.f+i*275;}
inline constexpr float sliderWidth=224;
// The survival setup screen. The keyboard and pointer share one list of rows:
// three difficulties, the night vision phosphor, then the three phases.
namespace cycleUI {
 inline constexpr int phosphorRow=3,firstRow=4,rows=7;
 inline constexpr float top=-14,pitch=83,height=77,track=114,width=338;
 inline constexpr float stepper=29; // from each end of a track to its - and + buttons
 inline constexpr float knobY(int i){return top+pitch*i+54;}
 inline constexpr int steps=(CycleSettings::maxSeconds-CycleSettings::minSeconds)/CycleSettings::stepSeconds;
 inline float position(int seconds){
  return float(seconds-CycleSettings::minSeconds)/(CycleSettings::maxSeconds-CycleSettings::minSeconds);
 }
}
