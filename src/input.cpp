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
void Game::selectMain(int item){
 if(item==mainCount-1){playing=false;return;}
 if(item<0||item>=mainCount-1)return;
 if(item==0)beginRun(false,run.difficulty);else change(mainPages[item]);
}
void Game::cycleHero(int delta){
 int next=(prefs.model+delta+heroCount)%heroCount;
 if(equip(next,prefs.size,prefs.hitbox,true)){
  choose(next);preview.flight=1;saveSettings();
 }
}
void Game::relaunch(){
 if(!pendingGpu())return;
 if(flushSettings()){restart=true;playing=false;}
}

bool Game::held(int action,const B* keys,U mouse)const{
 int k=prefs.keys[action];
 if(k==225&&action==Sprint&&keys[229]&&prefs.action(229)<0)return true;
 return k<512?keys[k]!=0:(mouse&(1u<<(k-513)))!=0;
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
 SDL_SetWindowPosition(win,0x2fff0000,0x2fff0000);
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
   if(win&&SDL_SetWindowFullscreen(win,fullscreen?0:0x1001)!=0){popup("Failed to change display mode");return;}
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
void Game::slide(int i,float x){
 if(page==SurvivalSetup){
  float amount=clamp((x-cycleUI::track)/cycleUI::width,0,1);
  prefs.cycle.seconds[i]=CycleSettings::minSeconds+
        int(std::lround(cycleUI::steps*amount))*CycleSettings::stepSeconds;
  return;
 }
 const float t=clamp((x-sliderStart(i))/sliderWidth,0,1);
 // A logarithmic slider devotes most of the track to precise slow aiming.
 if(i==0)prefs.sensitivity=int(std::lround(10*std::pow(40.f,t)));
 else prefs.slider(i)=int(std::lround(100*t));
}
void Game::endSlide(){
 if(sliderDrag<0)return;
 sliderDrag=-1;
 saveSettings();
}
void Game::click(Window* win,float x,float y){
 endSlide();
 if(page==ScareGuide){scareClick(x,y);return;}
 if(page==GameOver){endClick(x,y);return;}
 if(page==SurvivalSetup){setupClick(x,y);return;}
 if(page==Pause&&x>=-540&&x<=-305&&y>=263&&y<=307){returnToTitle();return;}
 if(page==Guide){guideClick(x,y);return;}
 if(page==Pause&&x>=259&&x<=540&&y>=263&&y<=307){change(Guide);return;}
 if(page==Title){
  if(y>=168&&y<=252&&x>=42&&x<=525){
   if(x<133)cycleHero(-1);else if(x>434)cycleHero(1);else change(Cast);
  }else selectMain(menuHit(x,y));
  return;
 }
 if(page==Graphics&&pendingGpu()&&x>=146&&x<=540&&y>=183&&y<=240){relaunch();return;}
 if(page==Map){
  x+=520;y+=258;
  for(int i=0;i<9;i++){
   V p=mapSpots[i];
   float a=364+(p.x-2.335f)*728/8.5f,b=309.75f-(p.y-.61f)*728/8.5f;
   if((x>=753&&x<=1040&&y>=105+45*i&&y<=146+45*i)||std::hypot(x-a,y-b)<18){
    travel(i);change(Play);return;
   }
  }
  if(x>=770&&y<82)change(Play);
  return;
 }
 if(page!=Pause&&y>=-301&&y<=-253&&x>=-540&&x<540){
  int tab=int(x+540)/180;
  if(tab==5)playing=false;
  else if(front&&tab==4)beginRun(false,run.difficulty);
  else if(front&&tab==0)change(Title);
  else change(tabs[tab]);
  return;
 }
 if(page==Pause&&x>=86&&x<=540&&y>=-205&&y<239){
  int i=int(y+205)/74;
  if(i==5)playing=false;else change(tabs[i]);
 }else if(page==Bindings){
  if(front&&x>=10&&x<=540&&y>=bindTop+14*bindPitch&&y<bindTop+15*bindPitch){
   change(SurvivalSetup);setupFocus(cycleUI::firstRow);return;
  }
  if(x>=296&&x<=540&&y>=264&&y<=306){prefs.defaults();popup("Default controls restored");saveSettings();}
  if(!((x>=-540&&x<=-10)||(x>=10&&x<=540)))return;
  if(y>=rowTop&&y<bindTop-5){
   int col=int((x+540)/275);
   if(x+540-col*275>255)return;
   row=col-4;noticeTime=0;
   if(y>=rowTop+29){sliderDrag=row+4;slide(sliderDrag,x);}
   return;
  }
  if(y>=bindTop&&y<bindTop+bindRows*bindPitch){
   int id=int((y-bindTop)/bindPitch)+(x>0?bindRows:0);
   if(id<ActionCount){row=id;binding=controlsOrder[id];noticeTime=0;}
  }
 }else if(page==Graphics&&x>=-540&&x<=100&&y>=rowTop&&y<rowTop+videoRows*videoPitch){
  row=int((y-rowTop)/videoPitch);video(win,graphicsOrder[row],x< -220?-1:1);
 }else if(page==Cast)selectClick(x,y);
}
bool Game::menuKey(Window* win,int k,int action){
 if(page==ScareGuide){
  if(k==41&&auditionAge>=0){previewScare(-1);return true;}
  if(k==41||k==43){change(Guide);return true;}
  if(k>=79&&k<=82){
   previewScare(-1);
   scareEntry=(scareEntry+30+(k==79?10:k==80?-10:k==81?1:-1))%30;
  }
  if(k==40||k==44)previewScare(scareEntry);
  return true;
 }
 if(page==GameOver){
  if(k==41)returnToTitle();
  else if((k==40||k==44)&&resultsReady()){if(row==0)beginRun(true,run.difficulty);else returnToTitle();}
  else if(k>=79&&k<=82)row=1-row;
  return true;
 }
 if(page==SurvivalSetup){
  using namespace cycleUI;
  endSlide();
  if(k==41){change(Title);row=1;}
  else if(k==43)setupFocus(row<firstRow?firstRow:pendingTier());
  else if(k==81||k==82)setupFocus((row+(k==81?1:rows-1))%rows);
  else if(k==79||k==80){
   if(row>=firstRow)cycleStep(row-firstRow,k==79?1:-1);
   else toggleNVG();
  }else if(k==40||k==44){
   if(row<3)beginRun(true,row);
   else if(row==3)toggleNVG();
   else setupFocus(pendingTier());
  }else if(k==58)cycleStep(-1,0);
  else if(k>=30&&k<=32)beginRun(true,k-30);
  return true;
 }
 if(k==41){
  if(page!=Title)change(front?Title:(page==Play||page==Guide)?Pause:Play);
  return true;
 }
 if(page==Guide){
  if(k==43){change(ScareGuide);return true;}
  if(k==75||k==78)guideStep(k==78?20:-20);
  if(k==81||k==82)guideStep(k==81?1:-1);
  if(k==79||k==80)yaw+=k==79?.22f:-.22f;
  if(k==44)guideClip((clip+1)%6);
  if(k>=30&&k<=35)guideClip(k-30);
  return true;
 }
 if((page==Pause||page==Title)&&k==10){change(Guide);return true;}
 if(page==Title){
  if(k==81||k==82)row=(row+(k==81?1:mainCount-1))%mainCount;
  else if(k==79||k==80)cycleHero(k==79?1:-1);
  else if(k==40||k==44)selectMain(row);
  else if(action==Characters)change(Cast);
  return true;
 }
 if(k==53&&!front){change(Console);return true;}
 // Menu navigation has priority over gameplay bindings on these pages.
 if(page==Map){
  if(k==81||k==82)selected=(selected+(k==81?1:8))%9;
  else if(k==40||(k>=30&&k<=38)){travel(k==40?selected:k-30);change(Play);}
  else if(action==TravelMap||action==PauseMenu)change(Play);
  return true;
 }
 if(page==Bindings){
  endSlide();
  if(k==63&&front){
   change(SurvivalSetup);setupFocus(cycleUI::firstRow);return true;
  }
  if(k==81||k==82){
   int col=row<0?(row+4)/2:row/bindRows;
   int n=std::min(bindRows,ActionCount-col*bindRows);
   int cell=row<0?0:1+row%bindRows;
   cell=(cell+(k==81?1:n))%(n+1);
   row=cell?cell-1+col*bindRows:2*col-4;
  }else if(row<0){
   int& v=prefs.slider(row+4);
   int step=row==-4&&v>100?5:1;
   if(k==79||k==80||k==40){
    v=k==40?(row==-4?Settings::baseSensitivity:row==-3?Settings::baseMusic:100):
        std::clamp(v+(k==79?step:-step),row==-4?10:0,row==-4?400:100);
    noticeTime=0;saveSettings();
   }else if(k==43&&row<-1){++row;return true;}
  }else if(k==79||k==80)row=row>=bindRows?row-bindRows:std::min(ActionCount-1,row+bindRows);
  else if(k==40){binding=controlsOrder[row];noticeTime=0;}
  if(k==58){prefs.defaults();popup("Default controls restored");saveSettings();}
  if(k==43)change(Graphics);
  return true;
 }
 if(page==Graphics){
  if(k==62&&pendingGpu()){relaunch();return true;}
  if(k==81||k==82)row=(row+(k==81?1:videoRows-1))%videoRows;
  if(k==40||k==79||k==80)video(win,graphicsOrder[row],k==80?-1:1);
  if(k==43)change(Cast);
  return true;
 }
 if(page==Cast){
  if(k==81||k==82)selectMember(k==81?1:-1);
  else if(k>=30&&k<30+classCount)selectClass(k-30);
  else if(k==79||k==80)selectClass(roster[candidate].classId+(k==79?1:-1));
  else if(k==47||k==48)scaleChoice=std::clamp(scaleChoice+(k==47?-10:10),50,200);
  else if(k==45||k==46)boxChoice=std::clamp(boxChoice+(k==45?-5:5),75,125);
  else if(k==11)showBox=!showBox;
  else if(k==44)togglePreviewFlight();
  else if(k==75||k==78)sampleHero(soundChoice+(k==78?1:-1));
  else if(k==40)equip(candidate,scaleChoice,boxChoice);
  else if(k==43)change(Bindings);
  else if(action==ClassTrait)sampleHero(HeroAudio::Trait);
  else if(action==Primary||action==Secondary||action==Ultimate)sampleHero(action==Primary?0:action==Secondary?1:2);
  else if(action==Characters||action==PauseMenu)change(front?Title:Play);
  return true;
 }
 if(page==Pause){
  if(k==42){returnToTitle();return true;}
  if(action==QuitGame){playing=false;return true;}
  if(k==81||k==82){row=(row+(k==81?1:5))%6;return true;}
  if(k==40){if(row==5)playing=false;else change(tabs[row]);return true;}
  if(k==43){change(Cast);return true;}
 }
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
  default:return page!=Play;
 }
 return true;
}
void Game::input(Window* win,Event e){
 // Compare the resolved UI action, so remapped keys, mouse and keyboard
 // navigation share the same cues. Ignore pointer movement within a row.
 const Page old=page;
 const int cursorRow=row,hero=candidate,location=selected,bind=binding;
 const int speed=prefs.sensitivity,music=prefs.music,effects=prefs.sfx,scares=prefs.scares,size=scaleChoice,box=boxChoice;
 const bool green=prefs.greenNVG;
 const auto cycle=prefs.cycle.seconds;
 handleInput(win,e);
 if(page!=old||page==Play||page==Console||page==Guide||page==ScareGuide)return;
 if(speed!=prefs.sensitivity||music!=prefs.music||effects!=prefs.sfx||scares!=prefs.scares||box!=boxChoice||size!=scaleChoice||
    cycle!=prefs.cycle.seconds||(green!=prefs.greenNVG&&page!=Graphics))audio.event(Audio::Adjust);
 else if(binding!=bind)audio.event(e.type==0x300&&e.key.scan==41?Audio::Back:Audio::Confirm);
 else if(hero!=candidate||location!=selected||cursorRow!=row)audio.event(Audio::Navigate);
}
void Game::handleInput(Window* win,Event e){
 if(e.type==0x100){endSlide();playing=false;return;}
 if(e.type==0x200){
  if(e.win.id==13){endSlide();dragging=false;if(page==Play)change(Pause);}
  if(e.win.id==14){endSlide();playing=false;}
  return;
 }
 if(e.type==0x303&&page==Console){
  for(const char* c=e.text;*c&&line.size()<66;c++)if(*c>=32&&*c<127&&*c!=96&&*c!='~')line+=*c;
  return;
 }
 if((page==Bindings||page==SurvivalSetup)&&sliderDrag>=0&&(e.type==0x400||(e.type==0x402&&e.button.id==1))){
  if(win){
   int w,h;SDL_GetWindowSize(win,&w,&h);
   float scale=std::min(w/1200.f,h/720.f);
   if(scale>0)slide(sliderDrag,((e.type==0x400?e.motion.x:e.button.x)-w*.5f)/scale);
  }
  if(e.type==0x402)endSlide();
  return;
 }
 if(e.type==0x400&&(page==Title||page==SurvivalSetup)&&win){
  int w,h;SDL_GetWindowSize(win,&w,&h);float s=std::min(w/1200.f,h/720.f);
  if(s>0){
   float x=(e.motion.x-w*.5f)/s,y=(e.motion.y-h*.5f)/s;
   int item=page==Title?menuHit(x,y):setupHit(x,y);
   if(item>=0){if(page==SurvivalSetup)setupFocus(item);else row=item;}
  }
  return;
 }
 if(e.type==0x400&&(page==Cast||page==Guide)&&dragging){yaw-=e.motion.dx*.012f;return;}
 if(e.type==0x400&&page==Play&&(captured||e.motion.buttons&2)){
  if(!captured&&aimDrag>=0)aimDrag+=std::abs(e.motion.dx)+std::abs(e.motion.dy);
  const float scale=.00242f*prefs.sensitivity*.01f;
  m.look(e.motion.dx*scale,-e.motion.dy*scale);m.aim(0);return;
 }
 if(e.type==0x403){
  int step=e.wheel.y*(e.wheel.flipped?-1:1);
  if(page==SurvivalSetup&&row>=cycleUI::firstRow&&step){
   endSlide();cycleStep(row-cycleUI::firstRow,step>0?1:-1);
  }
  if(page==Play){m.arm=clamp(m.arm-.004f*step,.024f,.096f);m.aim(0);}
  if(page==Guide&&step)guideStep(step>0?-1:1);
  if(page==Cast&&step)selectMember(step>0?-1:1);
  return;
 }
 bool mouse=e.type==0x401||e.type==0x402;
 if(!mouse&&e.type!=0x300&&e.type!=0x301)return;
 bool down=e.type==0x300||e.type==0x401;
 if(!mouse&&e.key.repeat&&page!=Console&&
    !(((page==Bindings&&row<0&&binding<0)||(page==SurvivalSetup&&row>=cycleUI::firstRow))&&
      (e.key.scan==79||e.key.scan==80)))return;
 int k=mouse?512+e.button.id:e.key.scan;
 int action=prefs.action(k);
 // F11 works everywhere, including pages that consume all input below.
 if(k==68&&down){if(!e.key.repeat)video(win,1,1);return;}
 if(page==Console){
  if(!down)return;
  if(k==41||k==53||(action==OpenConsole&&(k>=58||mouse))){change(Play);return;}
  if(k==42&&!line.empty())line.pop_back();
  if(k==82||k==81){
   cursor=std::clamp(cursor+(k==82?-1:1),0,int(history.size()));
   line=cursor<int(history.size())?history[cursor]:"";
  }
  if(k==40&&!line.empty()){
   if(history.size()>95)history.erase(history.begin());
   history.push_back(line);cursor=history.size();output(">  "+line);command(line);line.clear();
  }
  return;
 }
 if(page==Bindings&&binding>=0){
  if(!down)return;
  if(k==41){binding=-1;return;}
  int other=prefs.assign(binding,k);
  if(other==-2){popup("Reserved control. Choose a different key.");return;}
  popup(other>=0?string("Swapped with ")+actionName(other):string(actionName(binding))+"  /  "+keyName(k));
  binding=-1;saveSettings();return;
 }
 if(k==513&&!down)dragging=false;
 if(k==513&&down&&page!=Play&&win){
  int w,h;SDL_GetWindowSize(win,&w,&h);
  float s=std::min(h/720.f,w/1200.f);
  if(s>0)click(win,(e.button.x-w*.5f)/s,(e.button.y-h*.5f)/s);
  return;
 }
 if(down&&menuKey(win,k,action))return;
 if(page!=Play)return;
 if(k==514&&action==ClassTrait&&!captured){
  if(down)aimDrag=0;
  else{if(aimDrag>=0&&aimDrag<=5)useTrait();aimDrag=-1;}
  return;
 }
 if(action==Jump)jumpKey(down,e.time);
 if(action==Hover)hoverDown=down;
 if(down){
  if(k>=89&&k<=97)travel(k-89);
  if(action==Respawn)travel(m.location);
  if(action==ToggleHUD)hud=!hud;
  if(action==Grip&&!m.flying){m.toggleGrip();audio.grip(prefs.model,m.grip);}
  if(action==Ultimate)ultimate();
  if(action==ClassTrait)useTrait();
  if(action==Secondary||k==515){
   if(!run.skills.secondary)attack(true);
   else secondaryQueued=run.skills.secondary<=secondaryBuffer;
  }
 }
 if(action==Primary||k==513){
  const int source=k==513?1:2;
  primaryHeld=down?primaryHeld|source:primaryHeld&~source;
  if(down&&!charging){
   if(run.skills.primary)primaryQueued=true;
   else{charging=true;windTicks=0;}
  }
  if(!down&&!primaryHeld){
   primaryQueued=false;
   if(charging)attack(false);
  }
 }
}
