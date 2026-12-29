#pragma once
#ifdef HR_SIMULATION
#error "The simulation must not depend on the renderer"
#endif
#include "platform.hpp"
#include "beast.hpp"
#include "damage.hpp"
#include "fauna.hpp"
#include <string>
#include <array>
#include <cstdio>
#include <stdexcept>

struct File {
 FILE* f;
 explicit File(std::string path):f(HRFiles::open(path)){
  if(!f)throw std::runtime_error("Cannot open "+path+". Extract the entire release and keep its folders together.");
 }
 ~File(){fclose(f);}
 template<class T>void read(T* p,size_t n=1){
  if(fread(p,sizeof(T),n,f)!=n)throw std::runtime_error("Incomplete game data");
 }
};
struct Four {V xyz;float w=0;};
// The portrait camera fit and 2D layout share a small vector parameter table.
struct Program {
 Runner::Shader id=Runner::Shader::UI;
 mutable Runner::Draw data{};
 void use()const{ data.shader=id; }
 static int slot(const char* name);
 void set(const char*s,float v)const{data.params[slot(s)][0]=v;}
 void set(const char*s,int v)const{set(s,float(v));}
 void set(const char*s,float a,float b)const{data.params[slot(s)]={a,b,0,0};}
 void set(const char*s,V v)const{data.params[slot(s)]={v.x,v.y,v.z,0};}
 void set(const char*s,Four v)const{data.params[slot(s)]={v.xyz.x,v.xyz.y,v.xyz.z,v.w};}
 void vectors(const char*s,const V* v,int n)const{
  int i=slot(s);while(n--){data.params[i++]={v->x,v->y,v->z,0};++v;}
 }
 void mat(const char*s,V x,V y,V z)const{V basis[]={x,y,z};vectors(s,basis,3);}
 void bind(const char*,U tex,int index)const{data.textures[index]=tex;}
 Runner::Draw& draw()const;
};
U image(const char* file,bool repeat=false);
// World position is the centre of the feet in metres. The Blender hierarchy
// points along +X in its local frame. Phase runs through a clip from 0 to 1.
struct FaunaDraw {int species,clip; float phase,length,yaw; V feet; float tilt=0;};
struct FaunaMesh {
 struct Box {V lo,hi;};
 int count=0,parts=0;
 float radius=0;
 std::array<std::vector<Box>,6> bounds;
 std::array<std::array<V,8>,6*16> contacts{};
};
struct Renderer {
 Room room;

 float boxRadius=0,portraitFocal=1;
 Program portraitRig;
 int desiredWidth=0,desiredHeight=0;
 void portrait(const Beast& actor,int model,float yaw,int width,int height,bool floating=false);
 void specimen(int species,int clip,float phase,float yaw,int width,int height);
 std::vector<FaunaDraw> fauna,webs;
 std::vector<Instance> strikes;
 std::array<FaunaMesh,speciesCount> animalMeshes;
 Program specimenRig;
 bool faunaReady=false;
 void initFauna();
 struct {int w=1,h=1;} main;
 Four proj{},impact{},flare{},breaches[8]{};
 int quality=1,seq=0,tris=0,lastMode=-1,lastSerial=-1;
 float aperture=.65f,exposure=0;
 // Negative selects manual lighting. Otherwise interpolate the two
 // illuminated states over [0,1]. Night always takes precedence.
 float daylightBlend=-1.f;
 bool greenNVG=false;
 void init();
 void render(const Camera&,const Beast&,const Damage&,bool grounded,int mode,float t,int w,int h);
};
