#pragma once
#include "game.hpp"
#include <cctype>

// Gameplay overlay primitives, in the same resolution-independent coordinates
// as the menu. Shapes share a draw call and need no external textures.
namespace hud {
using std::string;
constexpr U paper=0xfffcfbf5, pale=0xffd9cbb8, steel=0xff584a38, ink=0xff191109,
            mint=0xffbefb65, aqua=0xfff4da5a, amber=0xff62c8ff, flare=0xff6556ff;
constexpr U alpha(U c,int a){return (c&0xffffffu)|(U(a)<<24);}
inline U blend(U a,U b,float t){
 U r=0;
 for(int i=0;i<32;i+=8)r|=U(((a>>i)&255)*(1-t)+((b>>i)&255)*t+.5f)<<i;
 return r;
}
inline string caps(string s){for(char& c:s)c=char(std::toupper((unsigned char)c));return s;}
inline UI::Point pt(float x,float y,U c){return {x,y,.987f,.994f,c};}
inline V hand(float deg){float a=deg*.01745329252f;return {std::sin(a),-std::cos(a)};}
struct instruments {
 UI& u;
 void line(float x,float y,float ex,float ey,float width,U tint){
  float scale=1.f/std::max(.0001f,std::hypot(x-ex,y-ey));
  float nx=(y-ey)*scale,ny=(ex-x)*scale;
  float k=width*.5f,feather=std::min(k,.5f/u.logicalScale);
  auto strip=[&](float a,float b,U c,U e){
   u.quad(pt(x+a*nx,y+a*ny,c),pt(ex+a*nx,ey+a*ny,c),
          pt(ex+b*nx,ey+b*ny,e),pt(x+b*nx,y+b*ny,e));
  };
  U transparent=alpha(tint,0);
  strip(-k-feather,-k+feather,transparent,tint);
  if(k>feather)strip(-k+feather,k-feather,tint,tint);
  strip(k-feather,k+feather,tint,transparent);
 }
 void edge(float x,float y,float end,U c,U d,float weight=1){
  u.quad(pt(x,y,c),pt(end,y,d),pt(end,y+weight,d),pt(x,y+weight,c));
 }
 // Bevel two opposing corners and tint the underside. A shallow lip
 // provides separation on both black walls and sunlit surfaces.
 void plate(float l,float t,float r,float b,float cut=10,U top=0xf82e2215,U bottom=0xf0140f08){
  const U c=blend(top,bottom,cut/(b-t)),d=blend(bottom,top,cut/(b-t));
  u.quad(pt(l+cut,t,top),pt(r-cut,t,top),pt(r-cut,b,bottom),pt(l+cut,b,bottom));
  u.quad(pt(l,t+cut,c),pt(l+cut,t,top),pt(l+cut,b,bottom),pt(l,b,bottom));
  u.quad(pt(r-cut,t,top),pt(r,t,top),pt(r,b-cut,d),pt(r-cut,b,bottom));
  line(l,t+cut,l+cut,t,1,0x58ffffff);
  edge(l+cut,t,r,0x66ffffff,0x32ffffff);
  line(r,b-cut,r-cut,b,1,0x559d8460);
  edge(l,b-1,r-cut,0x12557886,0x656f6044);
 }
 // UVs centred on 7 and 10 select a smooth gradient disk and a soft
 // additive-looking halo in ui.frag. Both are a single quad.
 void orb(float x,float y,float radius,U a,U b,bool glow=false){
  const float p=glow?10.f:7.f;
  u.quad({x-radius,y-radius,p-1,-1,a},{x+radius,y-radius,p+1,-1,a},
         {x+radius,y+radius,p+1,1,b},{x-radius,y+radius,p-1,1,b});
 }
 void halo(float x,float y,float radius,U c){orb(x,y,radius,c,c,true);}
 // Clockwise swept arc with antialiased inner and outer edges. Increasing
 // an arc's fill never moves the graduation marks on the underlying dial.
 void arc(float x,float y,float r,float width,float start,float sweep,U c){
  if(sweep<=.025f)return;
  float feather=std::min(.5f*width,.5f/u.logicalScale);
  int n=std::max(1,int(std::ceil(sweep/7.5f)));
  V axis=hand(start);
  const U clear=alpha(c,0);
  auto vertex=[&](V e,float d,U tint){return pt(x+d*e.x,y+d*e.y,tint);};
  const float a=r-width*.5f,b=r+width*.5f;
  for(int i=1;i<=n;i++){
   V next=hand(start+sweep*i/n);
   auto band=[&](float inner,float outer,U p,U q){
    u.quad(vertex(axis,inner,p),vertex(axis,outer,q),vertex(next,outer,q),vertex(next,inner,p));
   };
   band(a-feather,a+feather,clear,c);
   if(width>2*feather)band(a+feather,b-feather,c,c);
   band(b-feather,b+feather,c,clear);
   axis=next;
  }
 }
 void stroke(float x,float y,float a,float b,float angle,float width,U c){
  V v=hand(angle);line(x+v.x*a,y+v.y*a,x+v.x*b,y+v.y*b,width,c);
 }
 void meter(float x,float y,float w,float h,int count,float ratio,U c,float gap=2){
  const float tilt=h*.36f,pitch=(w+gap-tilt)/count;
  for(int i=0;i<count;i++){
   float start=x+i*pitch;
   auto fill=[&](float q,U left,U right){
    float end=start+(pitch-gap)*q;
    u.quad(pt(start+tilt,y,left),pt(end+tilt,y,right),pt(end,y+h,right),pt(start,y+h,left));
   };
   float f=clamp(ratio*count-i,0,1);
   fill(1,0xff473625,0xff554435);
   if(f>0)fill(f,blend(c,ink,.18f*(1-i/float(count))),blend(c,paper,.10f));
  }
 }
 void infinity(float x,float y,float r,U c){
  float a=x,b=y;
  for(int j=1;j<=40;++j){
   float t=6.28318531f*j/40,xx=x+r*std::sin(t),yy=y+r*.46f*std::sin(t*2);
   line(a,b,xx,yy,r*.236f,c);a=xx;b=yy;
  }
 }
 float label(const string& text,float x,float y,float size,float limit,U color,int face=1,int align=0){
  float measured=u.length(text,size,face);
  return u.text(text,x,y,measured>limit?size*limit/measured:size,color,face,align);
 }
 void key(const string& text,float x,float y,U tint,float maxWidth=128){
  float w=std::min(maxWidth,std::max(24.f,u.length(text,14,1)+12));
  plate(x-w*.5f-1,y-11,x+w*.5f+1,y+12,5,ink,ink);
  plate(x-w*.5f,y-10,x+w*.5f,y+10,4,tint,blend(tint,ink,.1f));
  label(text,x,y+5,14,w-7,ink,1,1);
 }
 void jet(float x,float y,U c,float throttle){
  for(int s:{-1,1}){
   auto p=[&](float i,float j,U tint){return pt(x+s*i,y+j,tint);};
   u.quad(p(2,-7,c),p(17,-1,c),p(12,3,c),p(2,0,c));
   u.quad(p(2,3,paper),p(10,5,paper),p(7,8,c),p(2,7,c));
   line(x+s*3,y+10,x+s*3,y+12+throttle*4,2,c);
  }
  line(x,y+3,x,y-9,3,paper);
 }
 void creature(float x,float y,int id,U c){
  auto dot=[&](float X,float Y,float r,U tint){u.disc({x+X,y+Y},r,tint,u.logicalScale);};
  const bool mammal=id==16||id==17||id==19||id>=38;
  for(int s:{-1,1}){
   if(mammal){dot(10*s,-8,6,c);dot(10*s,-8,3,ink);}
   else{
    line(x+4*s,y-8,x+11*s,y-14,2,c);dot(11*s,-14,1.8f,c);
    for(int j:{-1,0,1}){
     line(x+8*s,y+j*3,x+14*s,y+j*7,2.1f,c);
     line(x+14*s,y+j*7,x+16*s,y+j*10,2,c);
    }
   }
  }
  dot(0,-1,10,c);
  for(int s:{-1,1}){
   dot(4*s,-1,2.4f,ink);
   if(!mammal)line(x+6*s,y+6,x+3*s,y+12,3,c);
  }
  if(mammal)dot(0,6,2.7f,ink);
 }
 void sun(float x,float y,int mode,U c){
  if(mode==2){
   orb(x-1,y,13,c,c);orb(x+5,y-5,12,ink,ink);
   for(int a:{0,90})stroke(x+8,y-7,-4,4,a,2,paper);
  }else{
   orb(x,y,9,c,c);
   for(int j=0;j<8;j++)stroke(x,y,12,16,45*j,2.5f,c);
   if(mode==1){
    u.rect(x-18,y+2,36,16,ink);
    for(int i=0;i<3;i++)u.rect(x-16+i*4,y+3+i*4,32-8*i,2,c);
   }
  }
 }
};
}
