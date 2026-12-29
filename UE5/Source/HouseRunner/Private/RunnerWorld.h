#pragma once
#include <array>
#include <vector>
#include <cstdint>
#include "RunnerCharacterFrame.h"
#include "RunnerBed.h"

namespace Runner
{
using Vec=std::array<float,3>;
struct FractureImpulse
{
    Vec velocity,spin;
    float speed;
};
struct ICollision
{
    virtual void InstallBedClosures(const std::vector<BedSection>& sections)=0;
    virtual bool Ray(const float* origin,const float* unitDir,float maxDistance,int& piece,float* hit,float* normal,float& distance)=0;
    virtual bool Move(const float* oldCenter,const float* desired,float radius,float* resolved)=0;
    // Fraction of a native sphere sweep clear of visible world geometry.
    // A zero-length path tests the fit of the sphere at that point.
    virtual float Clearance(const Vec& from,const Vec& to,float radius)=0;
    virtual bool Fracture(int piece,const Vec& impact,float radius,const FractureImpulse* impulses,int count)=0;
    virtual bool Fragment(const Vec& center,const Vec& half,const Vec& color,
                          const Vec& velocity,const Vec& spin,float spinSpeed)=0;
    virtual void SetGone(int piece,bool gone)=0;
    virtual void ResetFragments()=0;
    virtual ~ICollision()=default;
};
extern thread_local ICollision* Collision;
struct EffectPart
{
    Vec center,ax,ay,az,color;
    float coat;
};
struct SilkWeb
{
    Vec origin;
    float length;
};
struct WorldFrame
{
    // Game coordinates, metres. Map to UE as (x,-y,z)*1000.
    Vec eye{},forward{},right{},up{},center{},facing{},bodyUp{},impact{};
    float radius=.00345f,scale=1,impactRadius=0,daylightBlend=-1,exposure=0;
    int mode=0,quality=1,impactCount=0,serial=0,hero=0,location=1;
    bool visible=true,playing=false,flying=false,hovering=false,grip=false,grounded=false;
    bool lens=true,phasing=false,greenNVG=false,front=true,showHero=true,repair=false;
    uint64_t revision=0;
    std::vector<uint8_t> gone;
    std::vector<EffectPart> effects;
    std::vector<SilkWeb> webs;
    CharacterFrame characters;
};
}
