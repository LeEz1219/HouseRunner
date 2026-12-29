#pragma once
// The interface that every page of the game implements.
#include "sdl.hpp"
struct Game;
struct UI;

// Game::screens lists the screens in this order.
enum Page { Play,Pause,Map,Console,Cast,Bindings,Graphics,Title,Guide,SurvivalSetup,GameOver,ScareGuide,PageCount };

// Layout is in logical pixels from the centre of the window. Define each
// control once, then paint it and hit-test it with the same value.
struct Box {
 float x,y,w,h;
 constexpr bool holds(float px,float py)const{return px>=x&&px<=x+w&&py>=y&&py<=y+h;}
};
// Rows of equal height, `pitch` apart. A click in the gap below a row counts
// as that row, and the last pixel line belongs to nothing.
struct Rows {
 float x,y,w,pitch;
 int count;
 constexpr float top(int row)const{return y+pitch*row;}
 constexpr int at(float px,float py)const{
  return px<x||px>x+w||py<y||py>=y+count*pitch?-1:int((py-y)/pitch);
 }
};

// A key or mouse button going down or up.
struct Press {
 int code;   // from Key or Mouse
 int action; // the Action bound to that code, or -1
 bool down;
 U time;     // event timestamp in milliseconds
};

// Game sends input to the open screen only. State that a single screen needs
// lives in that screen. State shared by several, such as the menu cursor
// Game::row and the hero preview, stays in Game.
struct Screen {
 virtual ~Screen()=default;
 virtual void enter(Game&,Page /*from*/){}
 virtual void leave(Game&){}
 // First refusal on every press and release. Return true to keep it.
 virtual bool capture(Game&,Window*,const Press&){return false;}
 virtual void key(Game&,Window*,int /*code*/,int /*action*/){}
 virtual void click(Game&,Window*,float /*x*/,float /*y*/){}
 virtual void motion(Game&,Window*,const Event&){}
 virtual void wheel(Game&,int /*turn*/){}
 virtual void slide(Game&,int /*slider*/,float /*x*/){}
 virtual void type(const char* /*text*/){}
 // Whether a held key repeats here.
 virtual bool repeats(const Game&,int /*code*/)const{return false;}
 // Whether Game::input adds the menu sounds. Off where the screen has its own.
 virtual bool cues()const{return true;}
 // Advance by dt and render what lies behind the interface. The default is
 // the apartment, standing still.
 virtual void scene(Game&,float dt,int width,int height);
 // Paint the interface. x and y are the centre of the window.
 virtual void draw(UI&,Game&,float x,float y)=0;
};
