#include "damage.hpp"
#include "../RunnerWorld.h"
#include "roster.hpp"
#include "motion.hpp"
#include "fauna.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr V Z{0,0,1};
constexpr int MaxBodies=84, MaxBurst=28, MaxSparks=216;
// A single click can create a fan, a burst or a train of delayed shockwaves.
// Keep enough slots for simultaneous primary and secondary casts at 10 Hz / 1 Hz.
constexpr int MaxPending=128, MaxEffects=144;
constexpr float PulseDuration=.16f, LinkDelay=.068f;

float distSq(V p,V lo,V hi){
    V d{p.x-clamp(p.x,lo.x,hi.x),p.y-clamp(p.y,lo.y,hi.y),p.z-clamp(p.z,lo.z,hi.z)};
    return dot(d,d);
}
float span(V v){return std::max({v.x,v.y,v.z});}
// A tray or shelf may share a mesh with a high sidewall. Only its actual
// horizontal surface under the object's centre can bear that object.
bool floorContact(const Room& room,int piece,V base){
    const auto& p=room.pieces[piece];
    constexpr float tolerance=.003f;
    if(base.x<p.lo.x||base.y<p.lo.y||base.x>p.hi.x||base.y>p.hi.y||
       base.z<p.lo.z-tolerance||base.z>p.hi.z+tolerance)return false;
    for(int i=p.first;i<p.first+p.count;i+=3){
        V a=room.pos[room.idx[i]];
        V ab=room.pos[room.idx[i+1]]-a,ac=room.pos[room.idx[i+2]]-a;
        V n=cross(ab,ac);
        if(n.z<=1.e-12f||n.z<.8f*len(n))continue;
        V q=base-a;
        float u=cross(q,ac).z/n.z,v=cross(ab,q).z/n.z;
        if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
        if(std::abs(q.z-u*ab.z-v*ac.z)<tolerance)return true;
    }
    return false;
}
template<class T> void trim(std::vector<T>& list,int cap){
    if(int(list.size())>cap)list.erase(list.begin(),list.end()-cap);
}
// Render a short luminous streak as one box with its long axis along AB.
void streak(std::vector<Instance>& out,V a,V b,float w,V rgb,float coat){
    V d=(b-a)*.5f;
    if(dot(d,d)<1e-15f || w<1.e-6f)return;
    V n=unit(d), x=unit(cross(std::abs(n.z)<.95f?Z:V{1,0,0},n));
    out.push_back({(a+b)*.5f,x*w,cross(n,x)*w,d,rgb,coat});
}
}

Damage::Damage(Room& r):room(r){
    bodies.reserve(MaxBodies+MaxBurst);
    particles.reserve(MaxSparks+80);
    parts.reserve(MaxBodies+MaxSparks+576);
    pending.reserve(MaxPending);fx.reserve(MaxEffects);
    indexRoom();
}
float Damage::random(){
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return float(seed>>8)*(1.f/16777216.f);
}
V Damage::direction(){
    float a=6.2831853f*random(), z=random()*2.f-1.f, r=std::sqrt(1.f-z*z);
    return {r*steady::cos(a),r*steady::sin(a),z};
}

void Damage::indexRoom(){
    integrity.resize(room.pieces.size());
    std::vector<int> tops;
    for(int i=0;i<int(room.pieces.size());++i){
        auto& p=room.pieces[i];
        if(p.retired() || (p.flags&1))continue;
        tops.push_back(i);
        if(p.group>=int(groups.size()))groups.resize(p.group+1);
        auto& g=groups[p.group];
        g.pieces.push_back(i);
        g.whole|=bool(p.flags&2);
        for(int k=0;k<3;k++){
            g.lo[k]=std::min(g.lo[k],p.lo[k]);
            g.hi[k]=std::max(g.hi[k],p.hi[k]);
        }
        ++g.left;
    }
    auto top=[this](int i){return room.pieces[i].hi.z;};
    std::sort(tops.begin(),tops.end(),[&](int a,int b){return top(a)!=top(b)?top(a)<top(b):a<b;});
    for(int id=0;id<int(groups.size());++id){
        auto& g=groups[id];
        if(!g.left)continue;
        baseOrder.push_back(id);
        V size=g.hi-g.lo;
        // Keep a compact prop in a single pool even when the artist split it
        // into separate mesh fragments. Fix the threshold at the original
        // default shockwave's whole-object cutoff for every weapon and scale.
        g.whole|=span(size)<.21f*1.32f;
        // The four stemware racks are mounted overhead. The glasses hang
        // from them and can never act as supports for their own racks.
        if(id>=689&&id<=696)continue;
        // A pen, fork or nested bowl rests on an internal ledge below
        // the lip of the container. Its outside top is not the support
        // plane. Keep one explicit contact per authored nested assembly.
        int container=-1;
        if((id>=79&&id<=168&&(id-79)%3)||(id>=169&&id<=192&&(id-169)%2)||
           (id>=223&&id<=228&&(id-223)%3)||(id>=229&&id<=244&&(id-229)%2))container=id-1;
        if(id==1082||id==1083||id==1087||id==1088)container=id-1;
        if(id==1086)container=1083;
        if(id>=997&&id<=1005)container=996;
        if((id>=1059&&id<=1063)||(id>=1065&&id<=1066))container=id-1;
        if((id>=824&&id<=826)||(id>=1067&&id<=1071))container=1066;
        if(container>=0&&container<int(groups.size())&&!groups[container].pieces.empty()
            &&groups[container].lo.z<g.lo.z){
            g.supports=groups[container].pieces;
            continue;
        }
        int shelf=-1,endShelf=-1;
        if((id>=193&&id<=222)||(id>=283&&id<=306)){shelf=311;endShelf=316;}
        if(id>=229&&id<=247)shelf=endShelf=355;
        if(id>=248&&id<=251)shelf=endShelf=365;
        if((id>=324&&id<=331)||(id>=956&&id<=958))shelf=endShelf=321;
        if(id>=473&&id<=536){shelf=469;endShelf=472;}
        if(id>=540&&id<=587){shelf=537;endShelf=539;}
        if(shelf>=0&&endShelf<int(groups.size())){
            V base=(g.lo+g.hi)*.5f;
            base.z=g.lo.z;
            for(int s=shelf;s<=endShelf;++s){
                if(groups[s].lo.z>=base.z-.00025f)continue;
                for(int i:groups[s].pieces)if(floorContact(room,i,base))g.supports.push_back(i);
            }
            if(!g.supports.empty())continue;
        }
        // The cabinet's suspended caps attach to its upper sections.
        // The pantry shelf is itself mounted.
        if(id>=356&&id<=359&&room.pieces.size()==4838){
            g.supports.push_back(id<358?1773:1777);
            continue;
        }
        if(id==1039)continue;
        float z=g.lo.z;
        // The two floor elevations and mounted structural elements do not fall.
        if(z<.041f || span(size)>1.65f)continue;
        auto first=std::lower_bound(tops.begin(),tops.end(),z-.018f,
                                     [&](int i,float h){return top(i)<h;});
        for(auto it=first;it!=tops.end() && top(*it)<=z+.013f;++it){
            auto& p=room.pieces[*it];
            // These four bottles rest on the sink lip. The nearby
            // backsplash would let them hover after the sink broke.
            if(id>=797&&id<=800&&p.group!=646)continue;
            if(groups[p.group].lo.z>=z-.00025f)continue;
            float x=std::min(g.hi.x,p.hi.x)-std::max(g.lo.x,p.lo.x);
            float y=std::min(g.hi.y,p.hi.y)-std::max(g.lo.y,p.lo.y);
            if(x>0 && y>0 && x*y>=size.x*size.y*.10f)g.supports.push_back(*it);
        }
    }
    // A contact always refers to a piece from a strictly lower assembly.
    // Height order therefore propagates arbitrary stacks in a single pass.
    std::sort(baseOrder.begin(),baseOrder.end(),
              [&](int a,int b){
                  const float za=groups[a].lo.z,zb=groups[b].lo.z;
                  return za!=zb?za<zb:a<b;
              });
}

int Damage::durability(int piece)const{
    if(piece<0||piece>=int(room.pieces.size()))return -1;
    const Piece& p=room.pieces[piece];
    if(p.retired() || (p.flags&1))return -1;
    if(p.gone)return 0;
    const auto& g=groups[p.group];
    return integrity[g.whole?g.pieces.front():piece].hp;
}

void Damage::fracture(float radius,int directPiece,uint64_t volley,int power){
    const int direct=directPiece>=0?room.pieces[directPiece].group:-1;
    int reported=-1,remaining=structureHP;
    float distance=radius*radius+1;
    std::vector<std::pair<float,int>> lost;
    auto drop=[&](int i){
        Piece& p=room.pieces[i];
        if(p.gone || (p.flags&1))return;
        p.gone=true;++room.revision;
        if(Runner::Collision)Runner::Collision->SetGone(i,true);
        ++removed;
        if(!--groups[p.group].left)++broken;
        V d=p.hi-p.lo;
        float area=d.x*d.y+d.x*d.z+d.y*d.z;
        lost.emplace_back(-area/(radius*radius+distSq(point,p.lo,p.hi)),i);
    };
    for(int id:baseOrder){
        auto& g=groups[id];
        if(!g.left)continue;
        if(!g.supports.empty() && std::all_of(g.supports.begin(),g.supports.end(),
                         [&](int i){return room.pieces[i].gone;})){
            for(int i:g.pieces)drop(i);
            continue;
        }
        float reach=radius*((id==direct || !beam)?1.f:.79f);
        if(distSq(point,g.lo,g.hi)>reach*reach)continue;
        int old=g.left;
        for(int i:g.pieces){
            auto& p=room.pieces[i];
            if(p.gone)continue;
            const float d=distSq(point,p.lo,p.hi);
            if(d>reach*reach)continue;
            auto& unit=integrity[g.whole?g.pieces.front():i];
            if(volley){
                auto& seen=unit.casts;
                if(std::find(seen.begin(),seen.end(),volley)!=seen.end())continue;
                seen.push_back(volley);
            }
            unit.hp=std::max(0,unit.hp-power);
            // A breach takes precedence over a scratch. Break ties in favor
            // of the actual reticle target, then nearest affected section.
            const float score=i==directPiece?-1.f:d;
            if(unit.hp<remaining||(unit.hp==remaining&&score<distance)){
                reported=i;remaining=unit.hp;distance=score;
            }
            if(!unit.hp)drop(i);
            if(g.whole)break;
        }
        // Whole props shatter together. A larger assembly sheds individual
        // sections until the small remnant can no longer hold itself up.
        if(g.left && g.left<old && (g.whole || g.left*100<int(g.pieces.size())*28)){
            for(int i:g.pieces)drop(i);
        }
    }
    // Resolve hanging glassware after the normal floor-to-ceiling pass.
    for(int rack=689;rack<=695 && rack+1<int(groups.size());rack+=2){
        if(groups[rack].left||groups[rack].pieces.empty())continue;
        for(int i:groups[rack+1].pieces)drop(i);
    }
    if(reported>=0&&(!volley||structureVolley!=volley||remaining<structure.hp)){
        structure={reported,remaining,1.2f};
        structureVolley=volley;
        // A short amber ripple at the actual surface marks a weakened
        // section. The first strike leaves both collision and rendering intact.
        if(remaining>0&&remaining<=structureHP/2&&motion){
            const Piece& p=room.pieces[reported];
            V spot=point,axis=normal;
            if(reported!=directPiece){
                V near=point;
                for(int k=0;k<3;++k)near[k]=clamp(point[k],p.lo[k],p.hi[k]);
                V dir=near-point;
                if(len(dir)>.00001f){
                    Hit surface=motion->ray(point,dir,len(dir)+.003f);
                    if(surface.piece==reported){spot=surface.point;axis=unit(surface.normal,Z);}
                    else axis={};
                }else axis={};
            }
            if(len(axis)>.5f)fx.push_back({Wave,spot+axis*.0003f,{},axis,{1.f,.48f,.08f},
                                          clamp(.27f*span(p.hi-p.lo),.003f,.034f),0,.36f});
        }
    }
    if(lost.empty())return;
    ++serial;
    // Wake resting chips over a newly opened hole. No debris enters the
    // movement hierarchy, so the player and camera can always pass through.
    for(auto& b:bodies){
        b.bounces=0;
        b.probe=0;
    }
    int n=std::min(int(lost.size()),MaxBurst);
    std::partial_sort(lost.begin(),lost.begin()+n,lost.end());
    // Preserve the original impulse sequence and budget. Batch the requests
    // for each removed piece so a live UE scene can partition its surface once.
    const int count=std::min(MaxBurst,std::max(n,12));
    Body seeds[MaxBurst]{};
    auto vec=[](V value){return Runner::Vec{value.x,value.y,value.z};};
    for(int k=0;k<count;k++){
        const auto& p=room.pieces[lost[k%n].second];
        V c=(p.lo+p.hi)*.5f, half=(p.hi-p.lo)*.5f;
        if(span(half)<.0005f)continue;
        V center=c;
        for(int axis=0;axis<3;axis++){
            float extent=half[axis];
            half[axis]=clamp(extent*(.28f+.4f*random()),.0004f,.038f);
            center[axis]+=(extent-half[axis])*(2.f*random()-1.f);
        }
        V delta=center-point;
        float impulse=std::min(1.f,radius/std::max(.001f,len(delta)));
        // Each term draws from the shared stream, so add them one at a time.
        V v=Z*(.24f+.52f*random());
        v=v+direction()*.26f;
        v=v+unit(delta,normal)*(.34f+random()*.58f);
        Body b{center,half,p.color*(.68f+.32f*random()),v*impulse,direction()};
        b.speed=2.f+random()*10.f;
        if(Runner::Collision)seeds[k]=b;
        else bodies.push_back(b);
    }
    if(Runner::Collision)for(int i=0;i<n;++i){
        Runner::FractureImpulse impulses[MaxBurst];
        int total=0;
        for(int j=i;j<count;j+=n){
            const auto& b=seeds[j];
            if(b.speed>0)impulses[total++]={vec(b.v),vec(b.spin),b.speed};
        }
        if(!total||Runner::Collision->Fracture(lost[i].second,vec(point),radius,impulses,total))continue;
        // Missing or invalid external data still has the editable convex
        // fragment set. Only the portable integrator owns headless debris.
        for(int j=i;j<count;j+=n){
            const auto& b=seeds[j];
            if(b.speed>0&&!Runner::Collision->Fragment(vec(b.p),vec(b.half),vec(b.color),
                                                       vec(b.v),vec(b.spin),b.speed))bodies.push_back(b);
        }
    }
    trim(bodies,MaxBodies);
}

void Damage::spray(float radius,V tint,V energy,int count){
    float power=clamp(radius/.115f,.65f,1.85f);
    for(int k=0;k<count;++k){
        bool chip=k*8>=count*5;
        V ray=unit(normal+direction(),normal);
        V v=ray*((.13f+.91f*random())*power)+Z*.14f;
        V color=chip?tint:(k%3?energy:mix(energy,{1,.85f,.68f},.7f));
        float width=power*(.00018f+.00043f*random());
        particles.push_back({point+normal*.0009f,v,color,0,
                             .14f+.38f*random(),width,chip?.005f:.027f,chip?.55f:3.6f});
    }
    trim(particles,MaxSparks);
}

Hit Damage::targetRay(V origin,V direction,float range){
    return fauna?fauna->trace(origin,direction,range):motion->ray(origin,direction,range);
}
void Damage::fire(Hit hit,float radius,bool stomp){
    radius=clamp(radius,.001f,3.f);
    bool target=hit.piece>=0 && hit.piece<int(room.pieces.size());
    contact=stomp || target || hit.foe>=0;
    beam=!stomp;
    flashAge=0; flashRadius=radius;
    point=hit.point;
    source=muzzle;
    normal=unit(hit.normal,Z);
    if(contact){
        ++impactCount;impactPoint=point;impactRadius=radius;
        if(fauna)fauna->blast(point+normal*.0002f,radius,hit.foe);
        // The explicit developer blast remains a single-shot demolition tool.
        if(target||stomp)fracture(radius,stomp?-1:hit.piece,0,structureHP);
        spray(radius,target?room.pieces[hit.piece].color:V{.62f,.47f,.34f});
    }
    drawParts();
}

void Damage::landing(Body& b){
    // Only query slabs reachable before the next probe. Long rays through
    // several shelves would build unnecessary acceleration trees on impact.
    b.probe=.035f+.032f*random();
    float horizon=b.probe+.017f;
    float range=len(b.half)+.002f+std::max(0.f,2.9f*horizon-b.v.z)*horizon;
    b.floor=b.p.x>3.63f?.03956f:0.f;
    if(motion && b.v.z<5.8f*horizon){
        Hit h=motion->ray(b.p+Z*.0007f,-Z,range);
        if(h.piece>=0)b.floor=h.point.z;
    }
}
void Damage::step(float dt){
    structure.time=std::max(0.f,structure.time-dt);
    if(bodies.empty() && particles.empty() && flashAge>=PulseDuration && pending.empty() && fx.empty())return;
    simulateAttacks(dt);
    flashAge+=dt;
    for(auto& b:bodies){
        b.age+=dt;
        if(b.bounces>=3)continue;
        b.probe-=dt;
        if(b.probe<=0)landing(b);
        b.v.z-=5.8f*dt;
        b.p+=b.v*dt;
        b.angle+=b.speed*dt;
        // Project the spinning box onto vertical to get its lowest corner.
        V z=rotate(Z,b.spin,-b.angle);
        float low=b.floor+std::abs(z.x)*b.half.x+std::abs(z.y)*b.half.y+std::abs(z.z)*b.half.z;
        if(b.p.z<=low && b.v.z<0){
            b.p.z=low;
            b.v*=.72f;
            b.v.z*=-.38f;
            b.speed*=.48f;
            b.probe=0;
            ++b.bounces;
        }
        float maxY=b.p.x>3.62f?2.69f:1.916f;
        for(int k=0;k<2;++k){
            float x=clamp(b.p[k],k? -1.385f:-1.34f,k?maxY:6.068f);
            if(x!=b.p[k]){b.p[k]=x; b.v[k]*=-.48f;}
        }
    }
    bodies.erase(std::remove_if(bodies.begin(),bodies.end(),
                [](const Body& b){return b.age>=12.f;}),bodies.end());
    for(auto& s:particles)s.age+=dt;
    particles.erase(std::remove_if(particles.begin(),particles.end(),
                    [](const Particle& s){return s.age>=s.duration;}),particles.end());
    drawParts();
}

void Damage::drawParts(){
    parts.clear();
    for(const auto& b:bodies){
        float scale=clamp((12.f-b.age)*2.f,0.f,1.f);
        V x=rotate({1,0,0},b.spin,b.angle), y=rotate({0,1,0},b.spin,b.angle);
        parts.push_back({b.p,x*(b.half.x*scale),y*(b.half.y*scale),
                         cross(x,y)*(b.half.z*scale),b.color,.55f});
    }
    for(const auto& s:particles){
        float t=s.age+.006f;
        V end=s.origin+s.v*t-Z*(1.86f*t*t);
        V v=s.v-Z*(3.72f*t);
        streak(parts,end-v*std::min(s.trail,t),end,s.width*(1-s.age/s.duration),s.color,s.coat);
    }
    drawAttacks();
    if(flashAge>=PulseDuration)return;
    float fade=1-flashAge/PulseDuration;
    if(beam)streak(parts,source,point,fade*(.00044f+.003f*flashRadius),{.27f,1,.96f},6.f);
    if(contact){
        V a=unit(cross(std::abs(normal.z)<.95f?Z:V{1,0,0},normal)), b=cross(normal,a);
        V c=point+normal*.0008f;
        float r=flashRadius*(1-.96f*fade*fade);
        V prev=c+a*r;
        for(int i=1;i<=40;i++){
            float angle=6.2831853f*float(i)/40.f;
            V next=c+(a*steady::cos(angle)+b*steady::sin(angle))*r;
            streak(parts,prev,next,.0012f*fade,{.14f,.89f,.81f},1.2f+2.5f*fade);
            prev=next;
        }
    }
}

void Damage::repair(){
    if(Runner::Collision){
        Runner::Collision->ResetFragments();
        for(size_t i=0;i<room.pieces.size();++i)
            if(room.pieces[i].gone)Runner::Collision->SetGone(int(i),false);
    }
    for(auto& g:groups)g.left=int(g.pieces.size());
    for(auto& unit:integrity){unit.hp=structureHP;unit.casts.clear();}
    structure={};structureVolley=0;
    if(removed)++room.revision;
    for(auto& p:room.pieces)p.gone=false;
    seed=4179;
    bodies.clear(); particles.clear(); parts.clear();
    empowered=false;
    pending.clear();fx.clear();impactPoint={};impactRadius=0;
    broken=removed=0;
    ++serial;
    flashAge=1;
    contact=beam=false;
}

// A cast owns its emitter, camera basis, charge and damage budget. A scripted
// cut, volley, bounce or burst can leave several independently timed contacts.
// The owner stores each contact by value, so no frame references survive.
struct Damage::Cast {
    Damage& d;
    int hero;
    const Camera& c;
    V center,up,fwd,side,tint,gun;
    float charge,scale;
    uint64_t volley;
    int damage;
    static constexpr float turn=6.28318531f;

    Cast(Damage& owner,int model,const Camera& cam,const Pose& p,float size,
         float radius,uint64_t id,int power)
        :d(owner),hero(model),c(cam),center(p.center),up(p.up),
         fwd(unit(c.forward-up*dot(c.forward,up),p.facing)),side(cross(fwd,up)),
         tint(roster[model].accent),gun(center+up*(radius+.001f*size)+fwd*(.0045f*size)),
         charge(clamp(p.charge,0,1)),scale(std::sqrt(size)),volley(id),damage(power){
        // Pressed against a wall, the muzzle would stick out behind it.
        const V reach=gun+fwd*(.0005f*size)-center;
        const Hit wall=d.motion->ray(center,reach,len(reach));
        if(wall.piece>=0)gun=wall.point+wall.normal*.0002f;
    }

    V radial(float fraction)const{return rotate(fwd,up,turn*fraction);}
    V ground(float ahead,float across=0,float lift=0)const{
        return center+(fwd*ahead+side*across+up*lift)*scale;
    }
    static bool contact(Hit h){return h.piece>=0||h.foe>=0;}
    void fx(Shape shape,V a,V b,float r,float life,float delay=0,float white=0){
        d.fx.push_back({shape,a,b,up,mix(tint,{1,1,1},white),r,-delay,life});
    }
    void seal(Shape shape,V pos,V axis,float r,float delay=0,float life=.26f){
        d.fx.push_back({shape,pos+axis*.00065f,{},axis,tint,r,-delay,life});
    }
    void apply(Hit h,float r,float time,bool area=false){
        if(!area&&!contact(h))return;
        Strike strike{h,tint,time,r,area};
        strike.volley=volley;strike.damage=damage;
        if(time<=0)d.strike(strike);
        else d.pending.push_back(strike);
    }
    // A generated patch cannot originate on the far side of a solid slab.
    // Trace from its parent anchor before scheduling the delayed impact.
    void patch(V from,V dest,float r,float delay){
        V delta=dest-from;
        float distance=len(delta);
        Hit h=distance>.0003f?d.motion->ray(from,delta,distance):Hit{-1,dest,up,0};
        if(h.piece<0)h.normal=up;
        apply(h,r,delay,true);
    }
    void zone(V pos,float r,float time){patch(center,pos,r*scale,time);}
    Hit ray(float x,float y,float range){
        return d.targetRay(c.eye,c.forward+c.right*x+c.up*y,range);
    }
    void bolt(V origin,Hit h,Shape shape,float width,float r,float start,float travel){
        fx(shape,origin,h.point,width,std::max(.115f,travel),start);
        apply(h,r,start+travel);
    }
    void release(bool secondary){if(secondary)alternate();else primary();}
    void primary(){
        const float q=charge;
        const float range=hero==13?.29f+.15f*q:hero==29?.52f+.35f*q:
                          hero==30?.31f+.26f*q:hero==31?.42f+.27f*q:10.f;
        const Hit h=ray(0,0,range);
        const V dest=h.point,n=unit(h.normal,-c.forward);
        const V tangent=unit(cross(n,std::abs(n.z)<.95f?Z:V{1,0,0}));
        const V anchor=dest+n*.0005f;
        auto spread=[&](float t){return rotate(tangent,n,t*turn);};
        auto splash=[&](V pos,float r,float time){if(contact(h))patch(anchor,pos,r,time);};
        const float travel=clamp(h.distance*.22f,.085f,.4f);
        switch(hero){
        case 7: // Axle: spinning hub, then a ring of spokes.
            bolt(gun,h,Comet,.0031f,.053f+.065f*q,0,travel);
            if(contact(h))for(int i=0;i<8;i++){
                V end=anchor+spread(i/8.f)*(.062f+.081f*q);
                fx(Volley,anchor,end,.0012f,.13f,travel);
                splash(end,.036f+.028f*q,travel+.07f);
            }
            break;
        case 10: // Flux: parallel magnetic rails close around the dart.
            for(int i:{-1,1}){
                V offset=c.right*.0032f*i;
                fx(Ray,gun+offset,dest+offset,.00039f,.17f);
            }
            bolt(gun,h,Shard,.0022f,.034f+.1f*q,0,0);
            if(contact(h))seal(Hex,anchor,n,.031f+.067f*q);
            break;
        case 11: // Suture: a short vertical incision cut from top to bottom.
            for(int j=0;j<7;j++){
                Hit sample=ray(0,(3-j)*(.041f+.019f*q),2.2f);
                float t=j*.018f;
                fx(Ray,gun,sample.point,.00043f,.09f,t);
                apply(sample,.024f+.037f*q,t);
            }
            break;
        case 12: // Ashplume: ember and drifting feathers.
            bolt(gun,h,Glob,.003f,.051f+.08f*q,0,travel);
            if(contact(h))for(int i=0;i<5;i++){
                V tip=anchor+spread(.2f*i)*(.084f+.062f*q);
                fx(Wisp,anchor,tip,.0017f,.23f,travel+.037f*i);
                splash(tip,.043f+.026f*q,travel+.23f+.037f*i);
            }
            break;
        case 13: // Trice: three jaw pairs clamp down in rapid succession.
            for(int i=0;i<3;i++){
                float yaw=i==0?0:i==1?-.14f:.14f;
                Hit bite=ray(yaw,0,range);
                V head=gun+side*(.034f*yaw);
                for(float s:{-1.f,1.f})
                    fx(Shard,head+up*(.009f*s),bite.point,.0035f,.142f,i*.052f,s>0?.38f:0);
                apply(bite,.041f+.032f*q,.06f+.052f*i);
            }
            break;
        case 14: // Zephyr: five-pointed impact star.
            bolt(gun,h,Shard,.0033f,.06f+.066f*q,0,.045f);
            if(contact(h))for(int j=0;j<5;j++){
                float len=.08f+.09f*q;
                V tip=anchor+spread(.2f*j)*len;
                fx(Ray,tip,anchor+spread(.2f*(j+2))*len,.00092f,.25f,.045f);
                splash(tip,.031f+.045f*q,.111f);
            }
            break;
        case 15: // Bastion: high arc, slow flight, heavy radial blast.
            bolt(gun,h,Glob,.0064f+.002f*q,.131f+.14f*q,0,travel+.14f);
            if(contact(h)){
                seal(Pulse,anchor,n,.153f+.14f*q,travel+.14f);
                seal(Wave,anchor,n,.12f+.135f*q,travel+.193f);
            }
            break;
        case 16: // Skimmer: short torpedo trail that widens toward the wake.
            bolt(gun,h,Wake,.019f,.083f+.077f*q,0,travel);
            for(float s:{-1.f,1.f}){
                V tip=dest-c.forward*std::min(.081f,h.distance*.32f)+c.right*(s*(.047f+.057f*q));
                fx(Comet,gun,tip,.0021f,travel);
                if(contact(h))patch(gun,tip,.046f+.04f*q,travel*.93f);
            }
            break;
        case 17: // Osprey: sample a new ray per burst from two hardpoints.
            for(int j=0;j<4+int(q*4);j++){
                int sign=(j&1)?-1:1;
                V volleyMuzzle=gun+c.right*(sign*.0073f);
                V direction=c.forward+c.right*(.018f*j*sign)+c.up*((j%3)*.008f);
                Strike s{h,tint,j*.041f,.023f+.041f*q,false,c.eye,direction,volleyMuzzle,Volley,3.25f,volley,damage};
                if(j)d.pending.push_back(s);else d.strike(s);
            }
            break;
        case 18: // Orryx: ink expands in four asymmetrical lobes.
            bolt(gun,h,Wisp,.0042f,.065f+.057f*q,0,travel);
            if(contact(h))for(int j=0;j<4;j++){
                V where=anchor+spread(.27f*j)*((j+1)*.019f);
                float at=travel+.12f*j,r=(.035f+.022f*j)*(1+.61f*q);
                seal(Bloom,where,n,r,at,.38f);
                splash(where,r,at+.093f);
            }
            break;
        case 19: // Helix: retest each pass as the auger opens a bore.
            for(int i=0;i<3;i++){
                Strike s{h,tint,i*.145f,.039f+.017f*i+.051f*q,false,c.eye,c.forward,gun,Coil,10,volley,damage};
                if(i)d.pending.push_back(s);else d.strike(s);
            }
            fx(Comet,gun,dest,.003f,.28f);
            break;
        case 20: // Argus: three emitters scan outward from a focal point.
            for(int i=0;i<3;i++){
                V p=gun+rotate(c.right,c.forward,turn*i/3)*.0065f;
                fx(Ray,p,dest,.00076f,.21f,.027f*i,i==0?.65f:0);
                if(contact(h)){
                    V end=anchor+spread(i/3.f)*(.075f+.081f*q);
                    fx(Arc,anchor,end,.00075f,.14f,.11f);
                    splash(end,.047f+.033f*q,.17f);
                }
            }
            apply(h,.064f+.075f*q,.054f);
            break;
        case 21: // Spindle: open a comb of horizontal spines.
            for(int j=0;j<5+int(q*4);j++){
                float offset=((j+1)/2)*(j%2?-.064f:.064f);
                bolt(gun,ray(offset,0,1.42f),Shard,.00132f,.024f+.029f*q,.024f*j,.083f);
            }
            break;
        case 22: // Auralis: the tail burns back along the flight path.
            bolt(gun,h,Comet,.0045f,.067f+.07f*q,0,travel);
            if(contact(h))for(int k=1;k<5;k++){
                V p=mix(dest,gun,std::min(.85f,k*.061f/std::max(h.distance,.001f)));
                seal(Wave,p,c.forward,.026f+.027f*q,travel+.036f*k,.18f);
                splash(p,.035f+.032f*q,travel+.036f*k);
            }
            break;
        case 23: // Prism: three shards leave at 120 degrees.
            bolt(gun,h,Ray,.0011f,.059f+.078f*q,0,0);
            if(contact(h))for(int j=0;j<3;j++){
                V dir=unit(spread(j/3.f)+n*.25f);
                Hit split=d.targetRay(anchor,dir,.165f+.13f*q);
                fx(Shard,anchor,split.point,.0022f,.25f,.069f);
                for(int i=1;i<=3;i++)
                    splash(mix(anchor,split.point,i/3.f),.046f+.041f*q,.048f*(i+1));
            }
            break;
        case 24: // Riftjaw: two pairs of fangs converge, then spread apart.
            for(int s:{-1,1}){
                V jaw=gun+c.right*(s*.005f);
                fx(Shard,jaw,dest,.0031f,.155f);
                bolt(jaw,ray(s*.076f,-.022f,1.58f),Volley,.0014f,.036f+.057f*q,.085f,.087f);
            }
            apply(h,.058f+.054f*q,.074f);
            break;
        case 25: // Pall: a returning hook slices one side of the shot.
            bolt(gun,h,Helix,.0036f,.053f+.078f*q,0,travel);
            if(contact(h)){
                V bend=anchor-c.forward*.034f+c.right*(.063f+.05f*q);
                fx(Shard,anchor,bend,.0031f,.19f,travel);
                fx(Comet,bend,gun,.0018f,.28f,travel+.09f);
                for(int i=0;i<5;i++)
                    splash(mix(bend,gun,i*.2f),.052f+.048f*q,travel+.09f+.05f*i);
            }
            break;
        case 26: // Lucerna: the wisps ignite successively.
            for(int j=0;j<3;j++){
                V a=gun+c.right*(j-1)*.004f;
                Hit mark=ray(j?(j==1?-.038f:.038f):0,j?-.023f:0,2.5f);
                bolt(a,mark,Wisp,.0026f,(.047f+.026f*j)*(1+.66f*q),.125f*j,travel);
                if(contact(mark))seal(Bloom,mark.point,unit(mark.normal,up),.042f+.021f*j,travel+.125f*j);
            }
            break;
        case 27: // Hollow: one lance sweeps the last length of the lane.
            bolt(gun,h,Shard,.0042f,.047f+.068f*q,0,.095f);
            for(int i=1;i<=4;i++){
                V p=mix(gun,dest,i*.2f);
                fx(Volley,gun,p,.0018f,.12f);
                if(contact(h))patch(gun,p,.023f+.025f*q,i*.019f);
            }
            break;
        case 28: // Jinx: deal an ascending hand from the centre.
            for(int j=0;j<3;j++){
                float dx=j==1?-.175f:j==2?.175f:0;
                Hit card=ray(dx,.034f*j,1.96f);
                bolt(gun,card,Wake,.006f,.038f+.05f*q,.082f*j,.115f);
                if(contact(card))seal(Sigil,card.point,unit(card.normal,up),.033f,.115f+.082f*j);
            }
            break;
        case 29: // Biscuit: expanding barks with short maximum reach.
            for(int i=1;i<=4;i++){
                V p=mix(gun,dest,i*.25f);
                float r=(.019f+.012f*q)*i;
                seal(Wave,p,c.forward,r,(i-1)*.026f,.17f);
                if(i==4)apply(h,r,.09f);else patch(gun,p,r,(i-1)*.026f);
            }
            break;
        case 30: // Domino: a short paw jab, then four flicks.
            bolt(gun,h,Volley,.0025f,.073f+.068f*q,0,.042f);
            if(contact(h)){
                seal(Paw,anchor,n,.075f+.066f*q,.042f);
                for(float offset:{-.9f,-.38f,.38f,.9f})
                    splash(anchor+tangent*offset*.073f+cross(n,tangent)*.042f,.036f+.036f*q,.082f);
            }
            break;
        case 31: // Taiga: a low fan of ice with two raised splinters.
            for(int j=-3;j<=3;j++){
                float dx=j*(.059f+q*.019f);
                Hit chip=ray(dx,std::abs(j)==2?.106f:0,range);
                bolt(gun,chip,Shard,.0026f,.038f+.035f*q,.018f*std::abs(j),.068f);
            }
            break;
        case 32: // Mochi: looping yarn closes around the impact point.
            bolt(gun,h,Glob,.0037f,.06f+.093f*q,0,travel);
            fx(Helix,gun,dest,.0031f,.31f);
            if(contact(h))for(int j=0;j<8;j++){
                float t=travel+j*.044f,r=(.09f+.085f*q)*(1-.075f*j);
                V pos=anchor+spread(j/8.f)*r;
                fx(Coil,pos,anchor,.003f,.23f,t);
                splash(pos,.044f+.026f*q,t+.05f);
            }
            break;
        }
    }

    void alternate(){
        switch(hero){
        case 7:
            for(int j=0;j<6;j++){
                V p=ground(.041f+.046f*j);
                seal(Wave,p,fwd,(.032f+.009f*j)*scale,.053f*j);
                zone(p,.044f+.007f*j,.053f*j);
            }
            break;
        case 10: {
            V p=ground(.081f);
            for(int j=0;j<4;j++){
                V a=p+radial(.125f+.25f*j)*(.089f*scale);
                V b=p+radial(.375f+.25f*j)*(.089f*scale);
                fx(Arc,a,b,.00091f,.46f);
                fx(Arc,a,p,.00061f,.33f,.064f);
                zone(a,.051f,.025f*j);
            }
            zone(p,.07f,.093f);
            break;
        }
        case 11:
            for(int j=0;j<9;j++){
                V a=ground(j%2?.116f:.049f,(j-4)*.023f);
                V b=ground(j%2?.049f:.116f,(j-3)*.023f);
                fx(Ray,a,b,.00086f,.165f,.032f*j);
                zone(mix(a,b,.5f),.047f,.032f*j);
            }
            break;
        case 12:
            for(int j=0;j<10;j++)for(int i:{0,1}){
                V a=center+radial(.1f*j+.5f*i)*((.028f+j*.013f)*scale);
                fx(Glob,a,a+up*.045f,.002f,.29f,.032f*j);
                zone(a,.054f,j*.032f);
            }
            break;
        case 13:
            for(int j=1;j<=3;j++){
                float t=.083f*(j-1);
                seal(Pulse,ground(j*.068f),fwd,.035f*j*scale,t);
                for(int i=-j;i<=j;i++)
                    zone(ground(j*.068f,i*.046f),.057f,t);
            }
            break;
        case 14:
            for(int j=0;j<4;j++){
                V p=ground(.026f+.063f*j,(j&1)?.026f:-.026f);
                seal(Bloom,p,up,.054f*scale,.071f*j);
                fx(Volley,p+up*.059f,p,.002f,.13f,.071f*j);
                zone(p,.071f,.041f+.071f*j);
            }
            break;
        case 15:
            for(int i=-6;i<=6;i++)
                bolt(gun,ray(i*.092f,(i%3)*.094f,.75f),Volley,.0014f,.043f,0,.05f+.012f*std::abs(i));
            break;
        case 16:
            for(int i=0;i<6;i++){
                int s=i%2?1:-1;
                float t=i*.08f;
                Hit h=ray(s*.042f*i,.03f*(i%3),2.4f);
                bolt(gun+side*.0065f*s,h,Comet,.0027f,.059f,t,.14f);
                if(contact(h))seal(Wave,h.point,unit(h.normal,up),.056f,t+.14f);
            }
            break;
        case 17:
            for(int i=0;i<4;i++){
                float s=(i%2?1.f:-1.f);
                Hit h=ray(s*(i<2?.02f:.19f),i<2?0:-.049f,3.6f);
                bolt(gun+side*s*.011f,h,Glob,.0039f,.091f,.045f*i,.22f);
                if(contact(h))seal(Hex,h.point,unit(h.normal,up),.07f,.22f+.045f*i);
            }
            break;
        case 18:
            for(int j=0;j<10;j++)for(int i:{-1,1}){
                float a=j*.023f;
                auto lash=[&](float f){return ground(f*.027f,i*.047f*steady::sin((f-3)*.61f));};
                fx(Shard,lash(j),lash(j+1),.00285f,.22f,a);
                if(j%2)zone(lash(j),.049f,a);
            }
            break;
        case 19:
            for(int j=0;j<18;j++){
                auto shell=[&](int i){return center+radial(i/9.f)*((.158f-.008f*i)*scale);};
                fx(Volley,shell(j),shell(j+1),.0021f,.23f,.019f*j);
                zone(shell(j),.06f,.019f*j);
            }
            break;
        case 20: {
            V p=ground(.075f);
            for(int i=0;i<7;i++){
                V a=p+radial(i/7.f)*(.122f*scale);
                V b=p+radial((i+3)/7.f)*(.122f*scale);
                fx(Ray,a,b,.00081f,.38f,.031f*i);
                fx(Ray,a,p,.00069f,.25f,.031f*i);
                zone(a,.056f,.031f*i);
            }
            zone(p,.091f,.082f);
            break;
        }
        case 21:
            for(int j=0;j<14;j++){
                V dir=radial(j/14.f);
                V a=center+dir*(.079f*scale);
                fx(Shard,center,center+dir*(.151f*scale),.0025f,.23f,.024f*(j%3));
                zone(a,.057f,.115f);
            }
            break;
        case 22:
            for(int j=0;j<9;j++)for(int i:{-1,1}){
                V p=ground(.083f-.0009f*j*j,i*.025f*j);
                fx(Wake,p,p+up*.046f,.011f,.17f,.024f*j);
                zone(p,.046f,.024f*j);
            }
            break;
        case 23:
            for(int j=0;j<6;j++){
                float k=turn*j/6;
                V offset=c.right*steady::cos(k)+c.up*steady::sin(k);
                V p=gun+offset*.011f;
                fx(Ray,gun,p,.001f,.17f);
                Hit h=ray(.171f*steady::cos(k),.171f*steady::sin(k),1.45f);
                bolt(p,h,Ray,.0011f,.079f,.051f,.06f);
            }
            break;
        case 24:
            for(int j=0;j<5;j++)for(int i:{-1,1}){
                V p=ground(.025f+.034f*j);
                fx(Shard,p+side*(i*.084f*scale)+up*.017f,p,.00365f,.208f,.028f*j);
                zone(p+side*(i*.016f*scale),.049f,.066f+.028f*j);
            }
            break;
        case 25:
            for(int j=0;j<15;j++){
                auto scythe=[&](float i){return center+radial((i-7)*.032f)*(.107f*scale);};
                fx(Shard,scythe(j),scythe(j+1),.0027f,.17f,j*.017f);
                zone(scythe(j),.062f,j*.017f);
            }
            break;
        case 26:
            for(int j=0;j<9;j++)for(int i:{0,1}){
                float k=j/18.f+i*.5f;
                V p=center+radial(k)*(.082f*scale);
                V q=center+radial(k+1/18.f)*(.082f*scale);
                fx(Wisp,p,q,.0018f,.17f,.038f*j);
                zone(p,.052f,.038f*j);
            }
            break;
        case 27:
            for(int i=0;i<3;i++){
                V p=ground(.026f+.048f*i);
                seal(Hex,p,fwd,(.043f+.009f*i)*scale,.046f*i);
                for(int j=-1;j<=1;j++)zone(p+side*(.042f*j*scale),.057f,.046f*i);
            }
            break;
        case 28:
            for(int j=0;j<6;j++){
                V from=ground(.05f*j,j%2?.023f:-.023f);
                V to=ground(.05f*(j+1),j%2?-.023f:.023f);
                fx(Glob,from,to,.0022f,.103f,j*.103f);
                seal(Pulse,to,up,.035f*scale,j*.103f+.102f);
                zone(to,.069f,j*.103f+.102f);
            }
            break;
        case 29:
            for(int i=0;i<3;i++){
                V a=i?ground(.114f+.093f*(i-1)):gun,b=ground(.114f+.093f*i);
                fx(Glob,a,b,.004f,.19f,.19f*i);
                seal(Paw,b,up,.055f*scale,.17f+.19f*i);
                zone(b,.082f,.17f+.19f*i);
            }
            break;
        case 30:
            for(int j=-1;j<=1;j++){
                V a=ground(.081f+j*.024f,-.09f,.028f);
                V b=ground(.081f+j*.024f,.09f);
                fx(Shard,a,b,.0023f,.127f,.045f*(j+1));
                for(int k=0;k<=4;k++)zone(mix(a,b,k*.25f),.047f,.045f*(j+1)+.012f*k);
            }
            break;
        case 31:
            for(int j=-5;j<=5;j++){
                V dir=radial(j*.046f),p=center+dir*(.083f*scale);
                fx(Glob,p,p+dir*.064f+up*.013f,.0029f,.19f,.023f*std::abs(j));
                zone(p,.059f,.023f*std::abs(j));
            }
            break;
        case 32:
            for(int j=0;j<20;j++){
                auto curl=[&](int i){return center+radial(i/15.f)*((.05f+.005f*i)*scale);};
                fx(Volley,curl(j),curl(j+1),.0027f,.17f,.018f*j);
                if(!(j%2))zone(curl(j),.065f,.018f*j);
            }
            break;
        }
    }
};

// Each trigger captures a world-space firing frame. Subsequent waves and
// projectiles continue along it even when the player moves or changes form.
void Damage::attack(int model,bool secondary,const Camera& c,const Pose& p,float size,float radius){
    if(!motion || model<0 || model>=int(std::size(roster)))return;
    constexpr float turn=6.28318531f;
    const V tint=roster[model].accent, up=p.up, foot=p.center-up*radius;
    const V fwd=unit(c.forward-up*dot(up,c.forward),p.facing), right=cross(fwd,up);
    const bool surge=empowered&&roster[model].classId==KaijuClass;
    const float boost=surge?1.45f:1.f;
    const float power=clamp(p.charge,0,1), reach=std::sqrt(size)*boost;
    // Charge continuously changes the destruction footprint. Wildlife takes
    // the triple direct hit only at full charge. Each target receives at most
    // the strongest contact of this cast across all its delayed sub-hits.
    const uint64_t volley=++lastVolley;
    const int damage=secondary?30:power>=1.f?60:20;
    muzzle=p.center+up*(radius+.001f*size)+fwd*(.0045f*size);
    flashAge=1;
    auto effect=[&](Shape shape,V a,V b,V axis,float r,float life,float delay=0.f){
        fx.push_back({shape,a,b,axis,tint,r,-delay,life});
    };
    auto apply=[&](Hit h,float r,float delay=0.f,bool area=false){
        if(!area && h.piece<0 && h.foe<0)return;
        Strike s{h,tint,delay,r,area};
        s.volley=volley;s.damage=damage;s.overdrive=surge;
        if(delay>0)pending.push_back(s);else strike(s);
    };
    auto zone=[&](V center,V normal,float r,float delay=0.f,int foe=-1){
        apply({-1,center,normal,0,foe},r,delay,true);
    };
    // Secondaries place their pulses around the player, not at an aimed hit.
    auto pulse=[&](V center,V facing,float r,float delay=0.f){
        Strike s{{-1,center,facing,0},tint,delay,r,true};
        s.volley=volley;s.damage=damage;s.overdrive=surge;
        s.origin=p.center;s.sheltered=true;
        if(delay>0)pending.push_back(s);else strike(s);
    };
    auto ring=[&](V center,V normal,float r,float delay=0.f,float life=.23f){
        effect(Wave,center+normal*.0009f,{},normal,r,life,delay);
    };
    auto radial=[&](float fraction){return rotate(fwd,up,turn*fraction);};
    auto shot=[&](Hit h,float r,float delay,Shape shape=Ray){
        effect(shape,muzzle,h.point,up,.00045f+.0024f*r,.15f,delay);
        apply(h,r,delay);
    };
    if(model==7||model>=10){
        Cast(*this,model,c,p,size,radius,volley,damage).release(secondary);
    }else if(!secondary){
        Hit aim=targetRay(c.eye,c.forward,10*boost);
        if(surge&&fauna&&fauna->enabled){
            // Expand the targeting cylinder as well as the actual hit area.
            // A solid in front of the centre still blocks the wider ray.
            for(int i=0;i<speciesCount;++i){
                if(fauna->actors[i].hp<=0)continue;
                V body=fauna->center(i),v=body-c.eye;
                float depth=dot(v,c.forward);
                if(depth<=0||depth>=aim.distance)continue;
                const float tolerance=(.76f*fauna->size(i)+.0012f)*boost;
                if(len(v-c.forward*depth)>tolerance||fauna->blocked(c.eye,body))continue;
                aim={-1,c.eye+c.forward*depth,-c.forward,depth,i};
            }
        }
        const V dest=aim.point,n=unit(aim.normal,-c.forward);
        switch(model){
        case 0: { // A focused beam with a large charged contact patch.
            float r=(.069f+.235f*power)*boost;
            shot(aim,r,0);
            if(surge)effect(Helix,muzzle,dest,up,.0035f+.0025f*power,.22f);
            if(aim.piece>=0||aim.foe>=0)ring(dest,n,r);
            break;
        }
        case 1: // Tracers and the auger retest after the prior layer breaks.
        case 5: {
            bool drill=model==5;
            const int count=drill?4+int(5*power):3+int(3*power);
            const float r=drill?.033f+.044f*power:.028f+.035f*power;
            for(int j=0;j<count;++j){
                V d=c.forward;
                if(!drill && j)d+=c.right*((j%2?1:-1)*.011f*j)+c.up*(.005f*j);
                Strike s{aim,tint,j*(drill?.051f:.076f),r,false,c.eye,d,muzzle,
                         drill?Coil:Volley,10,volley,damage};
                if(j)pending.push_back(s);else strike(s);
            }
            break;
        }
        case 2: {
            float travel=clamp(aim.distance*.17f,.105f,.48f);
            effect(Glob,muzzle,dest,up,(.0026f+.002f*power)*boost,travel);
            if(aim.piece>=0||aim.foe>=0)for(int j=0;j<4;++j){
                float t=travel+.155f*j,r=(.028f+.031f*j)*(1+power)*boost;
                zone(dest,n,r,t,aim.foe);
                ring(dest,n,r,t,.33f);
            }
            break;
        }
        case 3: {
            // Trace each bank against the contact plane before removing it.
            Hit h=aim;
            V a=muzzle,d=c.forward;
            for(int j=0;j<3+int(3*power);++j){
                float t=j*.075f;
                effect(Volley,a,h.point,up,.0009f*boost,.16f,t);
                if(h.piece<0){if(h.foe>=0)apply(h,(.051f+.047f*power)*boost,t);break;}
                d=unit(d-h.normal*(2*dot(d,h.normal)));
                a=h.point+h.normal*.00018f;
                apply(h,(.047f+.043f*power)*boost,t);
                h=targetRay(a,d,3.6f*boost);
            }
            break;
        }
        case 4: {
            // The cone feathers out before it can cross the whole room.
            for(int j=0;j<=8;++j){
                V d=c.forward;
                if(j)d+=rotate(c.right,c.forward,j*turn/8)*(.17f+.11f*power);
                Hit h=targetRay(c.eye,d,.57f+.91f*power);
                float t=j*.014f;
                effect(Glob,muzzle,h.point,up,.0021f+.0014f*power,.14f,t);
                apply(h,.054f+.058f*power,t+.105f);
            }
            break;
        }
        case 6: {
            float r=.14f+.24f*power;
            effect(Spiral,muzzle,dest,up,.007f,.25f);
            effect(Sigil,dest+n*.001f,{},n,r*.59f,.36f);
            if(aim.piece>=0||aim.foe>=0){
                zone(dest,n,r,.36f,aim.foe);
                ring(dest,n,r,.36f);
            }
            break;
        }
        case 8: {
            effect(Coil,muzzle,dest,up,.003f*boost,.21f);
            if(aim.piece>=0||aim.foe>=0)for(int j=1;j<=3;++j){
                float t=.155f*(j-1),r=(.055f+.045f*power)*j*boost;
                ring(dest,n,r,t,.265f);
                zone(dest,n,r,t+.082f,aim.foe);
            }
            break;
        }
        case 9: {
            effect(Arc,muzzle,aim.point,up,.00072f*boost,.245f);
            if(aim.piece<0){
                if(aim.foe>=0)apply(aim,(.051f+.047f*power)*boost);
                break;
            }
            Strike link{aim,tint,LinkDelay,(.046f+.048f*power)*boost,false};
            link.volley=volley;link.damage=damage;link.overdrive=surge;
            link.limit=4+int(3*power);
            link.linkRange=(.35f+.38f*power)*boost;
            link.visited[link.links++]=room.pieces[aim.piece].group;
            strike(link);
            pending.push_back(link);
            break;
        }
        }
    }else{
        switch(model){
        case 0:
            pulse(foot,up,.145f*reach);
            ring(foot,up,.145f*reach);
            ring(foot,up,.109f*reach,.04f);
            break;
        case 1:
            for(int i=-4;i<=4;++i){
                V d=c.forward+c.right*(.136f*i)+c.up*(i%2?.039f:0);
                shot(targetRay(c.eye,d,1.7f),.057f,0,Volley);
            }
            break;
        case 2: {
            V center=foot+fwd*(.073f*reach)+up*(.025f*reach);
            // Keep the original short-range crossing point inside the
            // sweep even when the extended blades meet farther ahead.
            if(surge)pulse(foot+(fwd*.073f+up*.025f)*std::sqrt(size),up,.036f*reach,.028f);
            for(int i:{-1,1}){
                V slash=(right+up*(i*.57f))*(.067f*reach);
                float delay=i<0?0:.068f;
                effect(Shard,center-slash,center+slash,up,.0031f,.19f,delay);
                for(int j=-2;j<=2;++j)
                    pulse(center+slash*(.5f*j),up,.036f*reach,delay+.014f*(j+2));
            }
            break;
        }
        case 3:
            for(int j=0;j<18;++j){
                V a=p.center+radial(j/18.f)*(.064f*reach);
                V b=p.center+radial((j+1)/18.f)*(.064f*reach);
                effect(Shard,a,b,up,.0017f,.13f,j*.017f);
                if(j%2==0)pulse(a,up,.039f*reach,j*.017f);
            }
            break;
        case 4:
            for(int j=0;j<7;++j){
                V dir=radial((j-3)*.049f), target=foot+dir*(.165f*reach);
                effect(Volley,muzzle,target+up*.012f,up,.0015f,.25f,.018f*j);
                pulse(foot+dir*(.074f*reach),up,.067f*reach,.018f*j);
                pulse(target,up,.065f*reach,.018f*j+.079f);
            }
            break;
        case 5:
            for(int j=0;j<3;++j){
                V a=foot+fwd*(.025f*reach)-up*(j*.063f*reach);
                ring(a,up,.105f*reach,.113f*j);
                pulse(a,up,.105f*reach,.113f*j);
                for(int side:{-1,1}){
                    V x=right*(.012f*side*reach);
                    effect(Ray,a+x+up*.031f,a+x,up,.0028f,.13f,.113f*j);
                }
            }
            break;
        case 6:
            for(int j=0;j<23;++j){
                V a=p.center+radial(j*.074f)*((.012f+j*.007f)*reach);
                V b=p.center+radial((j+1)*.074f)*((.019f+j*.007f)*reach);
                effect(Arc,a,b,up,.0011f,.23f,j*.018f);
                if(j%2==0)pulse(a,up,.054f*reach,j*.018f);
            }
            break;
        case 8: {
            Hit h=targetRay(c.eye,c.forward,.235f*reach);
            const bool open=h.piece<0&&h.foe<0;
            V a=open?p.center+fwd*(.105f*reach):h.point;
            for(int side:{-1,1})
                effect(Volley,a+right*(side*.071f*reach)+up*.024f,a,up,.0041f,.18f);
            if(open)pulse(a,up,.113f*reach,.105f);
            else zone(a,h.piece>=0?h.normal:up,.113f*reach,.105f,h.foe);
            ring(a,up,.113f*reach,.105f);
            break;
        }
        case 9:
            for(int j=0;j<8;++j){
                V a=foot+radial(j/8.f)*(.118f*reach);
                V b=foot+radial((j+1)/8.f)*(.118f*reach);
                V height=up*(.054f*reach);
                effect(Arc,a,a+height,up,.00093f,.52f);
                effect(Arc,a+height,b+height,up,.00078f,.52f);
                pulse(a,up,.054f*reach);
                pulse(a+height,up,.064f*reach,.265f);
            }
            break;
        }
    }
    trim(fx,MaxEffects);
    trim(pending,MaxPending);
    drawParts();
}

void Damage::ultimate(int model,const Camera& c,const Pose& p,float size,float radius){
    if(!motion||model<0||model>=int(std::size(roster)))return;
    const V tint=roster[model].accent, up=p.up;
    const V forward=unit(c.forward-up*dot(c.forward,up),p.facing);
    const bool surge=empowered&&roster[model].classId==KaijuClass;
    const float range=.21f*std::sqrt(size)*(surge?1.45f:1.f);
    const V origin=p.center;
    // One immediate hit budget. Rings and sparks are visual echoes,
    // never additional damage sources, even after a kill resets the timer.
    Strike pulse{{-1,origin,up,0},tint,0.f,range,true};
    pulse.volley=++lastVolley;pulse.damage=120;pulse.overdrive=surge;
    strike(pulse);
    const V white=mix(tint,{1,1,1},.68f);
    const V base=origin-up*(radius*.6f);
    if(model!=0){
        // The core reaches nearby attackers in every direction. A second,
        // character-specific footprint adds coverage away from the centre.
        // Both use a single volley ID and resolve on the same simulation tick.
        enum Path { Fan, Ring, SpiralPath, Lane, Rails, Row, Grid, Pairs };
        struct Form {
            Path path;
            Shape beam,mark;
            int count;
            // Distances in core radii. Ring/Fan/Spiral angles in revolutions.
            float near,far,spread,width;
        };
        static constexpr Form forms[]={
            {Ring,Ray,Wave,0,0,0,0,0},                     // Cindercrest (below)
            {Fan,Volley,Hex,9,1.27f,1.27f,.30f,.29f},      // Relay
            {Ring,Glob,Bloom,5,.94f,.94f,1,.44f},          // Mireglass
            {SpiralPath,Shard,Pulse,11,.72f,1.17f,1.12f,.26f},// Kestrel
            {Ring,Comet,Bloom,8,1.12f,1.12f,1,.34f},       // Solwing
            {Lane,Shard,Hex,7,-1.34f,1.34f,0,.39f},        // Quarry
            {Ring,Wisp,Sigil,9,1,1,1,.33f},                // Vesper
            {Rails,Volley,Wave,8,.31f,1.4f,.34f,.33f},     // Axle
            {Row,Wake,Wave,7,1.03f,1.03f,1.06f,.37f},     // Tidelock
            {Fan,Arc,Pulse,7,1.12f,1.12f,.47f,.38f},       // Volta
            {Pairs,Helix,Hex,6,.93f,1.42f,.5f,.32f},      // Flux
            {Ring,Ray,Pulse,4,1.26f,1.26f,1,.37f},         // Suture
            {Ring,Comet,Wave,10,.94f,.94f,1,.31f},         // Ashplume
            {Fan,Wisp,Hex,3,1.04f,1.04f,.26f,.52f},        // Trice
            {Grid,Shard,Bloom,9,1.15f,1.15f,.38f,.32f},    // Zephyr
            {Lane,Glob,Pulse,3,.6f,1.54f,0,.47f},          // Bastion
            {Ring,Wake,Hex,6,1.08f,1.08f,1,.38f},          // Skimmer
            {Row,Comet,Pulse,9,.98f,.98f,1.28f,.32f},      // Osprey
            {Row,Wisp,Bloom,6,1.01f,1.28f,.95f,.36f},      // Orryx
            {SpiralPath,Coil,Wave,12,.71f,1.21f,1.59f,.27f},// Helix
            {Ring,Ray,Sigil,12,.99f,.99f,1,.29f},          // Argus
            {Rails,Shard,Pulse,10,-1.06f,1.17f,.64f,.35f}, // Spindle
            {Pairs,Helix,Wave,8,.74f,1.39f,.5f,.37f},      // Auralis
            {Ring,Shard,Hex,6,1.13f,1.13f,1,.35f},         // Prism
            {Lane,Arc,Hex,6,.64f,1.46f,.21f,.35f},         // Riftjaw
            {Fan,Shard,Sigil,9,1.08f,1.08f,.5f,.34f},      // Pall
            {Ring,Wisp,Wave,7,1.03f,1.03f,1,.42f},         // Lucerna
            {Lane,Ray,Hex,6,.41f,1.68f,0,.32f},            // Hollow
            {Pairs,Glob,Bloom,8,1,1.27f,.25f,.29f},        // Jinx
            {Fan,Wake,Wave,5,1.35f,1.35f,.22f,.43f},      // Biscuit
            {Grid,Volley,Paw,9,0,0,.87f,.42f},             // Domino
            {Pairs,Shard,Pulse,12,.8f,1.26f,1.f/6,.27f},  // Taiga
            {SpiralPath,Helix,Paw,10,.69f,1.16f,1.34f,.34f}// Mochi
        };
        static_assert(std::size(forms)==heroCount);
        const Form& form=forms[model];
        const V side=cross(forward,up);
        fx.push_back({form.mark,base,{},up,white,.38f*range,0,.28f});
        fx.push_back({Wave,base,{},up,tint,range,0,.41f});
        for(int i=0;i<form.count;i++){
            const float t=float(i)/(form.count-1),s=i%2?1.f:-1.f;
            float r=form.near+(form.far-form.near)*t;
            auto direction=[&](float angle){return rotate(forward,up,angle*6.28318531f);};
            V displacement;
            switch(form.path){
                case Fan: displacement=direction((t-.5f)*form.spread)*r;break;
                case Ring: displacement=direction(i/float(form.count))*r;break;
                case SpiralPath: displacement=direction(t*form.spread)*r;break;
                case Lane: displacement=forward*r+side*(s*form.spread);break;
                case Rails:{
                    float pos=float(i/2)/(form.count/2-1);
                    if(model==21&&s>0)pos+=.075f;
                    displacement=forward*(form.near+(form.far-form.near)*pos)+side*(s*form.spread);
                    break;
                }
                case Row: displacement=forward*r+side*((2*t-1)*form.spread);break;
                case Grid: displacement=forward*r+(forward*(i/3-1)+side*(i%3-1))*form.spread;break;
                case Pairs:{
                    const int rayGroups=int(std::lround(1/form.spread));
                    const int steps=form.count/rayGroups;
                    float pos=float(i%steps)/(steps-1);
                    V ray=direction((i/steps)*form.spread+(rayGroups==2?.25f:0.f));
                    displacement=ray*(form.near+(form.far-form.near)*pos);
                    break;
                }
            }
            V dest=origin+displacement*range;
            float length=len(displacement)*range;
            if(length>.0001f){
                Hit wall=motion->ray(origin,displacement,length);
                // Stop just before the blocker. Each outer pulse still tests
                // its own visibility to the target via Fauna::blast.
                if(wall.piece>=0)dest=wall.point-unit(displacement)*.00017f;
                pulse.hit.point=dest;
                pulse.radius=form.width*range;
                strike(pulse);
            }
            V from=origin,to=dest;
            if(model==6||model==20)std::swap(from,to);
            if(model==12||model==13||model==21){from=dest;to=dest+up*range*.5f;}
            if(model==14||model==17){from=dest+up*range*.77f;}
            const float delay=.013f*(i%5);
            const float width=form.beam==Helix||form.beam==Wake||form.beam==Coil?.0056f:
                              form.beam==Ray||form.beam==Arc?.00093f:.0025f;
            fx.push_back({form.beam,from,to,up,i%2?tint:white,width,-delay,.27f});
            fx.push_back({form.mark,dest,{},up,tint,form.width*range,-delay-.044f,.31f});
        }
        impactPoint=origin;
        impactRadius=range;
        trim(fx,MaxEffects);drawParts();
        return;
    }

    for(int i=0;i<3;++i){
        fx.push_back({Wave,base+up*(i*.005f),{},up,i==0?white:tint,
                      range*(1.f-.13f*i),-.067f*i,.41f+.06f*i});
    }
    fx.push_back({Sigil,base,{},up,tint,.43f*range,0.f,.36f});
    for(int i=0;i<14;++i){
        V ray=rotate(forward,up,i*(6.28318531f/14.f));
        V end=origin+(ray+up*(i%2?.13f:.43f))*range;
        fx.push_back({Arc,origin+ray*(radius*2.f),end,{},i%2?white:tint,
                      .00089f,-.015f*(i%4),.25f});
        fx.push_back({Shard,end,end+up*(range*.22f),{},tint,
                      .004f,-.12f-.021f*(i%3),.27f});
    }
    trim(fx,MaxEffects);
    drawParts();
}

// Trait activation effects are display-only and never enter the strike queue.
void Damage::traitEffect(int classIndex,V center,float scale,V color){
    if(classIndex<0||classIndex>=8)return;
    const float unitScale=clamp(scale,.5f,2.f);
    const V light=mix(color,{1,1,1},.55f);
    auto pulse=[&](Shape form,V pos,V to,V axis,float width,float delay,float life,V tone){
        fx.push_back({form,pos,to,axis,tone,width*unitScale,-delay,life});
    };
    auto radial=[&](float turn){
        return rotate({1,0,0},Z,turn*6.28318531f)*unitScale;
    };
    switch(classIndex){
    case 0: // Kaiju, descending rings and a radial roar
        for(int i=0;i<4;i++)
            pulse(i?Wave:Pulse,center+Z*((.011f-i*.004f)*unitScale),{},Z,.024f+.008f*i,i*.06f,.37f,i%2?light:color);
        break;
    case 1: // Cthulhu, tendrils converge on a summoning mark
        pulse(Sigil,center,{},Z,.027f,0,.58f,color);
        for(int i=0;i<6;i++)pulse(Wisp,center+radial(i/6.f)*.042f,center,Z,.0021f,i*.035f,.4f,i%2?color:light);
        break;
    case 2: // Robot, rising cells
        for(int i=0;i<5;i++)pulse(Hex,center+Z*((i-1)*.004f*unitScale),{},Z,.016f,i*.052f,.31f,i%2?color:light);
        break;
    case 3: // Fantasy, flower and six rising stars
        pulse(Bloom,center,{},Z,.036f,0,.57f,color);
        for(int i=0;i<6;i++){
            V a=center+radial(i/6.f)*.015f;
            pulse(Comet,a,a+Z*.03f*unitScale,Z,.0016f,.042f*i,.32f,i%2?color:light);
        }
        break;
    case 4: // War Marine, crossing sight lines and armor
        pulse(Hex,center,{},Z,.029f,0,.52f,color);
        for(int i=0;i<4;i++)pulse(Volley,center+radial(i*.25f)*.05f,center,Z,.0012f,0,.36f,light);
        break;
    case 5: // Aliens, twisted spatial folds
        for(int i=0;i<3;i++){
            V v=radial(i/3.f)*.019f;
            pulse(Helix,center-v,center+v,Z,.0048f,i*.05f,.31f,i==1?light:color);
        }
        break;
    case 6: // Ghost, vapor streaming upwards through a thin veil
        for(int i=0;i<9;i++){
            V v=radial(i/9.f)*.011f;
            pulse(Wisp,center+v,center+v*1.8f+Z*.035f*unitScale,Z,.0012f,i*.038f,.46f,i%2?color:light);
        }
        break;
    case 7: // House Pet, bouncing pawprints
        for(int i=0;i<4;i++){
            V v=radial(i*.25f)*.018f;
            pulse(Paw,center+v,{},unit(v+Z*.012f),.013f,i*.073f,.37f,i%2?light:color);
        }
        break;
    }
    trim(fx,MaxEffects);
    drawParts();
}

// The closest assembly may be behind the surface we just struck. Test the
// segment from its exposed face, skipping occluded candidates. Delay selection
// until this hop lands so an opening made by another impact is usable.
bool Damage::nextLink(Strike& s){
    const V a=s.hit.point, start=a+s.hit.normal*.0002f;
    float best=s.linkRange*s.linkRange;
    Hit next{};
    for(int i=0;i<int(room.pieces.size());++i){
        const Piece& part=room.pieces[i];
        if(!part.present()||(part.flags&1))continue;
        const float ds=distSq(a,part.lo,part.hi);
        if(ds>=best||std::find(s.visited,s.visited+s.links,part.group)!=s.visited+s.links)continue;
        V b=a;
        for(int k=0;k<3;++k)b[k]=clamp(a[k],part.lo[k],part.hi[k]);
        b=mix(b,(part.lo+part.hi)*.5f,.06f);
        const V delta=b-start;
        const Hit wall=motion->ray(start,delta,len(delta));
        if(wall.piece>=0&&wall.piece!=i)continue;
        next=wall.piece>=0?wall:Hit{i,b,unit(-delta,s.hit.normal),len(delta)};
        best=ds;
    }
    if(next.piece<0)return false;
    s.hit=next;
    s.visited[s.links++]=room.pieces[next.piece].group;
    fx.push_back({Arc,a,next.point,{},s.tint,s.overdrive?.001044f:.00072f,0,.245f});
    strike(s);
    return s.links<s.limit;
}

void Damage::strike(const Strike& s){
    Hit h=s.hit;
    if(s.range>0 && motion){
        h=targetRay(s.origin,s.forward,s.range);
        fx.push_back({s.trace,s.emitter,h.point,{},s.tint,
                      s.trace==Coil?.0037f:.00075f,0,.125f});
    }
    V blast=h.point+unit(h.normal,Z)*.0002f;
    if(s.sheltered && motion){
        const V delta=h.point-s.origin;
        const float distance=len(delta);
        const Hit wall=motion->ray(s.origin,delta,distance);
        if(wall.piece>=0){h.point=wall.point;h.normal=wall.normal;}
        // A free pulse may end a fraction of a millimetre below a ceiling.
        // Back up along the clear segment instead of nudging it through.
        blast=h.point+unit(s.origin-h.point)*std::min(.0002f,len(s.origin-h.point));
    }
    bool target=h.piece>=0 && h.piece<int(room.pieces.size());
    if(!s.area && !target && h.foe<0)return;
    flashAge=1; // Discard the console blast overlay before reusing its impact frame.
    point=h.point;
    normal=unit(h.normal,Z);
    beam=!s.area;
    ++impactCount;
    impactPoint=point;
    impactRadius=s.radius;
    if(fauna)fauna->blast(blast,s.radius,h.foe,s.overdrive?s.damage*3/2:s.damage,s.volley);
    if(s.area||target)fracture(s.radius,s.area?-1:h.piece,s.volley,s.damage);
    spray(s.radius,target?room.pieces[h.piece].color:V{.56f,.43f,.33f},s.tint,
          s.radius>.13f?41:14);
}

void Damage::simulateAttacks(float dt){
    for(auto& e:fx)e.age+=dt;
    fx.erase(std::remove_if(fx.begin(),fx.end(),[](const Effect& e){return e.age>=e.life;}),fx.end());
    for(auto& s:pending){
        s.delay-=dt;
        if(s.delay>0)continue;
        if(!s.links)strike(s);
        else while(s.delay<=0&&nextLink(s))s.delay+=LinkDelay;
    }
    pending.erase(std::remove_if(pending.begin(),pending.end(),[](const Strike& s){
        return s.delay<=0;
    }),pending.end());
    trim(fx,MaxEffects);
}

void Damage::drawAttacks(){
    constexpr float turn=6.28318531f;
    for(const Effect& e:fx){
        if(e.age<0)continue;
        float t=e.age/e.life,fade=1-t;
        V a=e.a,b=e.b,n=unit(b-a,Z);
        if(e.shape==Wave || e.shape==Sigil)n=e.axis;
        V u=unit(cross(std::abs(n.z)<.95f?Z:V{1,0,0},n)), v=cross(n,u);
        auto circle=[&](float angle){return u*steady::cos(angle)+v*steady::sin(angle);};
        auto trace=[&](V x,V y,float w,float white=0.f){
            streak(parts,x,y,w,mix(e.tint,{1,1,1},white),1.4f+3.7f*fade);
        };
        switch(e.shape){
        case Helix: {
            // Paired ribbons that meet at the muzzle and impact.
            for(float side:{-1.f,1.f}){
                V prev=a;
                for(int j=1;j<=26;j++){
                    float f=j/26.f;
                    float envelope=4*f*(1-f);
                    V cur=mix(a,b,f)+circle(turn*(3*f+1.4f*t))*(side*e.radius*envelope);
                    trace(prev,cur,.00066f*fade,side>0?.52f:.1f);
                    prev=cur;
                }
            }
            break;
        }
        case Wake:
        case Comet:
        case Wisp: {
            // A swept crescent, a tapering dart and a drifting flame.
            float lead=.06f+.94f*t,tail=lead-.24f;
            V prev{};
            for(int k=0;k<=10;k++){
                float f=clamp(lead-.024f*k,0,1);
                float r=(f-tail)/.24f;
                V cur=mix(a,b,f),sweep=unit(cross(n,e.axis),u);
                if(e.shape==Wisp)cur+=circle(turn*f*2)*(4*f*(1-f)*e.radius*3);
                if(e.shape==Wake){
                    for(float side:{-1.f,1.f}){
                        V o=sweep*(e.radius*side*(1-r));
                        float w=.0004f*(.23f+.77f*r);
                        if(k)trace(prev+o*.86f,cur+o,w,.4f*r);
                    }
                }else if(k)trace(prev,cur,e.radius*(.12f+.88f*r),.55f*r);
                prev=cur;
                if(f<=0)break;
            }
            break;
        }
        case Paw:
        case Bloom:
        case Hex:
        case Pulse: {
            V axis=unit(e.axis,Z);
            V U=unit(cross(std::abs(axis.z)<.95f?Z:V{1,0,0},axis)),W=cross(axis,U);
            auto polar=[&](float q){return U*steady::cos(q*turn)+W*steady::sin(q*turn);};
            float R=e.radius*(.24f+.76f*(1-fade*fade));
            float thick=std::min(.0012f,.05f*e.radius)*std::sqrt(fade);
            if(e.shape==Paw){
                for(int j=-2;j<=2;j++){
                    V c=a+U*(.35f*j*R)+W*((!j?-.23f:std::abs(j)==1?.49f:.24f)*R);
                    float r=R*(j?.135f:.32f);
                    for(int k=0;k<8;k++)trace(c+polar(k/8.f)*r,c+polar((k+1)/8.f)*r,thick,.25f);
                }
                break;
            }
            int edges=e.shape==Hex?6:e.shape==Bloom?40:20;
            auto at=[&](float q){
                float r=R;
                if(e.shape==Bloom)r*=.71f+.29f*steady::sin(5*turn*q);
                if(e.shape==Pulse)r*=.8f+.2f*steady::cos(10*turn*q);
                return a+polar(q+t*.2f)*r;
            };
            for(int j=0;j<edges;j++){
                V p=at(float(j)/edges),q=at(float(j+1)/edges);
                trace(p,q,thick,j%2?.12f:.36f);
                if(e.shape==Hex){
                    trace(p+axis*(R*.39f),q+axis*(R*.39f),thick,.28f);
                    trace(p,p+axis*(R*.39f),thick*.74f);
                }
            }
            break;
        }
        case Ray:
            trace(a,b,e.radius*fade);
            break;
        case Arc: {
            V prev=a;
            float amp=std::min(.028f,len(a-b)*.073f);
            float phase=std::floor(26*e.age)*1.79f;
            for(int k=1;k<=12;++k){
                V next=mix(a,b,k/12.f);
                if(k!=12)next+=circle(phase+k*k*2.14f)*(amp*(k%2?.74f:.31f));
                trace(prev,next,e.radius*fade,k%2?.32f:0);
                prev=next;
            }
            break;
        }
        case Wave:
        case Sigil: {
            bool seal=e.shape==Sigil;
            float r=e.radius*(seal?.90f+.10f*steady::cos(4*turn*t):1-.96f*fade*fade);
            int segments=seal?6:32;
            float start=seal?t*turn*.3f:0.f;
            for(int k=0;k<segments;++k){
                V x=a+circle(start+turn*k/segments)*r;
                V y=a+circle(start+turn*(k+1)/segments)*r;
                trace(x,y,seal?.0015f:.0012f*fade);
                if(seal)trace(x,a+circle(start+turn*(k+2)/segments)*r,.00084f,.34f);
            }
            break;
        }
        case Volley:
            trace(mix(a,b,t*t),mix(a,b,1-.72f*fade*fade),e.radius*std::sqrt(fade),.2f);
            break;
        case Glob: {
            // Taper a curved, luminous trail behind the advancing projectile.
            auto arc=[&](float x){return mix(a,b,x)+e.axis*(x*(1-x)*.056f);};
            float progress=.056f+.944f*t;
            V head=arc(progress);
            trace(head-n*e.radius,head+n*e.radius,e.radius,.38f);
            for(int j=1;j<=6;++j){
                V next=arc(std::max(0.f,progress-j*.042f));
                trace(head,next,e.radius*(1-j/7.f));
                head=next;
            }
            break;
        }
        case Coil:
        case Spiral: {
            bool spiral=e.shape==Spiral;
            V prev=a;
            for(int k=1;k<=42;++k){
                float f=k/42.f;
                float r=e.radius*(spiral?1-f:.35f+f);
                V next=mix(a,b,f)+circle(turn*(f*3.5f+1.4f*t))*r;
                trace(prev,next,.00077f*fade);
                prev=next;
            }
            break;
        }
        case Shard:
            for(int k=0;k<7;++k){
                float w=e.radius*(1-k/7.f)*std::sqrt(fade);
                trace(mix(a,b,k/7.f),mix(a,b,(k+1)/7.f),w,k*.074f);
            }
            break;
        }
    }
}
