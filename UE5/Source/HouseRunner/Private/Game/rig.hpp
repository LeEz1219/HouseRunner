#pragma once
#include "beast.hpp"
#include "roster.hpp"

// Model space is millimetres. Transform the complete rig into the local
// contact frame, including articulated feet used for projected shadows.
struct Rig3 {
 Beast& b;
 float t,phase,walk,air,climb,charge,attack,alt,clearance;
 V accent;
 int toes=0;
 float flight=0;
 bool hover=false;
 float hoverBlend=0;
 V flightMount{}; // local anchor for propulsion hardware or magical lift
 V world(V a)const {return (b.right*a.x+b.forward*a.y+b.up*a.z)*.001f;}
 void foot(V p){if(toes<6)b.feet[toes++]=b.root+world(p);}
 void part(V p,V x,V y,V z,V color,float gloss,int profile){
  b.parts.push_back({b.root+world(p),world(x),world(y),world(z),color,8.f*profile+clamp(gloss,.04f,7.f)});
 }
 void oval(V center,V halfSize,V rgb,float gloss=.45f,int profile=0,float pitch=0,float yaw=0,float roll=0){
  auto transform=[&](V v){
   if(pitch)v=rotate(v,{1,0,0},pitch);
   if(roll)v=rotate(v,{0,1,0},roll);
   if(yaw)v=rotate(v,{0,0,1},yaw);
   return v;
  };
  if(std::min({halfSize.x,halfSize.y,halfSize.z})<.00001f)return;
  part(center,transform({halfSize.x,0,0}),transform({0,halfSize.y,0}),transform({0,0,halfSize.z}),rgb,gloss,profile);
 }
 void rod(V a,V end,float width,float depth,V rgb,float gloss=.45f,int profile=0,V xAxis={1,0,0}){
  V d=(end-a)*.5f;if(len(d)<.00001f||width<=0||depth<=0)return;
  V z=unit(d),y=cross(z,xAxis);
  if(dot(y,y)<1.e-6f)y=cross(z,std::abs(z.y)<.9f?V{0,1,0}:V{0,0,1});
  y=unit(y);part((end+a)*.5f,cross(y,z)*width,y*depth,d,rgb,gloss,profile);
 }
};
void mechs(Rig3& r,int model);
void wilds(Rig3& r,int model);
void arcane(Rig3& r,int model);
void propulsion(Rig3& r,int model);
void forgeHero(Rig3& r,int model);
void visitorHero(Rig3& r,int model);
