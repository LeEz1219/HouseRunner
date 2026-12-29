#include "game.hpp"
#include <cctype>
using std::string;

namespace {
constexpr U white=0xfffaffff,ink=0xf513171a,soft=0xffc2caca,mint=0xffc2f36a,dim=0x363c494f;
constexpr float u0=.987f,v0=.994f;
string zone(V p){
 if(p.x>3.555f)return p.y<-.285f?"Pantry":p.y>1.61f?"Range":"Kitchen";
 if(p.x>2.08f&&p.y>.49f)return p.y>1.38f?"Plant bench":"Espresso bar";
 if(p.x>1.885f&&p.y<.01f)return p.z>.715f?"Work desk":"Desk area";
 if(p.x>1.435f&&p.y>1.454f)return "Coffee corner";
 if(p.x>.918f&&p.x<1.6f&&p.y<-.274f)return "Plant cart";
 if(p.x<-.73f&&p.y>.111f&&p.y<1.04f)return "Grow shelves";
 if((p.y<-.48f&&p.x<.92f)||(p.x<-.52f&&p.y<.124f))return "Sectional";
 if(p.x>-.52f&&p.x<.918f&&p.y<-.27f)return "Sofa passage";
 if(p.x<.465f&&p.x>-.449f&&p.y>-.272f&&p.y<.24f)return p.z>.451f?"Coffee table":"Under the table";
 if(p.y>.62f&&p.x<1.31f)return "TV console";
 return "Living room";
}

// Both maps use the same north-up survey. Coordinates in the room are
// metres and +Y is north. Only the heading marker turns with the camera.
struct FloorPlan {
 float x,y,width;
 float height()const{return width*9.f/16;}
 float metres(float distance)const{return width*distance/8.5f;}
 V project(V p)const{
  return {x+.5f*width+metres(p.x-2.335f),y+.5f*height()-metres(p.y-.61f)};
 }
 void draw(UI& ui,U tint)const{
  const float r=x+width,b=y+height();
  // Negative U selects the floor-plan sampler in ui.frag.
  ui.quad({x,y,-.00001f,0,tint},{r,y,-1,0,tint},{r,b,-1,1,tint},{x,b,-.00001f,1,tint});
 }
};

// The travel map. Its parts are placed from the corner of the page.
constexpr int spots=int(std::size(mapSpots));
static_assert(spots==std::size(places));
constexpr float mapLeft=-520,mapTop=-258,planTop=105;
constexpr Box destination(int i){return {753,planTop+45*i,287,41};}
}
string areaName(V p){
 string name=zone(p);
 for(auto& ch:name)ch=std::toupper((unsigned char)ch);
 return name;
}
void UI::minimap(const Motion& motion){
 UI& ui=*this;
 const float pixelScale=logicalScale;
 constexpr U frame=0xf71c160f,marker=0xf21a120c;
 const U highlight=ui.accent;
 const FloorPlan map{34,ui.h-205,216};
 const float bottom=map.y+map.height();
 ui.rect(map.x-2,map.y-2,map.width+4,145,frame);
 map.draw(ui,0xf9ead4c6);
 const V player=map.project(motion.pose.center);
 const V view=motion.camera.forward;
 const V dir=unit({view.x,-view.y,0},{0,-1,0});
 const V side{-dir.y,dir.x};
 const bool numbers=pixelScale>=.79f;
 for(int i=0;i<int(std::size(mapSpots));++i){
  V pin=map.project(mapSpots[i]);
  // Separate the close pair at the coffee table and sofa passage. On
  // smaller displays use points at the precise destinations instead.
  if(numbers&&(i==1||i==2))pin+=V{3.2f,2.1f}*(i==1?-1.f:1.f);
  if(len(pin-player)<(numbers?18.f:12.f))continue;
  if(numbers){
   ui.disc(pin,7.3f,marker,pixelScale);
   ui.text(std::to_string(i+1),pin.x,pin.y+4.7f,14,white,2,1);
  }else{
   ui.disc(pin,4.3f,marker,pixelScale);
   ui.disc(pin,1.85f,white,pixelScale);
  }
 }
 // Keep the pivot on the player's world position. The dark keyline
 // preserves the selected hero color on both tile and upholstery.
 auto arrow=[&](U color,float nose,float tail,float half,float notch){
  auto vertex=[&](float along,float across){
   V p=player+dir*along+side*across;
   return UI::Point{p.x,p.y,u0,v0,color};
  };
  ui.quad(vertex(nose,0),vertex(-tail,half),vertex(-notch,0),vertex(-tail,-half));
 };
 arrow(marker,13,10,10,6);
 arrow(highlight,9,6,6.5f,3);
 ui.disc(player,1.65f,marker,pixelScale);

 const float cy=bottom+11.5f;
 const float nx=map.x+11;
 ui.line(nx-4,cy,nx,cy-6,2,highlight);ui.line(nx+4,cy,nx,cy-6,2,highlight);
 ui.line(nx,cy-6,nx,cy+6,2,highlight);
 ui.text("N",nx+9,cy+5,14,white);
 ui.rect(map.x+41,cy-6,1,13,0x64ffffff);
 constexpr const char* bearing[]={"N","NE","E","SE","S","SW","W","NW"};
 const int sector=int(std::lround(std::atan2(dir.x,-dir.y)*4/3.14159265f));
 ui.text("VIEW",map.x+53,cy+5,13,soft);
 ui.text(bearing[(sector+8)%8],map.x+94,cy+5,14,highlight);
 const float end=map.x+map.width-9,start=end-map.metres(1);
 ui.text("1 m",start-8,cy+5,13,white,1,2);
 ui.line(start,cy+1,end,cy+1,1.5f,white);
 for(float x:{start,end})ui.line(x,cy-3,x,cy+4,1.5f,white);
}

void MapScreen::enter(Game& g,Page){selected=g.m.location;}
void MapScreen::key(Game& g,Window*,int k,int action){
 if(g.menuKey(k))return;
 if(const int d=Key::along(k))selected=(selected+d+spots)%spots;
 else if(k==Key::Enter||(k>=Key::One&&k<Key::One+spots)){g.travel(k==Key::Enter?selected:k-Key::One);g.change(Play);}
 else if(action==TravelMap||action==PauseMenu)g.change(Play);
}
void MapScreen::click(Game& g,Window*,float x,float y){
 x-=mapLeft;y-=mapTop;
 const FloorPlan plan{0,planTop,728};
 for(int i=0;i<spots;i++){
  const V pin=plan.project(mapSpots[i]);
  if(destination(i).holds(x,y)||std::hypot(x-pin.x,y-pin.y)<18){
   g.travel(i);g.change(Play);return;
  }
 }
 if(x>=770&&y<82)g.change(Play); // the heading, with its reminder of Esc
}
void MapScreen::draw(UI& ui,Game& g,float x,float y){
 float l=x+mapLeft,t=y+mapTop;
 ui.rect(0,0,ui.w,ui.h,0x970a0c0e);ui.rect(l-32,t-32,1104,580,0xf81c1915);
 ui.rect(l,t,36,4,ui.accent);ui.text("HOUSE RUNNER    /    V" HR_VERSION,l+50,t+7,14,ui.accent);
 ui.text("APARTMENT MAP",l,t+68,58,white,2);
 ui.text(g.run.survival?"Survival     /     Esc   Return":"1 - 9   Travel     /     Esc   Return",l+1040,t+62,17,soft,1,2);
 ui.rect(l,t+88,1040,1,0x566d7a82);
 const FloorPlan plan{l,t+planTop,728};
 plan.draw(ui,white);
 auto marker=[&](V p,int id){
  const V pos=plan.project(p);
  float u=pos.x,v=pos.y;
  if(id<0){ui.ring(u,v,19,3,ink);ui.ring(u,v,19,2,mint);return;}
  bool on=id==selected;
  ui.ring(u,v,7,14,on?ui.accent:ink);ui.ring(u,v,14,1,white);
  ui.text(std::to_string(id+1),u,v+5,15,on?ink:white,1,1);
 };
 for(int i=0;i<spots;i++){
  marker(mapSpots[i],i);
  const Box b=destination(i);
  const float X=l+b.x,Y=t+b.y;
  const bool on=selected==i;
  ui.rect(X,Y,b.w,b.h,on?ui.accent:dim);
  ui.text("0"+std::to_string(i+1),X+15,Y+27,16,on?ink:ui.accent);
  ui.text(places[i],X+58,Y+28,19,on?ink:white);
 }
 marker(g.m.pose.center,-1);
}
