#include "fauna.hpp"

namespace {
constexpr V up{0,0,1};
constexpr float skin=.000036f,pi=3.14159265f;
constexpr int samples=12;
static_assert(Climb::segments>=samples);
V horizontal(V v){return {v.x,v.y,0};}


// The coarse graph supplies two nearby floor samples. Keep the real mesh as
// authority for slope, clearance, continuous grip and the final foot plant.
bool supported(Motion& m,V& p){
    auto floor=m.ray(p+up*.0015f,-up,.003f);
    if(floor.piece<0||floor.normal.z<.6f)return false;
    p.z=floor.point.z+skin;
    return true;
}

bool ramp(Motion& m,Climb& c,V lo,V hi){
    const float step=len(horizontal(hi-lo))/samples;
    auto follow=[&](auto&& self,V p,int depth)->bool{
        V prev=c.point[c.count],d=p-prev;
        // Refine at convex edges where a chord would cut through the slope.
        if(m.ray(prev+up*.0001f,d,len(d)).piece>=0){
            V mid=mix(prev,p,.5f);
            if(!depth||!supported(m,mid)||!self(self,mid,depth-1))return false;
            return self(self,p,depth-1);
        }
        if(c.count>=Climb::segments)return false;
        c.point[++c.count]=p;
        return true;
    };
    for(int j=1;j<=samples;j++){
        V p=mix(lo,hi,float(j)/samples);
        // The real kitchen threshold has two slopes and a flat landing.
        // Probe from the previous support, not from an ideal inclined plane.
        const float reach=step*1.35f+.00065f;
        p.z=c.point[c.count].z+reach;
        auto hit=m.ray(p,-up,2*reach);
        if(hit.piece<0||hit.normal.z<.6f)return false;
        p.z=hit.point.z+skin;
        if(!follow(follow,p,5))return false;
    }
    return len(c.point[c.count]-hi)<.0004f;
}

bool wall(Motion& m,Climb& c,V lo,V hi){
    const float run=len(horizontal(hi-lo)),rise=hi.z-lo.z;
    V face=unit(horizontal(hi-lo));
    float closest=run,farthest=0;
    // No scaling through an open area below a shelf. Each sample along
    // the riser must find a near-vertical surface within a common grip band.
    int probes=std::max(3,int(std::ceil(rise/.009f)));
    for(int j=0;j<probes;j++){
        V from=lo+up*(rise*(j+.5f)/probes);
        auto grip=m.ray(from,face,run+.0004f);
        if(grip.piece<0||dot(grip.normal,face)>-.68f)return false;
        closest=std::min(closest,grip.distance);
        farthest=std::max(farthest,grip.distance);
        if(farthest-closest>.0035f)return false;
    }
    c.count=3;c.vertical=true;
    c.point[1]=lo+face*std::max(0.f,closest-.00018f);
    c.point[2]=c.point[1]+up*rise;
    c.point[3]=hi;
    V plant=c.point[1];
    return supported(m,plant);
}

// Lower bodies follow a parabola at the same gravity as a fall in Fauna.
// Increasing launch velocity allows a higher arc over a close lip.
void launch(Climb& c,V lo,V hi,float lift){
    c.count=samples;c.hop=true;
    c.duration=std::sqrt(8*lift/5.8f);
    for(int j=1;j<=c.count;j++){
        float t=float(j)/c.count;
        c.point[j]=mix(lo,hi,t)+up*(4*lift*t*(1-t));
    }
}

bool clearPath(Motion& m,const Climb& c,int i){
    const V forward=unit(horizontal(c.point[c.count]-c.point[0]));
    V shoulder=cross(up,forward)*std::min(.009f,wildlife[i].length*.105f);
    const float height=clamp(.13f*wildlife[i].length,.001f,.017f);
    const V lift=up*height;
    for(int k=0;k<=c.count;k++){
        if(m.ray(c.point[k],up,height).piece>=0)return false;
        if(!k)continue;
        const V a=c.point[k-1],b=c.point[k],d=b-a;
        const float l=len(d);
        if(l<.00001f)continue;
        // Trace the feet and both shoulders. A wall and a ceiling must not
        // be traversed just because a neighbouring grid node is reachable.
        for(V offset:{up*.0003f,lift+shoulder,lift-shoulder}){
            if(m.ray(a+offset,d,l).piece>=0)return false;
        }
    }
    return true;
}
}

bool Fauna::beginClimb(int i,V dest){
    auto& a=actors[i];
    const float limit=climbLimit(i);
    const float range=len(horizontal(dest-a.feet));
    if(a.hp<=0||a.climb.active||!limit||range>.081f||range<.0006f)return false;
    V start=a.feet;
    if(!supported(m,start)||!supported(m,dest)||std::abs(start.z-a.feet.z)>.0003f)return false;
    const bool down=dest.z<start.z;
    const V lo=down?dest:start,hi=down?start:dest;
    const float rise=hi.z-lo.z;
    if(rise>limit+.0001f)return false;
    Climb c;
    c.point[0]=lo;
    if(!ramp(m,c,lo,hi)){
        // A flat approach to a ramp is legal if every footfall is supported.
        // Never reinterpret a gap in a flat route as a vertical climb.
        if(rise<.0005f)return false;
        if(spring(i)){
            // Raise takeoff velocity progressively when the riser is close.
            float lift=std::max(.009f,rise*.58f);
            for(;;){
                launch(c,lo,hi,lift);
                if(clearPath(m,c,i))break;
                lift*=1.35f;
                if(lift>limit)return false;
            }
        }else if(!wall(m,c,lo,hi))return false;
    }
    if(!c.hop&&!clearPath(m,c,i))return false;
    if(down)std::reverse(c.point,c.point+c.count+1);
    c.point[0]=a.feet;
    const float speed=wildlife[i].speed*.88f;
    for(int j=1;j<=c.count;j++)
        c.end[j]=c.hop?c.duration*j/c.count:
            c.end[j-1]+std::max(.0001f,len(c.point[j]-c.point[j-1])/speed);
    c.duration=c.end[c.count];c.active=true;c.revision=m.geometry.revision;
    a.climb=c;a.yaw=steady::atan2(dest.y-start.y,dest.x-start.x);
    a.hop=a.drop=a.retreat=0;
    a.clip=1;
    return true;
}

void Fauna::advanceClimb(int i,float dt){
    auto& a=actors[i];auto& c=a.climb;
    if(!c.active||dt<=0)return;
    if(c.revision!=m.geometry.revision){
        V land=c.point[c.count];
        // A removed handhold, destroyed landing or repaired obstruction
        // invalidates the traversal. Resume gravity from the current point.
        bool valid=supported(m,land)&&clearPath(m,c,i);
        if(valid&&c.vertical){
            const bool down=c.point[3].z<c.point[0].z;
            Climb probe;
            valid=wall(m,probe,c.point[down?3:0],c.point[down?0:3])&&
                  len(probe.point[1]-c.point[down?2:1])<.0004f;
        }
        if(valid&&!c.hop&&!c.vertical){
            for(int k=0;k<c.count&&valid;++k){
                V grip=c.point[k];valid=supported(m,grip);
            }
        }
        if(!valid){c={};a.drop=.001f;return;}
        c.revision=m.geometry.revision;
    }
    float next=std::min(c.duration,c.elapsed+dt);
    if(c.vertical){
        // Render one pose exactly on the lip. Skipping the apex makes the
        // straight chord between the last and next pose clip a sharp corner.
        const float lip=c.end[c.point[0].z<c.point[c.count].z?2:1];
        if(c.elapsed<lip&&next>lip)next=lip;
    }
    c.elapsed=next;
    int k=1;
    while(k<c.count&&c.elapsed>c.end[k])++k;
    float t=(c.elapsed-c.end[k-1])/(c.end[k]-c.end[k-1]);
    a.feet=mix(c.point[k-1],c.point[k],t);
    const V delta=c.point[k]-c.point[k-1];
    float pitch=steady::atan2(delta.z,len(horizontal(delta)));
    if(c.hop)pitch=clamp(pitch,-.68f,.68f);
    const float edge=std::min(c.elapsed,c.duration-c.elapsed);
    float goal=pitch*std::min(1.f,edge/.042f);
    c.tilt+=clamp(goal-c.tilt,-dt*10*pi,dt*10*pi);
    a.phase=std::fmod(a.phase+dt*(c.hop?1/c.duration:2.8f),1.f);
    if(c.elapsed>=c.duration){
        a.feet=c.point[c.count];c={};a.sense=0;a.blocked=0;
    }
}
