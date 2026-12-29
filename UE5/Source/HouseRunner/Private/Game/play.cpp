#include "game.hpp"

void PlayScreen::enter(Game& g,Page){
 if(!g.front)return;
 g.front=false;g.r.seq=0;g.popup("Double-tap and hold "+g.key(Jump)+" to fly");
}
bool PlayScreen::capture(Game& g,Window* win,const Press& p){
 const int k=p.code,action=p.action;
 const bool down=p.down;
 if(down){
  if(k==Key::Escape){g.change(Pause);return true;}
  if(k==Key::Backquote){g.change(Console);return true;}
  if(g.hotkey(win,action))return true;
 }
 // Without pointer capture a middle drag aims, and a tap is the trait.
 if(k==Mouse::Middle&&action==ClassTrait&&!g.captured){
  if(down)g.aimDrag=0;
  else{if(g.aimDrag>=0&&g.aimDrag<=5)g.useTrait();g.aimDrag=-1;}
  return true;
 }
 if(action==Jump)g.jumpKey(down,p.time);
 if(action==Hover)g.hoverDown=down;
 if(down){
  if(k>=Key::Keypad1&&k<=Key::Keypad9)g.travel(k-Key::Keypad1);
  if(action==Respawn)g.travel(g.m.location);
  if(action==ToggleHUD)g.hud=!g.hud;
  if(action==Grip)g.toggleGrip();
  if(action==Ultimate)g.ultimate();
  if(action==ClassTrait)g.useTrait();
  if(action==Secondary||k==Mouse::Right)g.secondary();
 }
 if(action==Primary||k==Mouse::Left)g.primary(k==Mouse::Left?1:2,down);
 return true;
}
void PlayScreen::motion(Game& g,Window*,const Event& e){
 if(!g.captured&&!(e.motion.buttons&Mouse::bit(Mouse::Middle)))return;
 if(!g.captured&&g.aimDrag>=0)g.aimDrag+=std::abs(e.motion.dx)+std::abs(e.motion.dy);
 const float scale=.00242f*g.prefs.sensitivity*.01f;
 g.m.look(e.motion.dx*scale,-e.motion.dy*scale);g.m.aim(0);
}
void PlayScreen::wheel(Game& g,int turn){g.m.arm=clamp(g.m.arm-.004f*turn,.024f,.096f);g.m.aim(0);}
void PlayScreen::scene(Game& g,float dt,int width,int height){
 g.apartment(dt*g.rate,width,height);
}
void PlayScreen::draw(UI& ui,Game& g,float x,float y){
 constexpr float u0=.987f,v0=.994f;
 constexpr U mint=0xffc2f36a;
 const float w=ui.w,h=ui.h;
 if(g.hud){
  if(g.mode!=2){
   // Fine edge gradients keep the central play area clear.
   ui.quad({0,0,u0,v0,0x980b1014},{w,0,u0,v0,0x980b1014},{w,115,u0,v0,0},{0,115,u0,v0,0});
   ui.quad({0,h-135,u0,v0,0},{w,h-135,u0,v0,0},{w,h,u0,v0,0xce0b1014},{0,h,u0,v0,0xce0b1014});
  }
  ui.vitals(g,x,y,areaName(g.m.pose.center));
  ui.meters(g,x,y);
  if(!g.run.survival)ui.minimap(g.m);
 }
 if(g.stats&&g.fps>0){
  // Game::advance samples recent ticks. The room index counts collider
  // triangles, which do not represent what Unreal drew this frame.
  char buf[160];snprintf(buf,sizeof buf,"%.1f FPS   /   %.2f ms avg     Output %d x %d     %s",g.fps,1000.f/g.fps,g.r.main.w,g.r.main.h,tiers[g.r.quality]);
  float a=ui.length(buf,15,1);ui.rect(x-a/2-12,12,a+24,31,0xd3111010);ui.text(buf,x,33,15,mint,1,1);
 }
}
