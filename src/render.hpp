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
 explicit File(std::string path):f(fopen(path.c_str(),"rb")){
  if(!f)throw std::runtime_error("Cannot open "+path+". Extract the entire release and keep its folders together.");
 }
 ~File(){fclose(f);}
 template<class T>void read(T* p,size_t n=1){
  if(fread(p,sizeof(T),n,f)!=n)throw std::runtime_error("Incomplete game data");
 }
};
struct Four {V xyz;float w=0;};
struct Program {
 U id=0;
 // An optional symbol is defined for the fragment stage only.
 void load(const char*vert,const char*frag,const char* define=nullptr);
 void use()const{glUseProgram(id);}
 int loc(const char* s)const{return glGetUniformLocation(id,s);}
 void set(const char*s,int v)const{glUniform1i(loc(s),v);}
 void set(const char*s,float v)const{glUniform1f(loc(s),v);}
 void set(const char*s,float a,float b)const{glUniform2f(loc(s),a,b);}
 void set(const char*s,V v)const{glUniform3f(loc(s),v.x,v.y,v.z);}
 void set(const char*s,const Four& v)const{glUniform4fv(loc(s),1,&v.xyz.x);}
 void mat(const char*s,V x,V y,V z)const{V basis[]={x,y,z};glUniformMatrix3fv(loc(s),1,0,&basis[0].x);}
 void bind(const char*s,U tex,int slot)const{glActiveTexture(GL::Tex0+slot);glBindTexture(GL::Tex,tex);set(s,slot);}
};
U vao();
U buffer(U type,std::ptrdiff_t size,const void*ptr,U usage=GL::Static);
void attr(int id,int n,U type,bool normalized,int stride,int offset,int div=0);
U image(const char* file,bool repeat=false);
void checkGl(const char* step);
// Live play survives a driver error. Log each kind once and carry on.
void reportGl(const char* step);
struct Target {
 U fbo=0,tex[3]{},depthFormat=GL::Depth24;
 int w=0,h=0;
 void resize(int width,int height,bool main=false);
 void use();
};
struct Batch {int count=0;const void* offset=nullptr;float dist=0;};
struct Detail {Batch level[3][2];};
struct Instances {
 U array=0,stream=0;
 int count=0;
 void init(bool cube,bool low=false);
 void draw(const std::vector<Instance>& v);
};
// World position is the centre of the feet in metres. The Blender hierarchy
// points along +X in its local frame. Phase runs through a clip from 0 to 1.
struct FaunaDraw {int species,clip; float phase,length,yaw; V feet; float tilt=0;};
struct FaunaMesh {
 struct Box {V lo,hi;};
 U array=0,frames=0;
 int count=0,parts=0;
 float radius=0;
 std::array<std::vector<Box>,6> bounds;
 std::array<std::array<V,8>,6*16> contacts{};
 void draw(const Program&,const FaunaDraw&) const;
};
struct Renderer {
 Room room;
 Target gallery,backdrop;
 float boxRadius=0,portraitFocal=1;
 Program portraitRig,studio;
 int desiredWidth=0,desiredHeight=0;
 void portrait(const Beast& actor,int model,float yaw,int width,int height,bool floating=false);
 void specimen(int species,int clip,float phase,float yaw,int width,int height);
 std::vector<FaunaDraw> fauna,webs;
 std::vector<Instance> strikes;
 std::array<FaunaMesh,speciesCount> animalMeshes;
 Target specimenShadow;
 Program faunaRig,contactShade,silk,specimenRig,specimenStudio;
 U silkArray=0;
 int silkVertices=0;
 void initFauna();
 void drawFauna(const Camera&,V right,V up,const Four& projection,V modes);
 std::vector<Detail> pieces;
 Program world,glass,fast,rig,shards,depthOnly,glow,temporal,post;
 // Resolve room depth first, then shade only the nearest opaque surfaces.
 // Needs clip control, because fast.frag and surface.frag otherwise write
 // their own depth and the driver cannot reject a pixel before shading it.
 bool prepass=false;
 static bool canPrepass();
 U vaoRoom,empty,grain,atlas,floorMap,desks;
 Target main,a,b,hist[2];
 Instances beast,smallBeast,debris;
 Camera prev{};
 Four proj{},impact{},flare{},breaches[8]{};
 int quality=1,seq=0,tris=0,lastMode=-1,lastSerial=-1;
 float aperture=.65f,exposure=0;
 // Negative selects manual lighting. Otherwise interpolate the two
 // illuminated states over [0,1]. Night always takes precedence.
 float daylightBlend=-1.f;
 bool greenNVG=false;
 std::vector<Batch> batches[2];
 std::vector<int> counts;
 std::vector<const void*> offsets;
 void init();
 void render(const Camera&,const Beast&,const Damage&,bool grounded,int mode,float t,int w,int h,Target* outputFrame=nullptr);
};
