#include "render.hpp"
#include <cstring>

using namespace GL;
using std::vector;

namespace {
constexpr U textureBuffer=0x8c2a, rgba32f=0x8814;
constexpr int nClips=6,nSamples=16;
constexpr V Z{0,0,1};

struct Vertex { V p,n,col; U joint; };
struct Transform {
    Four rows[3];
    V operator()(V p)const{
        V q;
        for(int i=0;i<3;++i) q[i]=dot(p,rows[i].xyz)+rows[i].w;
        return q;
    }
};
// Store each Blender pose as a unit dual quaternion. In particular, the
// rolling pill bug and beating wings must retain their volume between keys.
struct JointPose {
    Four rotation, displacement;
    explicit JointPose(const Transform& t){
        const auto& m=t.rows;
        const float trace=m[0].xyz.x+m[1].xyz.y+m[2].xyz.z;
        if(trace>0){
            rotation.w=.5f*std::sqrt(1+trace);
            for(int i=0;i<3;i++){
                const int j=(i+1)%3,k=(i+2)%3;
                rotation.xyz[i]=(m[k].xyz[j]-m[j].xyz[k])/(4*rotation.w);
            }
        }else{
            int i=m[1].xyz.y>m[0].xyz.x?1:0;
            if(m[2].xyz.z>m[i].xyz[i])i=2;
            const int j=(i+1)%3,k=(i+2)%3;
            const float s=.5f*std::sqrt(1+2*m[i].xyz[i]-trace);
            rotation.xyz[i]=s;
            rotation.xyz[j]=(m[j].xyz[i]+m[i].xyz[j])/(4*s);
            rotation.xyz[k]=(m[k].xyz[i]+m[i].xyz[k])/(4*s);
            rotation.w=(m[k].xyz[j]-m[j].xyz[k])/(4*s);
        }
        V p{m[0].w,m[1].w,m[2].w};
        displacement.xyz=(p*rotation.w+cross(p,rotation.xyz))*.5f;
        displacement.w=-.5f*dot(p,rotation.xyz);
    }
};
static_assert(sizeof(Vertex)==40 && sizeof(Transform)==48 && sizeof(JointPose)==32);
struct PoseFrame {
    int a,b;
    float weight;
    explicit PoseFrame(const FaunaDraw& d){
        float f=(d.phase-std::floor(d.phase))*nSamples;
        int index=std::clamp(int(f),0,nSamples-1);
        a=d.clip*nSamples+index;
        b=d.clip*nSamples+(index+1)%nSamples;
        weight=f-index;
    }
};

void pose(const Program& s,const FaunaDraw& d){
    V x{std::cos(d.yaw),std::sin(d.yaw),0};
    // Rotate the complete articulated pose and the toe contact shadows
    // about the local lateral axis while traversing a ledge.
    V y=cross(Z,x);
    x=x*std::cos(d.tilt)+Z*std::sin(d.tilt);
    s.mat("orientation",x,y,cross(x,y));
    s.set("origin",d.feet);
    s.set("unitLength",d.length);
}
void view(const Program& s,V eye,V right,V up,V forward,Four projection){
    s.use();
    s.set("eye",eye);
    s.mat("basis",right,up,forward);
    s.set("projection",projection);
}
bool sane(V p){return std::isfinite(dot(p,p)) && dot(p,p)<1.e6f;}
void loadAnimal(File& file, FaunaMesh& m){
    U n[3];file.read(n,3);
    auto require=[](bool valid){
        if(!valid)throw std::runtime_error("Invalid fauna mesh or motion data");
    };
    require(n[0] && n[0]<=1000000 && n[1] && n[1]<=6000000 && n[1]%3==0 && n[2] && n[2]<=128);
    vector<Vertex> vertices(n[0]);
    vector<U> indices(n[1]);
    vector<Transform> transforms(n[2]*nClips*nSamples);
    file.read(vertices.data(),vertices.size());
    file.read(indices.data(),indices.size());
    file.read(transforms.data(),transforms.size());
    for(const auto& v:vertices)
        require(sane(v.p)&&sane(v.n)&&sane(v.col)&&v.joint<n[2]);
    for(U i:indices)require(i<n[0]);
    for(const auto& t:transforms)for(auto r:t.rows)
        require(sane(r.xyz)&&std::abs(r.w)<1000);
    m.count=int(n[1]);
    m.parts=int(n[2]);
    // Keep one box per part for steady framing across all 16 samples.
    // The studio adds a small margin for rotation between the keys.
    float radius2=0;
    for(int clip=0;clip<nClips;++clip){
        auto& boxes=m.bounds[clip];
        boxes.resize(m.parts,{{1.e8f,1.e8f,1.e8f},{-1.e8f,-1.e8f,-1.e8f}});
        for(int k=0;k<nSamples;++k){
            int frame=clip*nSamples+k;
            auto& feet=m.contacts[frame];
            for(V& p:feet)p={0,0,1};
            for(const Vertex& v:vertices){
                auto& box=boxes[v.joint];
                V p=transforms[frame*m.parts+v.joint](v.p);
                radius2=std::max(radius2,dot(p,p));
                for(int j=0;j<3;j++){
                    box.lo[j]=std::min(box.lo[j],p[j]);
                    box.hi[j]=std::max(box.hi[j],p[j]);
                }
                // Capture the eight lowest contact patches under the feet.
                // No dependence on names or on the number of legs in a rig.
                if(p.z<.1f && std::abs(p.y)>.08f){
                    int index=(p.y>0?4:0)+std::clamp(int(3.4f*p.x+2),0,3);
                    if(p.z<feet[index].z)feet[index]=p;
                }
            }
        }
        boxes.erase(std::remove_if(boxes.begin(),boxes.end(),
            [](auto& b){return b.hi.x<b.lo.x;}),boxes.end());
    }
    m.radius=std::sqrt(radius2);
    m.array=vao();
    buffer(Array,vertices.size()*sizeof(Vertex),vertices.data());
    attr(0,3,Float,false,40,0);attr(1,3,Float,false,40,12);
    attr(2,3,Float,false,40,24);attr(3,1,UInt,false,40,36);
    buffer(Elements,indices.size()*sizeof(U),indices.data());
    // At most 24,576 RGBA texels per animal, below the 3.3 minimum of
    // 65,536. No per-frame matrix uploads or oversized uniform arrays.
    vector<JointPose> poses;
    poses.reserve(transforms.size());
    for(auto& mtx:transforms)poses.emplace_back(mtx);
    U data=buffer(textureBuffer,poses.size()*sizeof(JointPose),poses.data());
    glGenTextures(1,&m.frames);glBindTexture(textureBuffer,m.frames);
    glTexBuffer(textureBuffer,rgba32f,data);
}

// Small irregular silk hammocks. Ribbons stay subpixel-antialiased even
// when a corner of the web projects nearly parallel to the camera ray.
void makeSilk(U& array,int& count){
    struct Point {V p,tangent;float side;};
    vector<Point> vertices;
    auto strand=[&](V a,V b){
        V t=unit(b-a);
        vertices.insert(vertices.end(),{{a,t,-1},{b,t,-1},{b,t,1},
                                        {b,t,1},{a,t,1},{a,t,-1}});
    };
    constexpr int spokes=13;
    auto point=[](int j,int i){
        i%=spokes;
        float a=6.2831853f*i/spokes+.078f*std::sin(i*2.6f);
        float r=(.26f+.318f*j)*(1+.128f*std::sin(5*a)+.074f*std::cos(7*a));
        float h=.012f+.134f*std::sin(3.14159265f*j/6.f)*(.76f+.22f*std::cos(3*a));
        return V{r*std::cos(a),r*std::sin(a)*.8f,h};
    };
    for(int i=0;i<spokes;i++)for(int j=1;j<=6;j++){
        V p=point(j,i);
        strand(point(j-1,i),p);
        if((i*7+j*5)%19==0)continue;
        V q=point(j,i+1);
        V mid=(p+q)*.467f;
        strand(p,mid);strand(mid,q);
    }
    count=int(vertices.size());array=vao();
    buffer(Array,vertices.size()*sizeof(Point),vertices.data());
    attr(0,3,Float,false,28,0);attr(1,3,Float,false,28,12);attr(2,1,Float,false,28,24);
}

}

void FaunaMesh::draw(const Program& s,const FaunaDraw& d) const{
    PoseFrame f(d);
    pose(s,d);
    s.set("first",f.a*parts*2);
    s.set("second",f.b*parts*2);
    s.set("weight",f.weight);
    const int i=d.species;
    const bool fur=i==14||i==16||i==17||i==19||i==26||(i>=34&&i<=36)||i==38||i==39;
    const bool moist=i==30||i==31;
    s.set("surfaceRoughness",fur?.74f:(i==18?.52f:moist?.225f:.395f));
    glActiveTexture(Tex0+4);glBindTexture(textureBuffer,frames);
    s.set("animation",4);
    glBindVertexArray(array);
    glDrawElementsInstanced(Tri,count,UInt,nullptr,1);
}
void Renderer::initFauna(){
    if(faunaRig.id)return;
    File file("assets/fauna/fauna.bin");
    char signature[8];U hdr[3];file.read(signature,8);file.read(hdr,3);
    if(std::memcmp(signature,"HRFAUNA1",8) ||
       hdr[0]!=animalMeshes.size() || hdr[1]!=nClips || hdr[2]!=nSamples)
        throw std::runtime_error("Incompatible fauna bank. Use the matching Blender exporter.");
    glActiveTexture(Tex0+4);
    for(auto& m:animalMeshes)loadAnimal(file,m);
    if(std::fgetc(file.f)!=EOF)throw std::runtime_error("Trailing fauna data");
    glActiveTexture(Tex0);
    makeSilk(silkArray,silkVertices);
    faunaRig.load("fauna.vert","surface.frag");
    contactShade.load("fauna_contact.vert","fauna_contact.frag");
    silk.load("fauna_silk.vert","fauna_silk.frag");
    checkGl("Fauna upload");
}

void Renderer::drawFauna(const Camera& c,V right,V up,const Four& projection,V modes){
    initFauna();
    V f=c.forward;
    V planes[]={unit(f+right*projection.xyz.x),unit(f-right*projection.xyz.x),
                unit(f+up*projection.xyz.y),unit(f-up*projection.xyz.y)};
    std::array<const FaunaDraw*,speciesCount> inView{};
    size_t visible=0;
    for(const auto& d:fauna){
        if(unsigned(d.species)>=animalMeshes.size()||unsigned(d.clip)>=nClips||d.length<=0)continue;
        V relative=d.feet-c.eye;
        float radius=animalMeshes[d.species].radius*d.length;
        bool skip=false;
        for(V plane:planes)if(dot(relative,plane)<-radius)skip=true;
        if(skip||dot(relative,f)>13+radius)continue;
        if(radius*main.h*projection.xyz.y<1.24f*dot(relative,f))continue;
        inView[visible++]=&d;
        if(visible==inView.size())break;
    }
    if(!visible&&webs.empty())return;
    auto setup=[&](const Program& s){view(s,c.eye,right,up,f,projection);s.set("modes",modes);};
    U mrt[]={Color0,Color0+1};
    glBindVertexArray(empty);
    glDrawBuffers(1,mrt);
    glDisable(Test);glDepthMask(false);glEnable(Blend);glBlendFunc(SrcAlpha,OneMinus);
    // Detach before sampling, avoiding framebuffer feedback on OpenGL 3.3.
    glFramebufferTexture2D(Frame,DepthAttachment,Tex,0,0);
    setup(contactShade);
    contactShade.bind("floorDepth",main.tex[2],0);
    for(size_t j=0;j<visible;j++){
        const auto& d=*inView[j];
        if(airborne(d.species))continue;
        const auto& m=animalMeshes[d.species];
        PoseFrame frame(d);
        V feet[8];
        for(int k=0;k<8;k++)
            feet[k]=mix(m.contacts[frame.a][k],m.contacts[frame.b][k],frame.weight);
        pose(contactShade,d);
        glUniform3fv(contactShade.loc("toes[0]"),8,&feet[0].x);
        static constexpr float width[]={.15f,.21f,.115f,.102f,.096f,.26f,.27f,.145f,.24f,.15f,
                                        .19f,.2f,.2f,.2f,.2f,.2f,.224f,.215f,.153f,.187f,
                                        .137f,.234f,.082f,.135f,.237f,.151f,.224f,.225f,.087f,.064f,
                                        .119f,.143f,.2f,.2f,.2f,.2f,.2f,.2f,.166f,.246f};
        static_assert(std::size(width)==speciesCount);
        contactShade.set("width",width[d.species]);
        glDrawArrays(Tri,0,6);
    }
    glBindTexture(Tex,0);
    glFramebufferTexture2D(Frame,DepthAttachment,Tex,main.tex[2],0);
    glDrawBuffers(2,mrt);
    glEnable(Test);glDepthMask(true);glDisable(Blend);glEnable(Cull);
    setup(faunaRig);
    faunaRig.bind("grain",grain,0);
    faunaRig.set("actorScale",1.f);
    faunaRig.set("impact",impact);faunaRig.set("flare",flare);
    for(size_t j=0;j<visible;j++){
        const auto& d=*inView[j];
        const auto& m=animalMeshes[d.species];
        m.draw(faunaRig,d);
        tris+=m.count/3;
    }
    glDisable(Cull);
    glDrawBuffers(1,mrt);glDepthMask(false);glEnable(Blend);
    for(const auto& web:webs){
        setup(silk);
        silk.set("screenHeight",float(main.h));
        glBindVertexArray(silkArray);
        pose(silk,web);
        glDrawArrays(Tri,0,silkVertices);
        tris+=silkVertices/3;
    }
    glDrawBuffers(2,mrt);glDepthMask(true);glDisable(Blend);glActiveTexture(Tex0);
}

// Render the actual animated bank in a travel-independent inspection studio.
// Coordinates are normalized to the same 15..75 mm lens as the hero gallery.
void Renderer::specimen(int species,int clip,float phase,float yaw,int width,int height){
    if(unsigned(species)>=animalMeshes.size()||unsigned(clip)>=nClips)
        throw std::runtime_error("Invalid field guide selection");
    initFauna();
    if(!specimenRig.id)specimenRig.load("fauna.vert","showcase.frag");
    if(!specimenStudio.id)specimenStudio.load("fullscreen.vert","fauna_studio.frag");
    glActiveTexture(Tex0);
    int res=std::clamp(height*4/3,480,1080);
    gallery.resize(res,res,true);
    specimenShadow.resize(std::min(res,800),std::min(res,800),true);
    const auto& mesh=animalMeshes[species];
    const bool sideView=(species>=16&&species<=19)||species==22||species==28||
                        species==30||species==31||species>=38;
    const float tilt=sideView?.396f:(species==4||species==29)?.96f:.65f;
    V f=unit(V{-std::cos(yaw),std::sin(yaw),-tilt});
    V rx=unit(cross(f,Z)),uy=cross(rx,f);
    auto corners=[&](auto fn){
        for(const auto& b:mesh.bounds[clip])for(int i=0;i<8;++i)
            fn(V{i&1?b.hi.x:b.lo.x,i&2?b.hi.y:b.lo.y,i&4?b.hi.z:b.lo.z});
    };
    // Project the whole animation envelope. This includes antennae, tails and
    // extremities at full extension without pumping the lens during a gait.
    V lo{1.e8f,1.e8f,1.e8f},hi=-lo;
    corners([&](V p){
        V q{dot(p,rx),dot(p,uy),dot(p,f)};
        for(int k=0;k<3;++k){lo[k]=std::min(lo[k],q[k]);hi[k]=std::max(hi[k],q[k]);}
    });
    V extent=hi-lo,mid=(hi+lo)*.5f;
    float scale=.018f/std::max({extent.x,extent.y,extent.z,.25f});
    V centre=scale*(rx*mid.x+uy*mid.y+f*mid.z);
    V eye=centre-f*.044f;
    auto lens=[&](V e,V right,V up,V forward,float fraction){
        float focal=14;
        corners([&](V p){
            V q=p*scale-e;
            float r=std::max(std::abs(dot(q,right)),std::abs(dot(q,up)));
            focal=std::min(focal,fraction*dot(q,forward)/std::max(r,1.e-6f));
        });
        return Four{{focal,focal,1.5f},-.0375f};
    };
    Four projection=lens(eye,rx,uy,f,.922f);
    portraitFocal=projection.xyz.x;
    V keyDir=unit(rx*(-.76f)+uy*.87f-f*1.23f);
    V keyRight=unit(cross(-keyDir,Z)),keyUp=cross(keyRight,-keyDir);
    V keyEye=centre+keyDir*.044f;
    Four keyProj=lens(keyEye,keyRight,keyUp,-keyDir,.825f);
    FaunaDraw draw{species,clip,phase,scale,0,{}};
    const V accent{.41f,.824f,.874f};
    glDisable(Blend);glEnable(Test);glDepthMask(true);glEnable(Cull);
    specimenShadow.use();
    glDrawBuffers(1,&Color0);
    glClearColor(1,1,1,1);glClear(0x4100);
    auto& s=specimenRig;
    view(s,keyEye,keyRight,keyUp,-keyDir,keyProj);
    s.set("accent",accent);
    s.bind("grain",grain,0);s.bind("keyMap",0,1);
    s.set("lightPass",1);
    mesh.draw(s,draw);
    gallery.use();
    U layer=Color0+1;
    glDrawBuffers(1,&layer);
    glClearColor(0,0,0,0);glClear(0x4100);
    view(s,eye,rx,uy,f,projection);
    s.set("lightPass",0);
    s.set("keyEye",keyEye);s.mat("keyFrame",keyRight,keyUp,-keyDir);
    s.set("keyProj",keyProj);s.bind("keyMap",specimenShadow.tex[0],1);
    mesh.draw(s,draw);
    glDisable(Cull);glDisable(Test);glBindVertexArray(empty);
    glDrawBuffers(1,&Color0);
    glFramebufferTexture2D(Frame,Color0+1,Tex,0,0);
    glFramebufferTexture2D(Frame,DepthAttachment,Tex,0,0);
    auto& stage=specimenStudio;
    stage.use();
    stage.bind("paint",gallery.tex[1],0);stage.bind("depthMap",gallery.tex[2],1);
    stage.bind("keyMap",specimenShadow.tex[0],2);
    stage.set("eye",eye);stage.mat("basis",rx,uy,f);
    stage.set("focal",portraitFocal);stage.set("accent",accent);
    stage.set("centre",centre);stage.set("unitLength",scale);
    stage.set("keyEye",keyEye);stage.mat("keyFrame",keyRight,keyUp,-keyDir);
    stage.set("keyProj",keyProj);
    glDrawArrays(Tri,0,3);
    glFramebufferTexture2D(Frame,Color0+1,Tex,gallery.tex[1],0);
    glFramebufferTexture2D(Frame,DepthAttachment,Tex,gallery.tex[2],0);
    glBindFramebuffer(Frame,0);glViewport(0,0,width,height);
    glActiveTexture(Tex0);
}
