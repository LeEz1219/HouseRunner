#pragma once
#include "beast.hpp"
#include "roster.hpp"
#include <chrono>
#include <random>

// Pick from the displayed rig's sRGB materials, before the portrait shader
// adds lights, shadows and specular highlights. Repeat materials count more.
class TitleAccent {
 int model=-1;
 V selected{};
 std::minstd_rand random;
 static bool readable(V c){
  // Reject neutrals. Minimum luminance for 4.5:1 contrast over #0c141c.
  float high=std::max({c.x,c.y,c.z}), low=std::min({c.x,c.y,c.z});
  if(high-low<.35f||low>.49f*high)return false;
  auto linear=[](float s){return s<=.04045f?s/12.92f:std::pow((s+.055f)/1.055f,2.4f);};
  return .2126f*linear(c.x)+.7152f*linear(c.y)+.0722f*linear(c.z)>=.205f;
 }
public:
 explicit TitleAccent(unsigned seed=unsigned(std::chrono::steady_clock::now().time_since_epoch().count()))
  :random(seed){}
 uint32_t color(const Beast& rig){
  // Only re-roll after switching characters. A moving wing, a hover animation
  // or a navigation event must never cause a fresh draw.
  if(rig.model!=model && !rig.parts.empty()){
   V primary=roster[rig.model].accent, next=primary;
   float farthest=-1;
   unsigned total=0;
   for(const auto& part:rig.parts){
    V c=part.color;
    if(!readable(c))continue;
    float distance=len(c-selected);
    if(model>=0&&distance<.20f){
     // If all colors are too similar, keep the most distinct readable one.
     if(!total&&distance>farthest){next=c;farthest=distance;}
     continue;
    }
    // Weighted reservoir sampling, favoring the rig's signature hue.
    unsigned weight=len(c-primary)<.4f?3:1;
    total+=weight;
    if(std::uniform_int_distribution<unsigned>(1,total)(random)<=weight)next=c;
   }
   selected=next;model=rig.model;
  }
  V c=model==rig.model?selected:roster[rig.model].accent;
  auto channel=[](float v){return uint32_t(clamp(v,0,1)*255+.5f);};
  return 0xff000000u|channel(c.x)|(channel(c.y)<<8)|(channel(c.z)<<16);
 }
};
