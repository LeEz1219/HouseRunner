#include "render.hpp"
#include <cstring>

using std::vector;

namespace {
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
}
}
void Renderer::initFauna(){
    if(faunaReady)return;
    File file("assets/fauna/fauna.bin");
    char signature[8];U hdr[3];file.read(signature,8);file.read(hdr,3);
    if(std::memcmp(signature,"HRFAUNA1",8) ||
       hdr[0]!=animalMeshes.size() || hdr[1]!=nClips || hdr[2]!=nSamples)
        throw std::runtime_error("Incompatible fauna bank. Use the matching Blender exporter.");
    for(auto& m:animalMeshes)loadAnimal(file,m);
    if(std::fgetc(file.f)!=EOF)throw std::runtime_error("Trailing fauna data");
    faunaReady=true;
}

void Renderer::specimen(int species,int clip,float phase,float yaw,int width,int height){
    if(unsigned(species)>=animalMeshes.size()||unsigned(clip)>=nClips)
        throw std::runtime_error("Invalid field guide selection");
    initFauna();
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
    view(specimenRig,eye,rx,uy,f,projection);
    specimenRig.set("unitLength",scale);
}
