#include "insignia.hpp"
#include "roster.hpp"
#include <array>
#include <fstream>
#include "RunnerFiles.hpp"
#include <string>
#include <stdexcept>
#include <utility>

namespace {
constexpr int frames=24, fps=12;
struct Edit {
 uint32_t part,profile,tint;
 V move,scale,color;
};
struct Delta {V move{},scale{1,1,1};};
template<size_t N> struct Gesture {
 uint32_t part,profile;
 std::array<Delta,N> keys;
};
struct Motif {
 unsigned count=0;
 std::vector<Instance> keys;
 std::vector<Edit> edits;
 std::vector<Gesture<frames>> gestures;
 std::vector<Gesture<fps>> ultimate;
};
using Bank=std::array<Motif,heroCount>;
Bank bank;
void check(bool ok){
 if(!ok)throw std::runtime_error("Invalid hero ornament data. Re-export Players.blend for this roster.");
}
bool bounded(V v,float limit){
 return std::abs(v.x)<=limit&&std::abs(v.y)<=limit&&std::abs(v.z)<=limit;
}
bool color(V v){return bounded(v,1.001f)&&std::min({v.x,v.y,v.z})>=0;}
bool axis(V v){return bounded(v,20)&&len(v)>.00001f;}
}

void Insignia::load(const char* path){
 static_assert(sizeof(Instance)==64&&sizeof(Edit)==48);
 std::ifstream in(HRFiles::path(path),std::ios::binary);
 if(!in)throw std::runtime_error(std::string("Missing hero ornament bank: ")+path);
 auto bytes=[&](void* v,size_t n){check(bool(in.read(static_cast<char*>(v),n)));};
 auto number=[&](){uint32_t v;bytes(&v,4);return v;};
 Bank next;
 check(number()==0x31475348&&number()==heroCount&&number()==frames&&number()==fps);
 for(int i=0;i<heroCount;i++){
  char name[32]{};bytes(name,32);
  check(!name[31]&&name==std::string(roster[i].name));
  auto& m=next[i];
  m.count=number();
  unsigned edits=number();
  check(m.count>0&&m.count<=128&&edits<=1024);
  m.edits.resize(edits);
  for(auto& edit:m.edits){
   bytes(&edit,sizeof edit);
   check(edit.part<1024&&edit.profile<=6&&edit.tint<=1&&bounded(edit.move,20)&&
         bounded(edit.scale,6)&&std::min({edit.scale.x,edit.scale.y,edit.scale.z})>.001f&&color(edit.color));
  }
  m.keys.resize(m.count*frames);
  bytes(m.keys.data(),m.keys.size()*sizeof(Instance));
  for(unsigned j=0;j<m.keys.size();j++){
   const auto& q=m.keys[j];
   check(bounded(q.center,24)&&axis(q.ax)&&axis(q.ay)&&axis(q.az)&&color(q.color)
         &&q.coat>=0&&q.coat<56&&int(q.coat/8)==int(m.keys[j%m.count].coat/8));
   check(dot(unit(cross(q.ax,q.ay),{}),unit(q.az))>.98f);
  }
 }
 // The append-only sections keep earlier workshop exports readable.
 auto readClips=[&](uint32_t tag,auto member){
  if(in.peek()==std::char_traits<char>::eof())return;
  check(number()==tag);
  for(auto& m:next){
   auto& tracks=m.*member;
   unsigned n=number();check(n<=1024);
   tracks.resize(n);
   for(auto& g:tracks){
    g.part=number();g.profile=number();
    check(g.part<1024&&g.profile<=6);
    bytes(g.keys.data(),sizeof(g.keys));
    for(auto& e:g.keys)check(bounded(e.move,20)&&bounded(e.scale,6)&&
      std::min({e.scale.x,e.scale.y,e.scale.z})>.001f);
   }
  }
 };
 readClips(0x3159454b,&Motif::gestures); // KEY1
 readClips(0x31544c55,&Motif::ultimate); // ULT1
 check(in.peek()==std::char_traits<char>::eof());
 bank=std::move(next);
}

unsigned Insignia::ornamentCount(int model){
 return unsigned(model)<bank.size()?bank[model].count:0;
}
void Insignia::apply(Beast& hero,float age,float ultimateAge){
 if(unsigned(hero.model)>=bank.size())return;
 const auto& m=bank[hero.model];
 if(!m.count)return;
 float scale=.001f*clamp(hero.size,.5f,2.f);
 auto world=[&](V p){return (hero.right*p.x+hero.forward*p.y+hero.up*p.z)*scale;};
 for(const auto& e:m.edits){
  if(e.part>=hero.parts.size())continue;
  auto& p=hero.parts[e.part];
  if(unsigned(p.coat/8)!=e.profile)continue;
  p.center+=world(e.move);
  p.ax*=e.scale.x;p.ay*=e.scale.y;p.az*=e.scale.z;
  if(e.tint)p.color=e.color;
 }
 // Corrections use local millimetres and multiplicative axis factors.
 // Both layers affect the real rig before any ornaments are appended.
 auto pose=[&](const auto& tracks,float frame,bool loop){
  const unsigned i=unsigned(frame);
  const float weight=frame-i;
  const Delta rest{};
  for(const auto& g:tracks){
   if(g.part>=hero.parts.size()||i>=g.keys.size())continue;
   auto& p=hero.parts[g.part];
   if(unsigned(p.coat/8)!=g.profile)continue;
   const auto& a=g.keys[i];
   const auto& b=i+1<g.keys.size()?g.keys[i+1]:(loop?g.keys[0]:rest);
   p.center+=world(mix(a.move,b.move,weight));
   V s=mix(a.scale,b.scale,weight);
   p.ax*=s.x;p.ay*=s.y;p.az*=s.z;
  }
 };
 if(ultimateAge>=0&&ultimateAge<1)pose(m.ultimate,ultimateAge*fps,false);
 if(age<0||!std::isfinite(age))return;
 float frame=std::fmod(age,2.f)*fps;
 const unsigned index=unsigned(frame)%frames;
 const float t=frame-std::floor(frame);
 pose(m.gestures,frame,true);
 const auto* a=m.keys.data()+m.count*index;
 const auto* b=m.keys.data()+m.count*((index+1)%frames);
 for(unsigned i=0;i<m.count;++i){
  const auto& p=a[i];const auto& q=b[i];
  // Reconstruct an orthogonal basis even while a fast-moving vane turns.
  auto axisAt=[&](V u,V v){return unit(mix(unit(u),unit(v),t),unit(u));};
  auto radius=[&](V u,V v){return len(u)*(1-t)+len(v)*t;};
  V z=axisAt(p.az,q.az),x=axisAt(p.ax,q.ax);
  V y=unit(cross(z,x),unit(p.ay));x=cross(y,z);
  hero.parts.push_back({hero.root+world(mix(p.center,q.center,t)),
                        world(x)*radius(p.ax,q.ax),world(y)*radius(p.ay,q.ay),
                        world(z)*radius(p.az,q.az),mix(p.color,q.color,t),
                        p.coat*(1-t)+q.coat*t});
 }
}
