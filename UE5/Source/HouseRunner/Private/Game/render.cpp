#include "render.hpp"
#include <string_view>
using std::vector;
using std::string;
using Runner::Shader;
using Runner::Kind;

void LoadRunnerContacts(Room& room);

int Program::slot(const char* name){
 const std::string_view key(name);
 #define HR_UNIFORM(field,index) if(key==#field)return index;
 #include "../../../../Shaders/Uniforms.inl"
 #undef HR_UNIFORM
 throw std::runtime_error("Unknown shader constant "+string(name));
}
Runner::Draw& Program::draw()const{
 return encoder().frame.draws.emplace_back(data);
}
U image(const char* name,bool repeat){
 File file(string("assets/")+name+".rgba");U w,h;file.read(&w);file.read(&h);
 if(!w||!h||w>4096||h>4096)throw std::runtime_error("Invalid texture dimensions");
 Runner::Resource& map=encoder().frame.resources.emplace_back();
 map.id=encoder().next++;map.kind=Kind::Image;map.width=w;map.height=h;map.repeat=repeat;
 map.bytes.resize(w*h*4);file.read(map.bytes.data(),map.bytes.size());
 return map.id;
}
void Renderer::init(){
 // CPU survey retained for the navigation grid, particle logic and reset ledger.
 struct Meta {U group,flags,n,counts[3][2];};
 struct Vertex {V p;int8_t n[4];B rgb[4];unsigned short uv[2];B light[4];};
 static_assert(sizeof(Vertex)==28 && sizeof(Meta)==36);
 File data("assets/room.d3");U hdr[4];data.read(hdr,4);
 if(hdr[0]!=0x52483344||hdr[1]!=4838||hdr[2]!=3265813||hdr[3]>34000000)throw std::runtime_error("Wrong apartment version");
 vector<Meta> meta(hdr[1]);vector<Vertex> vertices(hdr[2]);vector<U> idx(hdr[3]);
 data.read(meta.data(),meta.size());data.read(vertices.data(),vertices.size());data.read(idx.data(),idx.size());
 room.pos.reserve(hdr[2]);room.idx.reserve(3768084*3);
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
   U n=m.counts[l][s];
   if(n%3||k+n>idx.size())throw std::runtime_error("Incorrect triangle range");
   for(size_t end=k+n;k<end;k++)if(idx[k]<start||idx[k]>=start+m.n)throw std::runtime_error("Invalid triangle");
  }
  start+=m.n;
 }
 if(k!=idx.size()||start!=vertices.size())throw std::runtime_error("Apartment data mismatch");
 LoadRunnerContacts(room);
}
void Renderer::render(const Camera&,const Beast&,const Damage&,bool,int mode,float,int width,int height){
 main.w=width;main.h=height;
 const float fy=(mode==2?1.353f:1.73205f)*std::min(1.f,width/(1.24f*height));
 proj.xyz={fy*height/width,fy,0};
 if(lastSerial!=int(room.revision)){
  lastSerial=int(room.revision);tris=0;
  for(const auto& p:room.pieces)if(p.present())tris+=p.count/3;
 }
}
