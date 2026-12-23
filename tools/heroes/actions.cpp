// Exercise the two Blender layers on live C++ bodies, with and without flight.
#include "insignia.hpp"
#include "roster.hpp"
#include <set>
#include <iostream>
#include <stdexcept>
namespace {
void require(bool ok){if(!ok)throw std::runtime_error("Action composition test failed");}
}
int main(int argc,char** argv) try{
 Insignia::load(argc>1?argv[1]:"assets/insignia.bin");
 std::set<uint64_t> signatures;
 int samples=0;
 for(int i=0;i<heroCount;++i){
  uint64_t signature=0;
  for(int flight:{0,1}){
   Beast hero;hero.model=i;hero.flight=float(flight);hero.secondary=true;
   Pose pose;pose.up=flight?V{0,1,0}:V{0,0,1};pose.facing={1,0,0};
   pose.center=pose.up*hero.radius;pose.grounded=!flight;
   for(int k=0;k<=120;++k){
    float age=k/120.f;
    pose.charge=k<=30?k/30.f:0;pose.attack=k>=40?(120-k)/80.f:0;
    hero.update(pose,1.f/120);
    Beast base=hero,ult=hero,trait=hero,both=hero;
    Insignia::apply(base,-1);Insignia::apply(ult,-1,age);
    Insignia::apply(trait,.611f+age);Insignia::apply(both,.611f+age,age);
    require(base.parts.size()==ult.parts.size()&&trait.parts.size()==both.parts.size());
    require(trait.parts.size()>base.parts.size());
    float distance=0;
    for(size_t j=0;j<base.parts.size();++j){
     auto a=base.parts[j],b=ult.parts[j],c=trait.parts[j],d=both.parts[j];
     V offset=b.center-a.center;
     require(len(offset-(d.center-c.center))<1.e-7f);
     for(auto member:{&Instance::ax,&Instance::ay,&Instance::az}){
      float original=len(a.*member);require(original>0);
      require(std::abs(len(b.*member)*len(c.*member)/original-len(d.*member))<1.e-7f);
      if(k==0||k==120)require(len(b.*member-a.*member)<1.e-7f);
     }
     distance=std::max(distance,len(offset));
     if(!flight&&k%10==0)for(float x:{offset.x,offset.y,offset.z})
         signature=signature*131+uint64_t(std::lround(1.e7f*(.01f+x)));
    }
    for(size_t j=base.parts.size();j<both.parts.size();++j)
     require(len(both.parts[j].center-trait.parts[j].center)<1.e-8f);
    require(distance<.006f);
    if(k==0||k==120)require(distance<1.e-7f);
    if(k==30||k==40)require(distance>.0001f);
    ++samples;
   }
  }
  require(signatures.insert(signature).second);
 }
 std::cout<<"PASS "<<signatures.size()<<" unique ultimate motions, "<<samples
          <<" grounded and airborne samples, trait composition, 1s recovery\n";
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
