// Build with -Isrc and link src/insignia.cpp. No graphics context required.
#include "insignia.hpp"
#include "roster.hpp"
#include <set>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok){if(!ok)throw std::runtime_error("Hero workshop runtime validation failed");}
}
int main(int argc,char** argv)try{
 Insignia::load(argc>1?argv[1]:"assets/insignia.bin");
 std::set<uint64_t> unique;
 int frames=0;
 for(int id=0;id<heroCount;++id){
  Beast b;
  b.model=id;b.size=.5f+.75f*(id%3);
  b.forward={1,0,0};b.right={0,0,1};b.up={0,1,0};b.root={.25f,.23f,.72f};
  Insignia::apply(b,-1);require(b.parts.empty());
  Insignia::apply(b,0);require(!b.parts.empty());
  const auto start=b.parts;
  bool moved=false;
  uint64_t signature=0;
  for(int k=0;k<=240;k++){
   b.parts.clear();Insignia::apply(b,k/120.f);++frames;
   require(b.parts.size()==start.size());
   for(size_t j=0;j<b.parts.size();j++){
    auto& v=b.parts[j];
    float d=len(v.center-start[j].center);
    moved|=d>.0001f;
    require(k!=240||d<1.e-7f);
    require(len(v.center-b.root)<.024f*b.size);
    require(dot(unit(cross(v.ax,v.ay),{}),unit(v.az))>.998f);
    if(k%10==0)for(float a:{v.center.x,v.center.y,v.center.z,v.color.x,v.color.y,v.color.z})
       signature=signature*131+uint64_t(std::lround(1.e6f*(1+a)));
   }
  }
  require(moved&&unique.insert(signature).second);
 }
 std::cout<<"PASS "<<unique.size()<<" independent Blender trait sets, "<<frames<<" frames, loop closure, orientation, size and visibility\n";
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
