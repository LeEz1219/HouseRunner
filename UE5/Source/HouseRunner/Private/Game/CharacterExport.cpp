#include "../RunnerCharacterFrame.h"
#include "game.hpp"
#include "insignia.hpp"
#include <cstring>
#include <stdexcept>

namespace Runner {
namespace {
static_assert(heroCount == FirstAnimal && FirstAnimal + speciesCount == FirstScare &&
              CharacterCount == FirstScare + Audio::ScareCount);
C3 flip(V p, float factor = 1000.f) { return {p.x*factor, -p.y*factor, p.z*factor}; }
C3 pigment(V p) { return {p.x,p.y,p.z}; }
void copyRig(CharacterPose& out, const Beast& actor, bool ornaments=false) {
    out.Index = actor.model;
    out.Origin = flip(actor.root);
    out.OrnamentStart=ornaments?int(actor.parts.size())-int(Insignia::ornamentCount(actor.model)):-1;
    out.Parts.clear();
    out.Parts.reserve(actor.parts.size());
    for (const Instance& part : actor.parts) {
        out.Parts.push_back({flip(part.center-actor.root), flip(part.ax), flip(-part.ay), flip(part.az),
                             pigment(part.color), part.coat});
    }
}

#if WITH_EDITOR
struct SkinPoint { V p,n,c; uint32_t joint; };
struct MaskPoint { V p; int8_t n[3]; uint8_t joint; uint8_t c[4]; };
struct Rows34 { Four r[3]; };
static_assert(sizeof(SkinPoint)==40 && sizeof(MaskPoint)==20 && sizeof(Rows34)==48);

void loadBank(std::vector<CharacterSource>& models, bool scares) {
    File file(scares?"assets/horror/scares.bin":"assets/fauna/fauna.bin");
    auto check=[](bool ok){ if(!ok) throw std::runtime_error("Invalid character bank"); };
    char magic[8]; U count=0, samples=0, clips=1;
    file.read(magic,8);
    file.read(&count);
    if(!scares)file.read(&clips);
    file.read(&samples);
    check(std::memcmp(magic,scares?"HRSCARE1":"HRFAUNA1",8)==0 &&
          count==(scares?30u:40u) && clips==(scares?1u:6u) && samples==(scares?41u:16u));
    for (unsigned id=0; id<count; ++id) {
        const int idx=int(id)+(scares?FirstScare:FirstAnimal);
        auto& out=models[idx];
        out.Id=idx;
        out.FramesPerClip=int(samples);
        U nv,ni,nj;
        file.read(&nv);file.read(&ni);file.read(&nj);
        check(nv>0 && nv<=1000000 && ni>0 && ni<=6000000 && ni%3==0 && nj>0 && nj<=128);
        out.Points.reserve(nv);
        const float unit=scares?10.f:wildlife[id].length*1000.f;
        if(scares){
            V hue;file.read(&hue);
            std::vector<MaskPoint> points(nv);
            file.read(points.data(),nv);
            for(const auto& p:points){
                check(p.joint<nj);
                V normal{p.n[0]/127.f,p.n[1]/127.f,p.n[2]/127.f};
                V color{p.c[0]/255.f,p.c[1]/255.f,p.c[2]/255.f};
                if(id<10)color=mix(color,hue,.12f);
                out.Points.push_back({flip(p.p,unit),flip(normal,1.f),pigment(color),int(p.joint),p.c[3]*.006f});
            }
        } else {
            std::vector<SkinPoint> points(nv);
            file.read(points.data(),nv);
            for(const auto& p:points){
                check(p.joint<nj);
                out.Points.push_back({flip(p.p,unit),flip(p.n,1.f),pigment(p.c),int(p.joint),0});
            }
        }
        out.Indices.resize(ni);file.read(out.Indices.data(),ni);
        for(auto i:out.Indices)check(i<nv);
        const unsigned keys=samples*clips*nj;
        std::vector<Rows34> transforms(keys);
        file.read(transforms.data(),keys);
        out.Keys.reserve(keys);
        for(const auto& t:transforms){
            const auto* r=t.r;
            CharacterPart joint;
            joint.Center=flip({r[0].w,r[1].w,r[2].w},unit);
            joint.X=flip({r[0].xyz.x,r[1].xyz.x,r[2].xyz.x},1);
            joint.Y=flip({r[0].xyz.y,r[1].xyz.y,r[2].xyz.y},-1);
            joint.Z=flip({r[0].xyz.z,r[1].xyz.z,r[2].xyz.z},1);
            out.Keys.push_back(joint);
        }
        // Use an expressive strike pose for the editable scare mesh and a
        // standing pose for wildlife. Avoid frames with collapsed joints.
        unsigned best=scares?14:0;
        float bestScore=-1;
        for(unsigned k=0;k<samples;k++){
            float score=1;
            for(unsigned j=0;j<nj;j++){
                const auto* r=transforms[k*nj+j].r;
                score=std::min(score,std::abs(dot(r[0].xyz,cross(r[1].xyz,r[2].xyz))));
            }
            const int preferred=scares?14:0;
            score-=.0001f*std::abs(int(k)-preferred);
            if(score>bestScore){bestScore=score;best=k;}
        }
        out.Bind.assign(out.Keys.begin()+best*nj,out.Keys.begin()+(best+1)*nj);
    }
    check(std::fgetc(file.f)==EOF);
}
#endif
}

std::string CharacterName(int id) {
    if(id<0||id>=CharacterCount)return {};
    if(id<FirstAnimal)return roster[id].name;
    if(id<FirstScare)return wildlife[id-FirstAnimal].name;
    return scareNames[id-FirstScare];
}

#if WITH_EDITOR
std::vector<CharacterSource> ReadCharacterSources(const std::string& directory) {
    HRFiles::setRoot(directory);
    Insignia::load();
    std::vector<CharacterSource> models(CharacterCount);
    for(int id=0;id<heroCount;++id) {
        Beast actor;actor.model=id;
        actor.update(Pose{{0,0,.00345f},{0,1,0},{0,0,1},0,0,0,true},0);
        Insignia::apply(actor,-1,-1);
        CharacterPose rig;
        copyRig(rig,actor);
        models[id].Id=id;
        models[id].Bind=std::move(rig.Parts);
    }
    loadBank(models,false);
    loadBank(models,true);
    return models;
}
#endif

void CaptureCharacterFrame(CharacterFrame& out, const Game& g) {
    out.Eye=flip(g.m.camera.eye);
    out.Hero.Index=out.Studio.Index=-1;
    out.Wildlife.clear();
    const bool portrait=g.page==Title || g.page==SurvivalSetup || g.page==Cast;
    const bool specimen=g.page==Guide || (g.page==GameOver && g.fauna.slayer>=0);
    const bool guideScare=g.page==ScareGuide && g.scareGuide.age>=0;
    out.ScareVisible=guideScare || (g.page==Play && g.run.scares.id>=0);
    out.ScarePhase=0;
    if(!g.front && g.page!=Guide && g.page!=ScareGuide && g.page!=Cast){
        if(g.m.camera.show)copyRig(out.Hero,g.beast,g.traitLeft>0);
        if(g.fauna.enabled)for(const auto& d:g.r.fauna) {
            auto& p=out.Wildlife.emplace_back();
            p.Index=FirstAnimal+d.species;
            p.Phase=d.phase;p.Clip=d.clip;p.Yaw=-d.yaw;p.Tilt=d.tilt;
            p.Origin=flip(d.feet);
        }
    }
    out.Studio.Origin={};
    out.Studio.Scale=1;
    out.Studio.Yaw=out.Studio.Tilt=0;
    if(out.ScareVisible){
        out.Studio.Index=FirstScare+(guideScare?g.scareGuide.entry:g.run.scares.id);
        out.ScarePhase=out.Studio.Phase=guideScare?g.scareGuide.age/1.45f:g.run.scares.phase();
        out.Studio.Clip=0;
        out.StudioEye={0,31.3f,0};out.StudioForward={0,-1,0};out.StudioUp={0,0,1};
        out.Focal=1.87f;
    } else if(portrait||specimen){
        const auto& params=(portrait?g.r.portraitRig:g.r.specimenRig).data.params;
        auto unpack=[&](int i,float s){return flip({params[i][0],params[i][1],params[i][2]},s);};
        const int basis=Program::slot("basis");
        out.StudioEye=unpack(Program::slot("eye"),1000);
        out.StudioForward=unpack(basis+2,1);out.StudioUp=unpack(basis+1,1);
        out.Focal=g.r.portraitFocal;
        if(portrait)copyRig(out.Studio,g.preview,g.previewTrait>0);
        else {
            int index=g.page==Guide?g.guide.specimen:g.fauna.slayer;
            out.Studio.Index=FirstAnimal+index;
            out.Studio.Clip=g.page==Guide?g.guide.clip:4;
            constexpr float periods[]={2.1f,1.09f,1.22f,.70f,1.10f,1.05f};
            out.Studio.Phase=g.page==Guide?std::fmod(g.previewAge/periods[g.guide.clip],1.f):.45f;
            out.Studio.Scale=params[Program::slot("unitLength")][0]/wildlife[index].length;
        }
    }
}
}
