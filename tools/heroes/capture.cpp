// Export articulated C++ poses to the editable Blender hero workshop.
#include "beast.hpp"
#include "roster.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace {
std::ofstream out;
void number(uint32_t n){out.write(reinterpret_cast<const char*>(&n),4);}
void name(const char* text){
 const size_t n=std::strlen(text);
 number(uint32_t(n));out.write(text,n);
}
constexpr int fps=12;
struct Clip { const char* name; int frames; };
constexpr Clip timeline[]={{"Idle",12},{"Walk",12},{"Jump",8},{"Primary",12},
                           {"Secondary",8},{"Ultimate",12},{"Flight",16},{"Hover",16},{"Trait",24}};
static_assert(sizeof(Instance)==64);
void pose(int id,int clip,int count){
 Beast hero;hero.model=id;
 Pose p;
 p.facing={0,1,0};p.up={0,0,1};p.grounded=true;
 if(clip==1){
  // Three complete strides per second. Pre-roll the stance blend.
  p.speed=.033f/.94f;
  hero.update(p,.33333333f);
 }
 if(clip==7){hero.flight=1;hero.hover=true;p.grounded=false;hero.update(p,.5f);}
 for(int i=0;i<count;++i){
  float t=float(i)/(count-1),rise=0;
  p.attack=p.charge=0;
  p.center={0,0,hero.radius};
  if(clip==2){
   p.grounded=i==0||i==count-1;
   p.center.z+=.012f*t*(1-t);
   rise=.18f*(1-2*t);
  }
  if(clip==3){
   if(i<6)p.charge=i*.2f;
   else p.attack=(11-i)*.2f;
  }
  if(clip==4){hero.secondary=true;p.attack=i==0?0:(7-i)/6.f;}
  if(clip==5){
   hero.secondary=true;
   p.charge=i<=3?i/3.f:0;
   p.attack=i<4?0:(11-i)/7.f;
  }
  if(clip==6||clip==7){
   hero.flight=clip==7?1.f:std::min(1.f,i/4.f);
   hero.hover=clip==7;
   p.grounded=false;
   p.center.z+=clip==7?.0035f+.00036f*std::sin(6.2831853f*t):.0035f*t;
   rise=clip==7?0.f:.18f;
  }
  if(clip==8)p.charge=.72f*std::sin(t*3.14159265f);
  hero.update(p,1.f/fps,.016f,rise);
  if(hero.parts.size()<20||hero.parts.size()>1024)throw std::runtime_error("Invalid part count");
  number(uint32_t(hero.parts.size()));
  out.write(reinterpret_cast<const char*>(hero.parts.data()),hero.parts.size()*sizeof(Instance));
 }
}
}
int main(int argc,char** argv)try{
 if(argc!=2){std::fprintf(stderr,"Expected output file path\n");return 2;}
 out.exceptions(std::ios::badbit|std::ios::failbit);
 out.open(argv[1],std::ios::binary);
 out.write("HRW1",4);number(std::size(roster));number(fps);number(std::size(timeline));
 for(auto clip:timeline){name(clip.name);number(clip.frames);}
 for(int i=0;i<int(std::size(roster));i++){
  const auto& entry=roster[i];
  name(entry.name);name(entry.type);name(entry.primary);name(entry.secondary);name(entry.ultimate);
  name(heroClasses[entry.classId].name);name(heroClasses[entry.classId].trait);
  number(entry.classId);number(classRow(i));
  out.write(reinterpret_cast<const char*>(&entry.accent),sizeof(V));
  for(int clip=0;clip<int(std::size(timeline));clip++)pose(i,clip,timeline[clip].frames);
 }
 out.close();
 std::printf("%zu rigs, %zu clips per rig\n",std::size(roster),std::size(timeline));
 return 0;
}catch(const std::exception& e){std::fprintf(stderr,"Hero capture failed: %s\n",e.what());return 1;}
