#include "render.hpp"
#include <fstream>
#include <iterator>
using namespace GL;
using std::vector;
using std::string;

// Resolve the optional API at runtime. Drivers exposing the 3.3 core
// profile need not export glClipControl from the linked GL library.
extern "C" {
 void glClearDepth(double);
 void glGetIntegerv(U,int*);
 void* SDL_GL_GetProcAddress(const char*);
 int SDL_GL_ExtensionSupported(const char*);
}
namespace {
constexpr U depth32f=0x8cac, lowerLeft=0x8ca1, zeroToOne=0x935f, minusOneToOne=0x935e;
constexpr U greater=0x0204, greaterEqual=0x0206, less=0x0201;
using ClipControl=void(*)(U,U);
ClipControl clipControl(){
 static const auto fn=[]()->ClipControl{
  int major=0,minor=0;
  glGetIntegerv(0x821b,&major);glGetIntegerv(0x821c,&minor);
  if(major*10+minor<45 && !SDL_GL_ExtensionSupported("GL_ARB_clip_control"))return nullptr;
  return reinterpret_cast<ClipControl>(SDL_GL_GetProcAddress("glClipControl"));
 }();
 return fn;
}
}
static_assert(sizeof(V)==12 && sizeof(Four)==16 && sizeof(Instance)==64);
void checkGl(const char* step){
 U error=glGetError();
 if(error)throw std::runtime_error(string(step)+" GL error "+std::to_string(error));
}
void reportGl(const char* step){
 static unsigned seen=0;
 // A lost context may never report a clear state, so bound the drain.
 for(int i=0;i<8;++i){
  const U error=glGetError();
  if(!error)return;
  const unsigned bit=1u<<(error&31);
  if(seen&bit)continue;
  seen|=bit;
  std::fprintf(stderr,"%s GL error %u. Continuing. Further errors of this kind are not logged.\n",step,error);
 }
}
bool Renderer::canPrepass(){return clipControl()!=nullptr;}
void Program::load(const char* vert,const char* frag,const char* define){
 id=glCreateProgram(); char log[8192]={};int ok=0;
 for(const char* name:{vert,frag}){
  std::ifstream input(string("shaders/")+name);
  if(!input)throw std::runtime_error(string("Missing shader ")+name);
  string code((std::istreambuf_iterator<char>(input)),{});
  if(name==frag&&!clipControl()){
   // Preserve #version as the first line. Only the three depth-tested
   // world fragment shaders opt into the older driver path.
   code.insert(code.find('\n')+1,"#define HR_FRAGMENT_DEPTH\n");
  }
  if(name==frag&&define)code.insert(code.find('\n')+1,string("#define ")+define+'\n');
  const char* src=code.c_str();
  U shader=glCreateShader(name==vert?0x8b31:0x8b30);
  glShaderSource(shader,1,&src,nullptr);glCompileShader(shader);glGetShaderiv(shader,0x8b81,&ok);
  if(!ok){glGetShaderInfoLog(shader,sizeof(log),nullptr,log);throw std::runtime_error(string(name)+" "+log);}
  glAttachShader(id,shader);glDeleteShader(shader);
 }
 glLinkProgram(id);glGetProgramiv(id,0x8b82,&ok);
 if(!ok){glGetProgramInfoLog(id,sizeof(log),nullptr,log);throw std::runtime_error(log);}
}
U vao(){U v;glGenVertexArrays(1,&v);glBindVertexArray(v);return v;}
U buffer(U type,std::ptrdiff_t size,const void*ptr,U usage){
 U b;glGenBuffers(1,&b);glBindBuffer(type,b);glBufferData(type,size,ptr,usage);return b;
}
void attr(int id,int n,U type,bool normal,int stride,int offset,int div){
 glEnableVertexAttribArray(id);
 glVertexAttribPointer(id,n,type,normal,stride,(const void*)(uintptr_t)offset);
 if(div)glVertexAttribDivisor(id,div);
}
static U tex(int w,int h,U depth,bool smooth,const B* pixels=nullptr,bool repeat=false){
 U r;glGenTextures(1,&r);glBindTexture(Tex,r);
 glTexImage2D(Tex,0,depth?depth:RGBA8,w,h,0,depth?Depth:RGBA,depth==depth32f?Float:depth?UInt:UByte,pixels);
 glTexParameteri(Tex,0x2801,pixels?MipLinear:smooth?Linear:Nearest);
 glTexParameteri(Tex,0x2800,smooth?Linear:Nearest);
 for(U k:{0x2802,0x2803})glTexParameteri(Tex,k,repeat?Repeat:Clamp);
 if(pixels)glGenerateMipmap(Tex);
 return r;
}
U image(const char* name,bool repeat){
 File file(string("assets/")+name+".rgba");U w,h;file.read(&w);file.read(&h);
 if(!w||!h||w>4096||h>4096)throw std::runtime_error("Invalid texture dimensions");
 vector<B> data(w*h*4);file.read(data.data(),data.size());return tex(w,h,0,true,data.data(),repeat);
}
void Target::resize(int width,int height,bool full){
 if(w==width&&h==height)return;
 w=width;h=height;
 if(fbo){glDeleteFramebuffers(1,&fbo);glDeleteTextures(3,tex);}
 glGenFramebuffers(1,&fbo);use();
 for(int i=0;i<(full?3:1);++i){
  tex[i]=::tex(w,h,i==2?depthFormat:0,i==0);
  glFramebufferTexture2D(Frame,i==2?DepthAttachment:Color0+i,Tex,tex[i],0);
 }
 U colors[]={Color0,Color0+1};glDrawBuffers(full?2:1,colors);
 if(glCheckFramebufferStatus(Frame)!=Complete)throw std::runtime_error("Incomplete render target");
}
void Target::use(){glBindFramebuffer(Frame,fbo);glViewport(0,0,w,h);}
void Instances::init(bool cube,bool low){
 vector<V> v;vector<U> idx;
 if(cube){
  for(int i=0;i<8;i++)v.push_back({(i&1)?1.f:-1.f,(i&2)?1.f:-1.f,(i&4)?1.f:-1.f});
  idx={0,1,3,0,3,2,4,6,7,4,7,5,0,4,5,0,5,1,2,3,7,2,7,6,0,2,6,0,6,4,1,5,7,1,7,3};
 }else{
  const U w=low?12:20,h=low?8:12;
  for(U j=0;j<=h;j++)for(U i=0;i<=w;i++){
   float x=i*6.2831853f/w,y=(float(j)/h-.5f)*3.14159265f;
   v.push_back({cosf(x)*cosf(y),sinf(x)*cosf(y),sinf(y)});
   U k=j*(w+1)+i;
   if(i<w&&j<h){
    if(j>0)idx.insert(idx.end(),{k,k+1,k+w+1});
    if(j+1<h)idx.insert(idx.end(),{k+w+1,k+1,k+w+2});
   }
  }
 }
 array=vao();count=idx.size();
 buffer(Array,v.size()*12,v.data());attr(0,3,Float,false,12,0);
 buffer(Elements,idx.size()*4,idx.data());stream=buffer(Array,0,nullptr,Stream);
 for(int i=0;i<5;i++)attr(i+1,i==4?4:3,Float,false,64,i*12,1);
}
void Instances::draw(const vector<Instance>& data){
 if(data.empty())return;
 glBindVertexArray(array);glBindBuffer(Array,stream);
 glBufferData(Array,data.size()*sizeof(Instance),data.data(),Stream);
 glDrawElementsInstanced(Tri,count,UInt,nullptr,data.size());
}

void Renderer::init(){
 main.depthFormat=depth32f;
 fast.load("room.vert","fast.frag");world.load("room.vert","surface.frag");
 glass.load("room.vert","surface.frag","HR_GLASS");depthOnly.load("room.vert","depth.frag");
 rig.load("beast.vert","surface.frag");
 shards.load("shards.vert","surface.frag");
 glow.load("fullscreen.vert","glow.frag");post.load("fullscreen.vert","post.frag");
 temporal.load("fullscreen.vert","temporal.frag");
 empty=vao();beast.init(false);smallBeast.init(false,true);debris.init(true);
 grain=image("grain",true);atlas=image("prints");floorMap=image("floor");desks=image("desks");
 checkGl("Textures");
 struct Meta {U group,flags,n,counts[3][2];};
 struct Vertex {V p;int8_t n[4];B rgb[4];unsigned short uv[2];B light[4];};
 static_assert(sizeof(Vertex)==28 && sizeof(Meta)==36);
 File data("assets/room.d3");U hdr[4];data.read(hdr,4);
 if(hdr[0]!=0x52483344||hdr[1]!=4838||hdr[2]!=3265813||hdr[3]>34000000)throw std::runtime_error("Wrong apartment version");
 vector<Meta> meta(hdr[1]);vector<Vertex> vertices(hdr[2]);vector<U> idx(hdr[3]);
 data.read(meta.data(),meta.size());data.read(vertices.data(),vertices.size());data.read(idx.data(),idx.size());
 room.pos.reserve(hdr[2]);room.idx.reserve(3768084*3);pieces.resize(meta.size());
 size_t start=0,k=0;
 for(size_t i=0;i<meta.size();++i){
  const auto& m=meta[i];
  if(m.n==0||start+m.n>vertices.size())throw std::runtime_error("Invalid vertex range");
  Piece piece{};piece.group=m.group;piece.flags=m.flags;
  piece.lo=piece.hi=vertices[start].p;
  for(U j=0;j<m.n;++j){
   auto& v=vertices[start+j];room.pos.push_back(v.p);
   for(int axis=0;axis<3;axis++){
    piece.lo[axis]=std::min(piece.lo[axis],v.p[axis]);piece.hi[axis]=std::max(piece.hi[axis],v.p[axis]);
    piece.color[axis]+=v.rgb[axis];
   }
  }
  piece.color=piece.color/(255.f*m.n);
  piece.first=room.idx.size();piece.count=m.counts[0][0]+m.counts[0][1];
  if(k+piece.count>idx.size())throw std::runtime_error("Invalid collider");
  room.idx.insert(room.idx.end(),idx.begin()+k,idx.begin()+k+piece.count);
  room.pieces.push_back(piece);
  for(int l=0;l<3;l++)for(int s=0;s<2;s++){
   U n=m.counts[l][s];bool reuse=l && !m.counts[l][0]&&!m.counts[l][1];
   pieces[i].level[l][s]=reuse?pieces[i].level[0][s]:Batch{(int)n,(const void*)(k*4),0};
   if(n%3||k+n>idx.size())throw std::runtime_error("Incorrect triangle range");
   for(size_t end=k+n;k<end;k++)if(idx[k]<start||idx[k]>=start+m.n)throw std::runtime_error("Invalid triangle");
  }
  start+=m.n;
 }
 if(k!=idx.size()||start!=vertices.size())throw std::runtime_error("Apartment data mismatch");
 vaoRoom=vao();buffer(Array,vertices.size()*28,vertices.data());buffer(Elements,idx.size()*4,idx.data());
 attr(0,3,Float,false,28,0);attr(1,3,Byte,true,28,12);attr(2,3,UByte,true,28,16);
 attr(3,1,UByte,false,28,19);attr(4,2,UShort,true,28,20);attr(5,4,UByte,true,28,24);
 checkGl("Apartment upload");
}
void Renderer::render(const Camera& cam,const Beast& animal,const Damage& damage,bool grounded,int mode,float t,int width,int height,Target* outputFrame){
 int w=desiredWidth&&!outputFrame?desiredWidth:width,h=desiredHeight&&!outputFrame?desiredHeight:height;
 float displayScale=std::min(float(width)/w,float(height)/h);
 int dw=std::max(1,int(std::round(w*displayScale))),dh=std::max(1,int(std::round(h*displayScale)));
 if(main.w!=w||main.h!=h||mode!=lastMode||damage.serial!=lastSerial)seq=0;
 glActiveTexture(Tex0);
 main.resize(w,h,true);a.resize((w+3)/4,(h+3)/4);b.resize(a.w,a.h);
 if(quality)for(auto& frame:hist)frame.resize(w,h);
 float fy=(mode==2?1.353f:1.73205f)*std::min(1.f,w/(1.24f*h)),fx=fy*h/w;
 // With a 0.72 mm near plane, a conventional 24-bit buffer loses
 // 0.45 mm print-to-mat separation at just 2.33 m. Reversed floating
 // point depth preserves thin layers without shifting visible geometry.
 constexpr float nearZ=.00072f,farZ=13.f;
 Four projection{{fx,fy,-nearZ/(farZ-nearZ)},nearZ*farZ/(farZ-nearZ)};
 // The room, hero, glass, particles and animals all receive the same
 // light weights before tone mapping. An exponential fade spends equal
 // time per stop as the bright contribution falls toward theater light.
 // Keep the title backdrop independent of a previously played run.
 V modes{};
 if(!outputFrame && mode!=2 && daylightBlend>=0){
  const float elapsed=clamp(daylightBlend,0.f,1.f);
  const float bright=(std::exp2(3.f*(1.f-elapsed))-1.f)/7.f;
  modes={bright,1.f-bright,0};
 }else modes[mode]=1;
 const auto& c=cam; V f=c.forward;
 static const float sub[]={.5,.25,.75,.125,.625,.375,.875,.0625};
 int k=seq%8;
 bool valid=quality&&seq&&len(c.eye-prev.eye)<.15f;
 float jx=valid?(sub[k]-.4453125f)/w:0,jy=valid?(((k*3+3)%8+.5f)/8-.5f)/h:0;
 V rx=c.right+f*(2*jx/fx),uy=c.up+f*(2*jy/fy);
 auto setup=[&](const Program& s){
  s.use();s.set("eye",c.eye);s.mat("basis",rx,uy,f);s.set("projection",projection);
  s.set("modes",modes);s.set("actorScale",animal.size);s.set("root",animal.root);s.mat("body",animal.right,animal.forward,animal.up);
  glUniform3fv(s.loc("feet[0]"),6,&animal.feet[0].x);
  s.set("contact",grounded?1.f:0.f);s.set("impact",impact);s.set("flare",flare);
  glUniform4fv(s.loc("breaches[0]"),8,&breaches[0].xyz.x);
  s.bind("grain",grain,0);s.bind("atlas",atlas,1);s.bind("shadowMap",floorMap,2);s.bind("desks",desks,3);
 };
 if(auto clip=clipControl())clip(lowerLeft,zeroToOne);
 glClearDepth(0);glDepthFunc(greater);
 main.use();glEnable(Test);glClearColor(.04f,.05f,.06f,1);glClear(0x4100);glDisable(Blend);
 tris=0;
 if(c.show){
  auto& mesh=quality?beast:smallBeast;setup(rig);glEnable(Cull);mesh.draw(animal.parts);glDisable(Cull);
  tris+=mesh.count/3*animal.parts.size();
 }
 for(auto& list:batches)list.clear();
 V planes[]={f+rx*fx,f-rx*fx,f+uy*fy,f-uy*fy};
 float detail=quality==0? .36f:quality==1?1.f:2.f;
 // Full resolution collision is retained regardless of visual detail tier.
 for(size_t i=0;i<pieces.size();i++){
  const Piece& p=room.pieces[i];if(p.gone)continue;
  V lo=p.lo-c.eye,hi=p.hi-c.eye;
  bool out=false;
  for(V dir:planes){
   V farCorner{dir.x>0?hi.x:lo.x,dir.y>0?hi.y:lo.y,dir.z>0?hi.z:lo.z};
   if(dot(farCorner,dir)<-.0001f){out=true;break;}
  }
  if(out)continue;
  V near{clamp(0,lo.x,hi.x),clamp(0,lo.y,hi.y),clamp(0,lo.z,hi.z)};
  float dist=len(near);int lod=dist>1.60f*detail?2:dist>std::max(.32f,.53f*detail)?1:0;
  if(dist>0 && len(hi-lo)*h<.7f*dist)continue;
  for(int j=0;j<2;j++){
   Batch q=pieces[i].level[lod][j];if(!q.count)continue;
   q.dist=j?-dist:dist;batches[j].push_back(q);tris+=q.count/3;
  }
 }
 auto draw=[&](vector<Batch>& list){
  if(list.empty())return;
  std::sort(list.begin(),list.end(),[](auto x,auto y){return x.dist<y.dist;});
  counts.clear();offsets.clear();
  for(auto q:list){counts.push_back(q.count);offsets.push_back(q.offset);}
  glBindVertexArray(vaoRoom);
  glMultiDrawElements(Tri,counts.data(),UInt,offsets.data(),counts.size());
 };
 if(!strikes.empty()&&!outputFrame){setup(shards);debris.draw(strikes);tris+=strikes.size()*12;}
 if(!damage.parts.empty()){setup(shards);debris.draw(damage.parts);tris+=damage.parts.size()*12;}
 const bool resolved=prepass&&clipControl();
 if(resolved){
  const auto& s=depthOnly;
  s.use();s.set("eye",c.eye);s.mat("basis",rx,uy,f);s.set("projection",projection);
  glColorMask(0,0,0,0);draw(batches[0]);glColorMask(1,1,1,1);
  glDepthFunc(greaterEqual);
 }
 setup(quality?world:fast);draw(batches[0]);
 if(resolved)glDepthFunc(greater);
 if(!fauna.empty()&&!outputFrame)drawFauna(c,rx,uy,projection,modes);
 // Every blended room batch is glass, so its shader omits other materials.
 if(!batches[1].empty())setup(quality?glass:fast);
 glDepthMask(false);glEnable(Blend);glBlendFunc(SrcAlpha,OneMinus);draw(batches[1]);
 glDepthMask(true);glDisable(Blend);glDisable(Test);glBindVertexArray(empty);
 // The inspection studio, title portrait and scares retain normal Z.
 if(auto clip=clipControl())clip(lowerLeft,minusOneToOne);
 glDepthFunc(less);glClearDepth(1);
 U output=main.tex[0];
 if(quality){
  auto& s=temporal;s.use();hist[k%2].use();s.bind("currentFrame",output,0);s.bind("history",hist[1-k%2].tex[0],1);s.bind("zBuf",main.tex[2],2);
  s.set("projection",projection);s.set("prevProj",valid?proj:projection);
  s.mat("rays",c.right,c.up,f);auto& last=valid?prev:c;s.mat("previous",last.right,last.up,last.forward);
  s.set("delta",1.f/w,1.f/h);s.set("jitter",jx,jy);s.set("motion",c.eye-last.eye);
  s.set("keep",valid?(quality==2?.84f:.74f):0.f);glDrawArrays(Tri,0,3);
  output=hist[k%2].tex[0];
 }
 prev=c;proj=projection;lastMode=mode;lastSerial=damage.serial;++seq;
 glow.use();
 for(int pass=0;pass<2;pass++){
  (pass?b:a).use();glow.bind("scene",pass?a.tex[0]:output,0);
  glow.set("pass",pass);glow.set("delta",pass?0.f:.864f/a.w,pass?.864f/a.h:0.f);
  glDrawArrays(Tri,0,3);
 }
 if(outputFrame){outputFrame->resize(width,height);outputFrame->use();}
 else glBindFramebuffer(Frame,0);
 if(dw<width||dh<height){glClearColor(0,0,0,1);glClear(0x4000);}
 glViewport((width-dw)/2,(height-dh)/2,dw,dh);post.use();
 post.bind("scene",output,0);post.bind("gbuf",main.tex[1],1);post.bind("zBuf",main.tex[2],2);
 post.bind("glow",b.tex[0],3);post.set("res",float(w),float(h));post.set("clockTime",t);
 post.set("aperture",aperture);post.set("exposure",exposure);post.set("focusZ",std::max(.022f*animal.size,len(c.eye-animal.root)));
 post.set("greenNVG",int(greenNVG));
 post.set("quality",quality);post.set("projection",projection);post.set("modes",modes);glDrawArrays(Tri,0,3);glViewport(0,0,width,height);
}
