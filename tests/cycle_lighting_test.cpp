// Build like tests/lighting_test.cpp. Run from the root of the extracted game.
// Compare actual Survival draws at equal phase positions, with a fixed view.
// No HUD, moving wildlife or temporal history can hide a lighting mismatch.
#include "../src/game.hpp"
#include "../src/insignia.hpp"
#include <cstdlib>
#include <memory>

extern "C" void glGetUniformfv(U,int,float*);

namespace {
constexpr int w=640,h=360;
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}

struct Display {
 Window* window=nullptr;
 void* context=nullptr;
 void open(){
  setenv("SDL_VIDEODRIVER","offscreen",1);
  if(SDL_Init(32))throw std::runtime_error(SDL_GetError());
  SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
  SDL_GL_SetAttribute(5,1);SDL_GL_SetAttribute(6,24);
  window=SDL_CreateWindow("Survival clock",0,0,w,h,2|8);
  require(window!=nullptr,SDL_GetError());
  context=SDL_GL_CreateContext(window);
  require(context!=nullptr,SDL_GetError());
 }
 ~Display(){
  if(context)SDL_GL_DeleteContext(context);
  if(window)SDL_DestroyWindow(window);
  SDL_Quit();
 }
};

struct Frame {
 std::vector<B> rgba;
 double r=0,g=0,b=0;
 Frame():rgba(4*w*h){
  glReadPixels(0,0,w,h,GL::RGBA,GL::UByte,rgba.data());
  checkGl("Survival lighting readback");
  for(size_t i=0;i<rgba.size();i+=4){
   r+=rgba[i];g+=rgba[i+1];b+=rgba[i+2];
  }
  r/=w*h;g/=w*h;b/=w*h;
 }
 double luma()const{return .2126*r+.7152*g+.0722*b;}
 bool matches(const Frame& other)const{
  double delta=0;
  for(size_t i=0;i<rgba.size();i++)delta+=std::abs(int(rgba[i])-int(other.rgba[i]));
  return delta/rgba.size()<.1;
 }
};

void verify(Game& g,UI& ui){
 constexpr CycleSettings custom{{30,60,90}};
 int draws=0;
 auto draw=[&]{
  ++draws;
  g.r.seq=0;
  g.paint(ui,0,w,h);
  require(g.r.tris>20000,"Empty apartment");
  // Both the world and post-processing shaders must receive zero Bright
  // and Theater contributions in NVG, independently of phosphor selection.
  if(g.mode==2){
   for(const Program* p:{g.r.quality?&g.r.world:&g.r.fast,&g.r.post}){
    float modes[3]{};
    glGetUniformfv(p->id,p->loc("modes"),modes);
    require(modes[0]==0&&modes[1]==0&&modes[2]==1,"Room lights still enabled at night");
   }
  }
  return Frame{};
 };
 auto sample=[&](CycleSettings clock,int tick,int phase,bool green=false){
  g.prefs.cycle=clock;
  g.prefs.greenNVG=green;
  g.beginRun(true,1,311);
  g.fauna.enabled=false;
  g.prefs.cycle={}; // A run must use its own snapshot until the next start.
  // Fast-forward then perform the transition through the real gameplay tick.
  // The first tick at dawn is covered by the rollover below.
  if(tick>0){
   g.run.ticks=tick-1;
   g.survivalLight();
   g.tick(1.f/tickRate,0,0,false);
  }
  require(g.mode==phase&&g.run.phase()==phase,"Incorrect phase at custom boundary");
  require(g.run.days()==tick/(clock.total()*tickRate),"Day advanced at wrong time");
  require(g.fauna.daylightBlend==g.r.daylightBlend,"Monster vision and light diverged");
  // Reset the camera and animation before readback so every view is identical.
  g.age=0;g.beast=Beast{};g.m.travel(1);
  return draw();
 };
 g.hud=false;g.initialLocation=1;
 g.prefs.greenNVG=false;
 g.beginRun(false,1,311);
 g.light(0);Frame bright=draw();
 g.light(1);Frame theater=draw();
 g.light(2);Frame white=draw();
 g.toggleNVG();Frame green=draw();
 require(white.b>=white.g&&white.r>.74*white.b&&white.g>25,"White phosphor missing");
 require(green.g>1.5*green.b&&green.g>1.8*green.r,"Green phosphor missing");
 require(theater.r*bright.b>1.2*theater.b*bright.r,"Theater warmth missing");
 double prev=0;
 for(int i=0;i<4;i++){
  auto frame=sample(custom,i*30*tickRate/4,0);
  require(frame.matches(sample({},i*300*tickRate/4,0)),"Normalized daylight changed");
  require(i?frame.luma()<prev:frame.matches(bright),"Dawn or daylight progression incorrect");
  prev=frame.luma();
 }
 const auto last=sample(custom,30*tickRate-1,0);
 require(last.luma()<prev&&last.matches(theater),"Day failed to fade into Theater");
 require(sample({},300*tickRate,1).matches(theater),"Standard afternoon changed");
 for(int t:{30*tickRate,60*tickRate,90*tickRate-1})
  require(sample(custom,t,1).matches(theater),"Custom afternoon failed to hold Theater");
 for(bool color:{false,true}){
  const auto& expected=color?green:white;
  require(sample({},480*tickRate,2,color).matches(expected),"Standard night changed");
  for(int t:{90*tickRate,135*tickRate,180*tickRate-1})
   require(sample(custom,t,2,color).matches(expected),"Custom night differs from selected filter");
 }
 // Switch phosphor in the running custom night and preserve phase and timing.
 const auto before=g.run.ticks;
 for(int i=0;i<2;i++){
  Event key{};key.type=0x300;key.key.scan=g.prefs.keys[Light3];
  g.input(nullptr,key);
  require(draw().matches(i?green:white)&&g.mode==2&&g.run.ticks==before,"Live NVG toggle failed");
 }
 require(sample(custom,180*tickRate,0,true).matches(bright),"Did not restore daylight at dawn");
 require(sample({{1200,1200,1200}},600*tickRate,0).matches(sample({},150*tickRate,0)),
         "Long cycle wrapped at the old limit");
 std::printf("PASS %d HUD-free OpenGL draws, 30/60/90s, standard and 60-minute cycles, warm fade %.1f to %.1f, stable Theater, lights off, both phosphors, live toggles and dawn\n",
             draws,bright.luma(),theater.luma());
}
}
int main()try{
 Display display;display.open();
 Renderer renderer;renderer.init();
 renderer.quality=1;
 UI ui;ui.init();Insignia::load();
 auto state=std::make_unique<Game>(renderer);
 verify(*state,ui);
 return 0;
}catch(const std::exception& e){
 std::fprintf(stderr,"FAIL %s\n",e.what());
 return 1;
}
