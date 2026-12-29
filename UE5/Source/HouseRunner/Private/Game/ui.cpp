#include "game.hpp"

using std::string;
namespace {
constexpr U ink=0xf513171a,mint=0xffc2f36a;
constexpr float u0=.987f,v0=.994f; // a solid texel of the font atlas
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
 prog.id=Runner::Shader::UI;font=image("ui");plan=image("plan");File("assets/widths.bin").read(&widths[0][0],288);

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
 logicalScale=scale;v.clear();
 // Carry one hero swatch through the title, setup, tabs and action HUD.
 if(g.page==Title||g.page==SurvivalSetup||g.page==Cast)accent=titleAccent.color(g.preview);
 else if(!g.front && g.beast.model==g.prefs.model)accent=titleAccent.color(g.beast);
 const bool scare=(g.page==ScareGuide && g.scareGuide.age>=0) || (g.page==Play && g.run.scares.id>=0);
 if(scare){
  const float age=g.page==Play?g.run.scares.phase():g.scareGuide.age/1.45f;
  static constexpr V hues[]={
#include "RunnerScareHues.inl"
  };
  static_assert(std::size(hues)==Audio::ScareCount);
  const int id=std::clamp(g.page==Play?int(g.run.scares.id):int(g.scareGuide.entry),0,Audio::ScareCount-1);
  prog.set("who",id);prog.set("hue",hues[id]);
  prog.set("clockTime",age);constexpr U full=0xffffffff;
  quad({0,0,16,0,full},{w,0,17,0,full},{w,h,17,1,full},{0,h,16,1,full});
 }else if(g.page==ScareGuide||g.page==Guide||g.page==Cast)rect(0,0,w,h,0xf1101920);
 g.screen().draw(*this,g,w*.5f,h*.5f);
 if(v.empty())return;
 // Not every page has a 3D pass that follows window size changes.
 prog.use();prog.set("size",w,h);prog.bind("font",font,0);prog.bind("plan",plan,1);prog.set("time",g.previewAge);
 auto& cmd=prog.draw();
 cmd.vertices=encoder().dynamicBuffer(v);cmd.count=U(v.size());
}
