// Link the playable rigs, including forge.cpp and visitors.cpp. No GL context required.
#include "../src/title_accent.hpp"
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>

static V unpack(uint32_t color){
 return V{float(color&255),float(color>>8&255),float(color>>16&255)}/255.f;
}
static float luminance(V rgb){
 auto linear=[](float x){return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);};
 return .2126f*linear(rgb.x)+.7152f*linear(rgb.y)+.0722f*linear(rgb.z);
}
static void checkColor(const Beast& rig,uint32_t color){
 V c=unpack(color);
 if(!std::any_of(rig.parts.begin(),rig.parts.end(),
        [&](const Instance& part){return len(part.color-c)<.0035f;}))
  throw std::runtime_error(std::string("Accent absent from rig for ")+roster[rig.model].name);
 if((luminance(c)+.05f)/(luminance(unpack(0xff1c140c))+.05f)<4.5f)
  throw std::runtime_error(std::string("Insufficient active button contrast for ")+roster[rig.model].name);
}
static void checkRoster(bool flying){
 std::set<uint32_t> swatches[heroCount];
 Beast models[heroCount];
 Pose p{{0,0,.00345f},{0,1,0},{0,0,1},0,0,0,!flying};
 for(int i=0;i<heroCount;++i){
  auto& rig=models[i];
  rig.model=i;rig.flight=flying?1:0;rig.hover=flying;rig.update(p,.016f);
  TitleAccent menu(4);
  auto fixed=menu.color(rig);
  checkColor(rig,fixed);
  for(int t=0;t<60;++t){
   rig.update(p,.016f);
   if(menu.color(rig)!=fixed)
    throw std::runtime_error(std::string("Accent flickered during animation for ")+roster[i].name);
  }
 }
 // Include class changes and direct jumps as well as both directions of
 // each class's carousel. Check every ordered pair with a deterministic seed.
 TitleAccent menu(312883);
 for(int trial=0;trial<64;++trial)
  for(auto& first:models)for(auto& second:models)if(first.model!=second.model){
   auto before=menu.color(first);
   auto after=menu.color(second);
   if(len(unpack(after)-unpack(before))<=.14f)
    throw std::runtime_error(std::string("Accent change too subtle from ")+roster[first.model].name+
                             " to "+roster[second.model].name);
   checkColor(second,after);
   swatches[second.model].insert(after);
  }
 for(int i=0;i<heroCount;++i)if(swatches[i].size()<2)
  throw std::runtime_error(std::string("Only one swatch chosen for ")+roster[i].name);
}
int main()try{
 checkRoster(true);
 checkRoster(false);
 std::printf("PASS %d hero palettes, %d ordered switches in flight and at rest, steady poses and button contrast\n",
             heroCount,heroCount*(heroCount-1));
 return 0;
}catch(const std::exception& error){
 std::fprintf(stderr,"FAIL %s\n",error.what());
 return 1;
}
