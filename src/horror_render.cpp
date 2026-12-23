#include "horror_render.hpp"
#include <cstring>

using namespace GL;
namespace {
constexpr U table=0x8c2a, rgba32f=0x8814, samples=41;
struct Vertex { V xyz; int8_t normal[3]; B part; B color[4]; };
static_assert(sizeof(Vertex)==20);
void requireArt(bool ok){
    if(!ok)throw std::runtime_error("Invalid jump scare creature bank. Re-export JumpScares.blend.");
}
bool valid(V p){return std::isfinite(dot(p,p)) && dot(p,p)<10000;}
}

void HorrorRender::init(){
    if(empty)return;
    File f("assets/horror/scares.bin");
    char magic[8];
    U header[2];
    f.read(magic,8);f.read(header,2);
    requireArt(!std::memcmp(magic,"HRSCARE1",8) && header[0]==cast.size() && header[1]==samples);
    model.load("horror.vert","horror.frag");
    composite.load("fullscreen.vert","horror_fx.frag");
    glActiveTexture(Tex0+5);
    for(auto& m:cast){
        U n[3];f.read(n,3);f.read(&m.hue);
        requireArt(n[0] && n[0]<=200000 && n[1] && n[1]<=1200000 && n[1]%3==0 &&
                   n[2] && n[2]<=128 && valid(m.hue));
        std::vector<Vertex> vertices(n[0]);
        std::vector<U> indices(n[1]);
        std::vector<Four> frames(3*n[2]*samples);
        f.read(vertices.data(),vertices.size());
        f.read(indices.data(),indices.size());
        f.read(frames.data(),frames.size());
        for(const auto& v:vertices)requireArt(v.part<n[2] && valid(v.xyz));
        for(const auto& i:indices)requireArt(i<n[0]);
        for(const auto& t:frames)requireArt(valid(t.xyz) && std::abs(t.w)<100);
        m.parts=int(n[2]);m.count=int(n[1]);m.array=vao();
        buffer(Array,vertices.size()*sizeof(Vertex),vertices.data());
        attr(0,3,Float,false,20,0);attr(1,3,Byte,true,20,12);
        attr(2,1,UByte,false,20,15);attr(3,4,UByte,true,20,16);
        buffer(Elements,indices.size()*sizeof(U),indices.data());
        U poses=buffer(table,frames.size()*sizeof(Four),frames.data());
        glGenTextures(1,&m.frames);glBindTexture(table,m.frames);
        glTexBuffer(table,rgba32f,poses);
    }
    requireArt(fgetc(f.f)==EOF);
    glActiveTexture(Tex0);
    empty=vao();
    checkGl("Jump scare creatures");
}

void HorrorRender::draw(int id,float phase,int width,int height){
    if(unsigned(id)>=cast.size() || width<1 || height<1 || !(phase>0 && phase<1))return;
    init();
    const auto& current=cast[id];
    const float aspect=float(width)/height;
    const float time=phase*(samples-1);
    const int a=std::min(int(time),int(samples-2));
    // Isolate the apparition's depth and colour from the room and temporal
    // history. The second pass has no access to the simulation or audio.
    int h=std::min(height,1080);
    int w=std::min(2560,std::max(1,int(h*aspect+.5f)));
    stage.resize(w,h,true);
    stage.use();
    glDrawBuffers(1,&Color0);
    glDisable(Cull);glDisable(Blend);glEnable(Test);glDepthMask(true);
    glClearColor(0,0,0,0);glClear(0x4100);
    model.use();
    model.set("aspect",aspect);model.set("hue",current.hue);
    model.set("phase",phase);model.set("who",id);
    model.set("first",a*current.parts*3);
    model.set("stride",current.parts*3);model.set("weight",time-a);
    glActiveTexture(Tex0+5);glBindTexture(table,current.frames);
    model.set("poses",5);
    glBindVertexArray(current.array);
    glDrawElementsInstanced(Tri,current.count,UInt,nullptr,1);

    glBindFramebuffer(Frame,0);glViewport(0,0,width,height);
    glDisable(Test);glEnable(Blend);glBlendFunc(SrcAlpha,OneMinus);
    composite.use();
    composite.bind("stage",stage.tex[0],0);
    composite.set("aspect",aspect);composite.set("hue",current.hue);
    composite.set("phase",phase);composite.set("who",id);
    glBindVertexArray(empty);glDrawArrays(Tri,0,3);
    glDisable(Blend);
}
