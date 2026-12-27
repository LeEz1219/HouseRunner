#include "game.hpp"

using std::string;

void Game::resetGesture(){
 aimDrag=-1;
 jump=jumpDown=allowThrust=queuedJump=tapPrimed=hoverDown=false;
 primaryQueued=secondaryQueued=false;primaryHeld=0;
 lastTap=0;pressedFor=0;
}
void Game::jumpKey(bool down,U now){
 if(!down){jumpDown=allowThrust=false;pressedFor=0;return;}
 if(jumpDown)return;
 // Event timestamps preserve double taps batched into a single rendered frame.
 const bool second=tapPrimed&&U(now-lastTap)<=320;
 lastTap=now;tapPrimed=!second;
 jumpDown=true;allowThrust=second;pressedFor=0;
 if(m.pose.grounded||second){
  if(jump)queuedJump=second;
  jump=true;
 }
}
void Game::relaunch(){
 if(!pendingGpu())return;
 if(flushSettings()){restart=true;playing=false;}
}

bool Game::held(int action,const B* keys,U mouse)const{
 int k=prefs.keys[action];
 if(k==Key::LeftShift&&action==Sprint&&keys[Key::RightShift]&&prefs.action(Key::RightShift)<0)return true;
 return k<Key::Count?keys[k]!=0:(mouse&Mouse::bit(k))!=0;
}
void Game::resizeDisplay(Window* win){
 r.seq=0;r.desiredWidth=prefs.width;r.desiredHeight=prefs.height;
 if(!win||fullscreen)return;
 int width=prefs.width,height=prefs.height;
 // Leave the window manager enough space for its frame when supersampling.
 int bounds[4]{};
 if(SDL_GetDisplayUsableBounds(SDL_GetWindowDisplayIndex(win),bounds)==0&&bounds[2]>400&&bounds[3]>300){
  float scale=std::min({1.f,(bounds[2]-24.f)/width,(bounds[3]-64.f)/height});
  width=int(width*scale);height=int(height*scale);
 }
 SDL_SetWindowSize(win,width,height);
 SDL_SetWindowPosition(win,Sdl::Centered,Sdl::Centered);
}
void Game::video(Window* win,int option,int delta){
 if(page==Graphics)audio.event(Audio::Adjust);
 switch(option){
  case 0:{
   constexpr int n=std::size(resolutions);
   int index=0;while(index<n&&resolutions[index][0]<prefs.width)index++;
   while(index<n&&resolutions[index][0]==prefs.width&&resolutions[index][1]<prefs.height)index++;
   if(delta<0)index=(index+n-1)%n;
   else if(index<n&&resolutions[index][0]==prefs.width&&resolutions[index][1]==prefs.height)++index;
   prefs.width=resolutions[index%n][0];prefs.height=resolutions[index%n][1];
   resizeDisplay(win);break;
  }
  case 1:
   if(win&&SDL_SetWindowFullscreen(win,fullscreen?0:Sdl::DesktopFullscreen)!=0){popup("Failed to change display mode");return;}
   fullscreen=!fullscreen;resizeDisplay(win);break;
  case 2:quality((r.quality+3+delta)%3);return;
  case 3:
   if(SDL_GL_SetSwapInterval(vsync?0:1)!=0){popup("Driver rejected the swap interval");return;}
   vsync=SDL_GL_GetSwapInterval()!=0;popup(vsync?"VSync on":"VSync off");break;
  case 4:r.aperture=r.aperture?0:.65f;popup(r.aperture?"Lens blur on":"Lens blur off");break;
  case 5:stats=!stats;break;
  case 6:muted=!muted;popup(muted?"Muted":sound?"Audio on":"No audio device");break;
  case 9:toggleNVG();return;
  case 7:light(run.survival?0:(mode+3+delta)%3);return;
  case 8:
#ifndef __linux__
   popup("GPU selection is managed by the operating system");return;
#else
   prefs.gpu=(prefs.gpu+delta+4)%4;noticeTime=0;
   if(!pendingGpu())warning.clear();
   break;
#endif
  default:return;
 }
 saveSettings();
}
void Game::endSlide(){
 if(sliderDrag<0)return;
 sliderDrag=-1;
 saveSettings();
}

bool Game::pointer(Window* win,int px,int py,float& x,float& y)const{
 if(!win)return false;
 int w,h;SDL_GetWindowSize(win,&w,&h);
 const float scale=std::min(w/1200.f,h/720.f);
 if(!(scale>0))return false;
 x=(px-w*.5f)/scale;y=(py-h*.5f)/scale;
 return true;
}
void Game::click(Window* win,float x,float y){endSlide();screen().click(*this,win,x,y);}
bool Game::menuKey(int k){
 if(k==Key::Escape)change(front?Title:Play);
 else if(k==Key::Backquote&&!front)change(Console);
 else return false;
 return true;
}
bool Game::hotkey(Window* win,int action){
 switch(action){
  case PauseMenu:change(page==Play?Pause:Play);break;
  case Characters:change(Cast);break;
  case TravelMap:change(Map);break;
  case OpenConsole:change(Console);break;
  case Fullscreen:video(win,1,1);break;
  case ToggleFPS:video(win,5,1);break;
  case ToggleVSync:video(win,3,1);break;
  case CycleQuality:video(win,2,1);break;
  case ToggleSound:video(win,6,1);break;
  case ToggleBlur:video(win,4,1);break;
  case Light1:case Light2:case Light3:light(action-Light1);break;
  case Repair:repair();break;
  default:return false;
 }
 return true;
}
void Game::input(Window* win,Event e){
 // Compare the resolved UI action, so remapped keys, mouse and keyboard
 // navigation share the same cues. Ignore pointer movement within a row.
 const Page old=page;
 const int cursorRow=row,hero=candidate,location=map.selected,bind=bindings.binding;
 const int speed=prefs.sensitivity,music=prefs.music,effects=prefs.sfx,scares=prefs.scares,size=cast.scale,box=cast.box;
 const bool green=prefs.greenNVG;
 const auto cycle=prefs.cycle.seconds;
 handleInput(win,e);
 if(page!=old||!screen().cues())return;
 if(speed!=prefs.sensitivity||music!=prefs.music||effects!=prefs.sfx||scares!=prefs.scares||box!=cast.box||size!=cast.scale||
    cycle!=prefs.cycle.seconds||(green!=prefs.greenNVG&&page!=Graphics))audio.event(Audio::Adjust);
 else if(bindings.binding!=bind)audio.event(e.type==EventType::KeyDown&&e.key.scan==Key::Escape?Audio::Back:Audio::Confirm);
 else if(hero!=candidate||location!=map.selected||cursorRow!=row)audio.event(Audio::Navigate);
}
void Game::handleInput(Window* win,Event e){
 const bool mouse=e.type==EventType::ButtonDown||e.type==EventType::ButtonUp;
 const bool down=e.type==EventType::ButtonDown||e.type==EventType::KeyDown;
 const int code=mouse?Mouse::Base+e.button.id:e.key.scan;
 Screen& open=screen();
 switch(e.type){
  case EventType::Quit:endSlide();playing=false;return;
  case EventType::WindowChange:
   if(e.win.id==WindowChange::FocusLost){endSlide();dragging=false;if(page==Play)change(Pause);}
   if(e.win.id==WindowChange::Close){endSlide();playing=false;}
   return;
  case EventType::Text:open.type(e.text);return;
  case EventType::Motion:{
   float x,y;
   if(sliderDrag<0)open.motion(*this,win,e);
   else if(pointer(win,e.motion.x,e.motion.y,x,y))open.slide(*this,sliderDrag,x);
   return;
  }
  case EventType::Wheel:open.wheel(*this,e.wheel.y*(e.wheel.flipped?-1:1));return;
  case EventType::ButtonDown:case EventType::ButtonUp:case EventType::KeyDown:case EventType::KeyUp:break;
  default:return;
 }
 if(sliderDrag>=0&&code==Mouse::Left&&!down){
  float x,y;
  if(pointer(win,e.button.x,e.button.y,x,y))open.slide(*this,sliderDrag,x);
  endSlide();return;
 }
 const bool repeat=!mouse&&e.key.repeat;
 if(repeat&&!open.repeats(*this,code))return;
 // F11 works everywhere, including pages that consume all input below.
 if(code==Key::F11&&down){if(!repeat)video(win,1,1);return;}
 const Press press{code,prefs.action(code),down,e.time};
 if(open.capture(*this,win,press))return;
 if(code==Mouse::Left&&!down)dragging=false;
 float x,y;
 if(code==Mouse::Left&&down&&win){
  if(pointer(win,e.button.x,e.button.y,x,y))click(win,x,y);
 }else if(down)open.key(*this,win,code,press.action);
}
