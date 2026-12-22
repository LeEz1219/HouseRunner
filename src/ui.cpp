#include "game.hpp"
#include <cctype>
using namespace GL;
using std::string;
namespace {
constexpr U white=0xfffaffff,ink=0xf513171a,soft=0xffc2caca,mint=0xffc2f36a,dim=0x363c494f;
constexpr float u0=.987f,v0=.994f;
string upper(string s){for(auto& ch:s)ch=std::toupper((unsigned char)ch);return s;}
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

void minimap(UI& ui,const Motion& motion,float pixelScale){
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
}
void UI::disc(V p,float radius,U color,float pixelScale){
  // Solid fan and a one-pixel feather. Using thick stroked rings for
  // these tiny markers would leave gaps between the individual lines.
  const float half=.5f/pixelScale;
  auto vertex=[&](V axis,float size,U tint){
   return UI::Point{p.x+size*axis.x,p.y+size*axis.y,u0,v0,tint};
  };
  const UI::Point center=vertex({},0,color);
  constexpr int segments=16;
  V last{1,0};
  for(int j=1;j<=segments;++j){
   float a=j*(6.283185307f/segments);
   V next{std::cos(a),std::sin(a)};
   auto p0=vertex(last,radius-half,color),p1=vertex(next,radius-half,color);
   quad(center,p0,p1,center);
   quad(p0,vertex(last,radius+half,color&0xffffff),
           vertex(next,radius+half,color&0xffffff),p1);
   last=next;
  }
}
void UI::init(){
 prog.load("ui.vert","ui.frag");font=image("ui");plan=image("plan");File("assets/widths.bin").read(&widths[0][0],288);
 array=vao();stream=buffer(Array,0,nullptr,Stream);
 attr(0,2,Float,false,20,0);attr(1,2,Float,false,20,8);attr(2,4,UByte,true,20,16);
}
void UI::quad(Point a,Point b,Point c,Point d){v.insert(v.end(),{a,b,c,c,d,a});}
void UI::rect(float x,float y,float X,float Y,U c){
 quad({x,y,u0,v0,c},{x+X,y,u0,v0,c},{x+X,y+Y,u0,v0,c},{x,y+Y,u0,v0,c});
}
void UI::line(float x,float y,float X,float Y,float t,U c){
 float k=.5f*t/std::max(.001f,std::hypot(x-X,y-Y)),a=(Y-y)*k,b=(x-X)*k;
 quad({x+a,y+b,u0,v0,c},{X+a,Y+b,u0,v0,c},{X-a,Y-b,u0,v0,c},{x-a,y-b,u0,v0,c});
}
void UI::ring(float x,float y,float r,float t,U c,float part){
 int steps=std::max(8,int(5*r*part));
 float a=x,b=y-r;
 for(int i=1;i<=steps;i++){
  float f=6.283185f*part*i/steps,X=x+r*sinf(f),Y=y-r*cosf(f);
  line(a,b,X,Y,t,c);a=X;b=Y;
 }
}
float UI::length(const string& s,float size,int face){
 float q=0;for(unsigned char ch:s)if(ch>=32&&ch<128)q+=widths[face][ch-32];
 return q*size/44;
}
float UI::text(const string& s,float x,float y,float size,U c,int face,int align,bool shadow){
 if(shadow)text(s,x+1,y+1.5f,size,0xb0070809,face,align);
 x-=length(s,size,face)*align*.5f;
 float scale=size/44,d=64*scale;
 for(unsigned char ch:s)if(ch>=32&&ch<128){
  if(ch==' '){x+=widths[face][0]*scale;continue;}
  // Leave a sub-texel margin on column zero. At fractional positions the
  // first pixel can interpolate just below zero and sample the map instead.
  int i=ch-32;float u=std::max(.0001f,(i%16)/16.f),top=(i/16+face*6)/18.f;
  float a=x-4*scale,b=y-46*scale;
  quad({a,b,u,top,c},{a+d,b,u+1/16.f,top,c},{a+d,b+d,u+1/16.f,top+1/18.f,c},{a,b+d,u,top+1/18.f,c});
  x+=widths[face][i]*scale;
 }
 return x;
}
void UI::badge(string key,float x,float y,bool on){
 float a=std::max(24.f,length(key,14,1)+11);rect(x,y,a,22,on?mint:0xe9f1f6f6);text(key,x+a*.5f,y+16,14,ink,1,1);
}
void UI::draw(Game& g,int width,int height){
 float scale=std::min(height/720.f,width/1200.f);
 w=width/scale;h=height/scale;
 logicalScale=scale;v.clear();float x=w*.5f,y=h*.5f;
 const auto& m=g.m;
 // Carry one hero swatch through the title, setup, tabs and action HUD.
 if(g.page==Title||g.page==SurvivalSetup||g.page==Cast)accent=titleAccent.color(g.preview);
 else if(!g.front && g.beast.model==g.prefs.model)accent=titleAccent.color(g.beast);
 if(g.page==Title||g.page==SurvivalSetup)title(g,x,y);
 if(g.page==GameOver)results(g,x,y);
 if(g.page==Guide)guide(g,x,y);
 if(g.page==ScareGuide)showcaseScares(g,x,y);
 if(g.page==Play&&g.hud){

  if(g.mode!=2){
   // Fine edge gradients keep the central play area clear.
   quad({0,0,u0,v0,0x980b1014},{w,0,u0,v0,0x980b1014},{w,115,u0,v0,0},{0,115,u0,v0,0});
   quad({0,h-135,u0,v0,0},{w,h-135,u0,v0,0},{w,h,u0,v0,0xce0b1014},{0,h,u0,v0,0xce0b1014});
  }
  vitals(g,x,y,upper(zone(m.pose.center)));
  meters(g,x,y);
  if(!g.run.survival)minimap(*this,m,scale);
 }
 if(g.page==Map){
  float l=x-520,t=y-258;
  rect(0,0,w,h,0x970a0c0e);rect(l-32,t-32,1104,580,0xf81c1915);
  rect(l,t,36,4,accent);text("HOUSE RUNNER    /    V" HR_VERSION,l+50,t+7,14,accent);
  text("APARTMENT MAP",l,t+68,58,white,2);
  text(g.run.survival?"Survival     /     Esc   Return":"1 - 9   Travel     /     Esc   Return",l+1040,t+62,17,soft,1,2);
  rect(l,t+88,1040,1,0x566d7a82);
  {
   float a=l,b=t+105,W=728;
   const FloorPlan planView{a,b,W};
   planView.draw(*this,white);
   auto marker=[&](V p,int id){
    const V pos=planView.project(p);
    float u=pos.x,v=pos.y;
    if(id<0){ring(u,v,19,3,ink);ring(u,v,19,2,mint);return;}
    bool on=id==g.selected;
    ring(u,v,7,14,on?accent:ink);ring(u,v,14,1,white);
    text(std::to_string(id+1),u,v+5,15,on?ink:white,1,1);
   };
   for(int i=0;i<9;i++){
    marker(mapSpots[i],i);float X=l+753,Y=b+45*i;bool on=g.selected==i;
    rect(X,Y,287,41,on?accent:dim);
    text("0"+std::to_string(i+1),X+15,Y+27,16,on?ink:accent);
    text(places[i],X+58,Y+28,19,on?ink:white);
   }
   marker(m.pose.center,-1);
  }
 }
 if(g.page==Pause||g.page==Cast||g.page==Graphics||g.page==Bindings){
  rect(0,0,w,h,0xb506090a);
  rect(x-566,y-323,1132,646,0xff201a12);
  rect(x-540,y-240,1080,1,0xff433d37);rect(x-540,y+257,1080,1,0xff433d37);
  if(g.page!=Pause){
   const char* tab[]={g.front?"MAIN MENU":"RESUME","CHARACTERS","CONTROLS & AUDIO","GRAPHICS",g.front?"EXPLORATION":g.run.survival?"APARTMENT MAP":"TRAVEL MAP","QUIT"};
   for(int i=0;i<6;i++){
    bool on=i<5&&g.page==tabs[i];float a=x-540+i*180;
    if(on){rect(a,y-301,180,48,0xff393023);rect(a,y-255,180,3,accent);}
    text(tab[i],a+90,y-271,i==2?15:17,on?accent:i==5?0xff9f99ff:soft,1,1);
   }
  }else{
   rect(x-540,y-284,42,4,accent);
   text("APARTMENT    /    "+upper(zone(m.pose.center)),x-482,y-276,16,white);
   text("V" HR_VERSION "    /    OPENGL",x+540,y-276,15,soft,1,2);
  }
  if(g.page==Cast)selectHero(g,x,y);
  else panel(g,x,y);
  if(g.noticeTime>0){
   float tw=length(g.note,17,1);
   rect(x-tw/2-22,y+269,tw+44,34,0xff171411);
   text(g.note,x,y+291,17,mint,1,1);
  }
 }
 if(g.page==Console){
  float X=x-520,Y=y-219;
  rect(X-24,Y-14,1088,450,0xf2111010);rect(X-24,Y-14,1088,3,mint);
  text("DEVELOPER CONSOLE",X,Y+32,26,white,2);
  text("ESC   /   RETURN TO GAME",X+1040,Y+29,14,soft,1,2);
  int k=0;
  for(const auto& s:g.log)text(s,X,Y+70+25*k++,17,soft,0);
  rect(X,Y+370,1040,45,0x482f4f5e);text(">  "+g.line+"_",X+13,Y+399,19,mint);
 }
 if(g.stats&&g.page==Play){
  char buf[160];snprintf(buf,sizeof buf,"%.1f FPS   /   %.2f ms     %d x %d     %dK tris     %s",g.fps,1000/std::max(1.f,g.fps),g.r.main.w,g.r.main.h,g.r.tris/1000,tiers[g.r.quality]);
  float a=length(buf,15,1);rect(x-a/2-12,12,a+24,31,0xd3111010);text(buf,x,33,15,mint,1,1);
 }
 if(v.empty())return;
 // Not every page has a 3D pass that follows window size changes.
 glViewport(0,0,width,height);
 prog.use();prog.set("size",w,h);prog.bind("font",font,0);prog.bind("plan",plan,1);prog.bind("portrait",g.r.gallery.tex[0],2);
 prog.bind("apartment",g.r.backdrop.tex[0],3);prog.set("time",g.previewAge);
 glBindVertexArray(array);glBindBuffer(Array,stream);glBufferData(Array,v.size()*sizeof(Point),v.data(),Stream);
 glEnable(Blend);glBlendFunc(SrcAlpha,OneMinus);glDrawArrays(Tri,0,v.size());glDisable(Blend);
}
