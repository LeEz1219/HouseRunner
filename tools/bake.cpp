// Offline irradiance and visibility baker. Link against Embree 4.
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <vector>
#include <omp.h>
using namespace std;
using u=uint32_t; using b=uint8_t;
struct V{
 float x,y,z;
 V operator+(V q)const{return {x+q.x,y+q.y,z+q.z};}
 V operator-(V q)const{return {x-q.x,y-q.y,z-q.z};}
 V operator*(float k)const{return {x*k,y*k,z*k};}
 float dot(V q)const{return x*q.x+y*q.y+z*q.z;}
 float sq()const{return dot(*this);}
 V unit()const{return (*this)*(1.f/sqrtf(max(1.e-16f,sq())));}
 V cross(V a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
};
struct alignas(16) Ray {V origin;float near;V dir;float time;float far;u mask,id,flags;};
extern "C" {
 void* rtcNewDevice(const char*);void* rtcNewScene(void*);void* rtcNewGeometry(void*,int);
 void* rtcSetNewGeometryBuffer(void*,int,u,int,size_t,size_t);
 void rtcCommitGeometry(void*); u rtcAttachGeometry(void*,void*);void rtcCommitScene(void*);void rtcOccluded1(void*,Ray*,void*);u rtcGetDeviceError(void*);
}
void* scene;
bool clearRay(V p,V dir,float maxdist){
 Ray ray{p,.000175f,dir,0,maxdist,0xffffffff,0,0};
 rtcOccluded1(scene,&ray,nullptr);return ray.far>0;
}

// HRM3 contains piece-local indices and 36-byte little-endian records.
// Example from the repository root: g++ -std=c++17 -O3 -fopenmp tools/bake.cpp -l:libembree4.so.4 -o /tmp/hr-bake
// Run /tmp/hr-bake path/to/Apartment.hrm assets/shade.bin assets/desks.rgba
struct Record{V p,n; float s,t; b r,g,blue,kind;};
struct Vertex{V p,n;};
struct Tri{u a,b,c;};
struct Shade{b day,night,ao,bounce;};
static_assert(sizeof(Record)==36 && sizeof(Tri)==12 && sizeof(Shade)==4);
vector<Vertex> v;
vector<Tri> faces;
static void check(bool ok, const char* msg){
 if(!ok){fprintf(stderr,"bake: %s\n",msg); exit(1);}
}
template<class T>void load(FILE*fp,T*dst,size_t count){
 check(fread(dst,sizeof(T),count,fp)==count,"unexpected end of HRM3 stream");
}
void* device;
void* geometry;
extern "C" {
 void rtcReleaseGeometry(void*);
 void rtcReleaseScene(void*);
 void rtcReleaseDevice(void*);
}
void setup(const char *file){
 FILE*fp=fopen(file,"rb");
 check(fp,"cannot open input geometry");
 u h[2]; load(fp,h,2);
 check(h[0]==0x334d5248 && h[1] <=100000,"invalid HRM3 header");
 vector<Tri> shadows;
 v.reserve(3300000); faces.reserve(3800000); shadows.reserve(3800000);
 for(u i=0;i<h[1];i++){
  u g[5];load(fp,g,5);
  check(g[0]==i+1 && g[3]<=5000000 && g[4]<=5000000,"invalid piece");
  vector<Record> r(g[3]); load(fp,r.data(),r.size());
  vector<Tri> f(g[4]); load(fp,f.data(),f.size());
  u iv=v.size();
  for(const Record &a:r){
   v.push_back({V{a.p.y,a.p.x,a.p.z}*.001f,{a.n.y,a.n.x,a.n.z}});
  }
  for(auto tri:f){
   check(max({tri.a,tri.b,tri.c})<r.size(),"invalid vertex index");
   b k=r[tri.a].kind;
   tri.a+=iv; tri.b+=iv; tri.c+=iv; faces.push_back(tri);
   // Exclude translucent, emissive and printed overlays from occluders.
   if(k!=6&&k!=9&&k!=14&&k!=15&&k!=7) shadows.push_back(tri);
  }
 }
 fclose(fp);
 device=rtcNewDevice("threads=8"); check(device,"Embree 4 unavailable");
 scene=rtcNewScene(device); geometry=rtcNewGeometry(device,0);
 auto p=(V*)rtcSetNewGeometryBuffer(geometry,1,0,0x9003,12,v.size());
 auto t=(Tri*)rtcSetNewGeometryBuffer(geometry,0,0,0x5003,12,shadows.size());
 check(p&&t,"could not allocate ray-tracing acceleration buffers");
 for(u i=0;i<v.size();++i)p[i]=v[i].p;
 copy(shadows.begin(),shadows.end(),t);
 rtcCommitGeometry(geometry);rtcAttachGeometry(scene,geometry);rtcCommitScene(scene);
 check(rtcGetDeviceError(device)==0,"Embree build failed");
 fprintf(stderr,"scene: %zu vertices, %zu triangles, %zu shadow casters\n",v.size(),faces.size(),shadows.size());
}
struct Light{V pos,spread;float power,range;int mode;};
const Light lights[]={
 {{1.30,.62,2.035},{.21,1.0,.01},4.65,6,0},{{2.91,-.55,2.03},{.2,.99,.01},3.5,4.5,0},
 {{-.945,.53,.65},{.27,.683,.005},.19,2.1,0},{{-.945,.53,.38},{.27,.68,.01},.18,1.6,0},
 {{-.935,.53,1.285},{.24,.68,.01},.30,2.25,0},{{.0,-.043,.426},{.61,.26,.005},.115,1.1,0},
 {{2.24,-.45,1.54},{.11,.51,.003},.137,1.1,0},{{2.61,1.83,1.73},{.38,.38,.03},.49,1.7,0},
 {{4.83,-.52,2.04},{.24,.24,.02},3.5,4.3,0},{{4.78,.99,2.04},{.24,.24,.02},4.0,4.3,0},
 {{-.72,1.70,1.72},{.095,.06,.09},.66,3.8,1},{{.04,1.71,1.02},{.90,.04,.475},.34,2.5,1},
 {{1.8,1.71,1.414},{.055,.066,.035},.53,3.25,1},{{1.8,-1.315,1.91},{1.1,.04,.09},.38,2.8,1},
 {{4.07,1.33,1.268},{.21,.52,.025},.285,2.4,1},{{5.25,-1.05,1.87},{.26,.09,.02},.237,2.7,1},
 {{-.12,-1.318,1.98},{1.2,.022,.06},.31,2.8,1}
};
inline u hash32(u x){x ^= x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
float rand01(u& seed){seed=hash32(seed+57891);return (seed>>8)*(1.f/(1<<24));}
b sat(float v){return (b)(clamp(v,0.f,1.f)*255+.5f);}
Shade shade(V p,V n,u id){
 if(n.sq()<.2)n={0,0,1};
 n=n.unit();p=p+n*.00056f;u state=hash32(id+7356);
 V s=n.cross(abs(n.z)<.8?V{0,0,1}:V{1,0,0}).unit(),t=n.cross(s);
 float ao=0,gi=0,day=0,night=0;
 int samples=160;float angle=rand01(state)*6.2831853f;
 for(int i=0;i<samples;i++){
  float a=angle+2.3999632f*i,z=(i+.5f)/samples;V dir=n*sqrtf(1-z)+(s*cosf(a)+t*sinf(a))*sqrtf(z);
  bool ok=clearRay(p,dir,i%2==0?.072f:.42f);
  ao+=ok?1:0;gi+=ok?(.72f+.28f*dir.z):.092f;
 }
 ao/=samples;gi/=samples;
 for(const Light&l:lights){
  V dif=l.pos-p;float d=dif.sq();
  if(d>l.range*l.range)continue;
  float inv=1.f/sqrtf(max(.0001f,d));float direct=n.dot(dif)*inv;
  if(direct<-.12f)continue;
  float nd=clamp(direct+.08f,.018f,1.f);int steps=(d<.5f?68:48);
  float total=0,offset=rand01(state);
  for(int j=0;j<steps;j++){
   float u=(j+rand01(state))/steps-.5f,w=fmodf(j*.6180339f+offset,1.f)-.5f;
   V delta=dif+V{l.spread.x*w,l.spread.y*u,l.spread.z*(rand01(state)-.5f)};
   total+=clearRay(p,delta,.999f);
  }
  float g=clamp((1.f-d/(l.range*l.range))*3.5f,0.f,1.f);
  float power=(total/steps)*g*nd*l.power/(d+(l.mode==0?.073f:.104f));
  if(l.mode==0)day+=power;else night+=power;
 }
 return {sat(sqrtf(day/6.0f)),sat(sqrtf(night/2.0f)),sat(ao),sat(gi)};
}

// Filter over short mesh edges only. Hard edges are separate vertices.
// Spatial seeding keeps visibility consistent at cell boundaries.
u seedFor(V p){
 return hash32(u(int(roundf(p.x*50000))))^hash32(31+u(int(roundf(p.y*50000))))^hash32(733+u(int(roundf(p.z*50000))));
}
void filter(vector<Shade>&sh){
 struct Gather {float day,night,ao,bounce,weight;};
 vector<Gather> acc(v.size());
 auto add=[&](u i,u j){
  const auto &a=v[i],&b=v[j];
  const float w=max(0.f,a.n.dot(b.n))/(1.f+250.f*(a.p-b.p).sq());
  auto &q=acc[i]; q.day+=sh[j].day*w; q.night+=sh[j].night*w;
  q.ao+=sh[j].ao*w; q.bounce+=sh[j].bounce*w; q.weight+=w;
 };
 for(auto t:faces){add(t.a,t.b);add(t.b,t.c);add(t.c,t.a);}
 for(size_t i=0;i<sh.size();++i){
  const auto &q=acc[i];
  auto blend=[&](float a,float c){return b((a*6+c)/(6+q.weight)+.5f);};
  auto &s=sh[i];s={blend(s.day,q.day),blend(s.night,q.night),blend(s.ao,q.ao),blend(s.bounce,q.bounce)};
 }
}

// Horizontal close-up surfaces use a finer light atlas than the fracture-cell grid.
// The first half of the atlas covers the coffee table. The second covers the desk.
static void bakeDesks(const char *filename){
 constexpr u W=1024,H=2*W;
 vector<Shade> pixels(W*H),temp(W*H);
 #pragma omp parallel for schedule(dynamic,64)
 for(int i=0;i<int(W*H);++i){
  const float x=(i%W+.5f)/W,y=(i/W%W+.5f)/W;
  bool desk=(i/W>=W);
  V p=desk ? V{2.f+.82f*x,-1.4f+1.32f*y,.755f} : V{-.41f+.84f*x,-.26f+.48f*y,.480f};
  pixels[i]=shade(p,{0,0,1},seedFor(p));
 }
 // Separable binomial filter reduces sample noise without crossing atlas boundaries.
 for(int pass=0;pass<2;++pass){
  #pragma omp parallel for
  for(int i=0;i<int(W*H);++i){
   int sum[4]={};
   int stride=pass?W:1;
   int x=(i/stride)%W;
   for(int j=-2;j<=2;++j){
    int offset=clamp(x+j,0,int(W)-1)-x;
    auto c=pixels[i+stride*offset];
    int w=j==0?6:abs(j)==1?4:1;
    sum[0]+=c.day*w;sum[1]+=c.night*w;sum[2]+=c.ao*w;sum[3]+=c.bounce*w;
   }
   temp[i]={b((sum[0]+8)/16),b((sum[1]+8)/16),b((sum[2]+8)/16),b((sum[3]+8)/16)};
  }
  pixels.swap(temp);
 }
 FILE*fp=fopen(filename,"wb");check(fp,"cannot open light atlas");
 const u header[]={W,H};
 check(fwrite(header,sizeof(u),2,fp)==2,"atlas header write failed");
 check(fwrite(pixels.data(),sizeof(Shade),pixels.size(),fp)==pixels.size(),"atlas write failed");
 check(fclose(fp)==0,"atlas close failed");
}
int main(int argc,char**argv){
 check(argc==3 || argc==4,"expected Apartment.hrm, output shade.bin and optional desks.rgba paths");
 double start=omp_get_wtime(); setup(argv[1]);
 if(argc==4) bakeDesks(argv[3]);
 vector<Shade> irradiance(v.size());
 for(u begin=0;begin<v.size();begin+=500000){
  u end=min(u(v.size()),begin+500000);
  #pragma omp parallel for schedule(dynamic,128)
  for(u i=begin;i<end;i++)irradiance[i]=shade(v[i].p,v[i].n,seedFor(v[i].p));
  fprintf(stderr,"%u / %zu vertices in %.1fs\n",end,v.size(),omp_get_wtime()-start);
 }
 rtcReleaseGeometry(geometry);rtcReleaseScene(scene);rtcReleaseDevice(device);
 filter(irradiance);
 FILE*fp=fopen(argv[2],"wb"); check(fp,"cannot open output");
 check(fwrite(irradiance.data(),sizeof(Shade),irradiance.size(),fp)==irradiance.size(),"output write failed");
 check(fclose(fp)==0,"output close failed");
 fprintf(stderr,"done in %.1fs\n",omp_get_wtime()-start);
}
