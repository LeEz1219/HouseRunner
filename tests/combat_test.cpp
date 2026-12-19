#include "combat_fixture.hpp"
#include <cstdio>
#include "../src/attack_hints.hpp"
#include <cstring>
#include <set>
using namespace combat;

// Hash only world-space geometry so a simple recolor cannot pass as a
// different effect. The fixture restarts the particle RNG before each cast.
static void sample(uint64_t& hash,const Damage& d){
    for(const auto& p:d.parts){
        for(V a:{p.center,p.ax,p.ay,p.az})for(float v:{a.x,a.y,a.z}){
            require(std::isfinite(v),"Non-finite attack geometry");
            hash=(hash^uint64_t(std::lround(v*1000000)))*1099511628211ull;
        }
    }
}
int main(){
    Arena g;
    auto& d=g.d;
    auto& f=g.f;
    auto& m=g.m;
    std::set<uint64_t> signatures;
    for(int id=0;id<heroes;++id)for(int attack=0;attack<5;++attack){
        const Camera c=g.fixedTarget(1,id,attack==3);
        auto& p=m.pose;
        p.charge=attack==1?.999f:attack==2?1.f:0.f;
        if(attack==4)d.ultimate(id,c,p,1,m.radius);
        else d.attack(id,attack==3,c,p,1,m.radius);
        p.charge=0; // Delayed hits must retain the charge at release.
        require(!d.parts.empty(),"Missing attack VFX");
        uint64_t hash=1469598103934665603ull;
        for(int step=0;step<130;++step){
            if(step%8==0)sample(hash,d);
            d.step(dt);
        }
        if(attack==0||attack>=3){
            require(signatures.insert(hash).second,"Duplicate attack geometry");
            auto hint=attackHints[id][attack?attack-2:0];
            require(std::strlen(hint)>0&&std::strlen(hint)<=55,"Invalid skill hint");
        }
        const int power[]={20,20,60,30,120};
        if(f.maxHP-f.actors[ant].hp!=power[attack]){
            std::fprintf(stderr,"%s attack %d dealt %d instead of %d\n",
                roster[id].name,attack,f.maxHP-f.actors[ant].hp,power[attack]);
            return 1;
        }
        require(!d.removed&&!g.room.pieces[0].gone&&!f.kills,"Bad impact accounting");
    }
    // Capture the trait once at release. Both an expiry mid-flight and a
    // subsequent activation must leave delayed damage unchanged.
    for(int id=0;id<heroes;id++)for(int attack=0;attack<4;attack++){
        auto camera=g.fixedTarget(2,id,attack==2);
        m.pose.charge=attack==1?1.f:0.f;
        d.empowered=true;
        if(attack==3)d.ultimate(id,camera,m.pose,1,m.radius);
        else d.attack(id,attack==2,camera,m.pose,1,m.radius);
        d.empowered=false;
        for(int step=0;step<130;++step)d.step(dt);
        constexpr int base[]={20,60,30,120};
        const int expected=roster[id].classId==0?base[attack]*3/2:base[attack];
        if(f.maxHP-f.actors[ant].hp!=expected)std::fprintf(stderr,"%s attack %d dealt %d instead of %d with trait enabled\n", roster[id].name,attack,f.maxHP-f.actors[ant].hp,expected);
        require(f.maxHP-f.actors[ant].hp==expected,"Trait damage was lost, duplicated or leaked between classes");
    }
    g.fixedTarget(2,0,false);
    f.actors[ant].feet.y=.0059f;
    Camera wide{{-.05f,0,f.center(ant).z},{0,-1,0},Z,X};
    d.attack(0,false,wide,m.pose,1,m.radius);
    require(f.actors[ant].hp==f.maxHP,"Base ray hit outside targeting tolerance");
    d.empowered=true;d.attack(0,false,wide,m.pose,1,m.radius);
    require(f.actors[ant].hp==f.maxHP-30,"Wider targeting ray missed");
    g.fixedTarget(2,0,false);
    f.actors[ant].feet.x=.24f;
    d.ultimate(0,wide,m.pose,1,m.radius);
    require(f.actors[ant].hp==f.maxHP,"Base shockwave exceeded range");
    d.empowered=true;d.ultimate(0,wide,m.pose,1,m.radius);
    require(f.actors[ant].hp<f.maxHP,"Trait did not extend shockwave range");
    std::set<uint64_t> traits;
    for(int cls=0;cls<classCount;cls++){
        g.fixedTarget(1,classMember(cls,0),false);
        const int prior=d.impactCount;
        d.traitEffect(cls,m.pose.center,1,{.5f,.7f,1.f});
        uint64_t hash=1469598103934665603ull;
        require(!d.parts.empty(),"Missing trait effect");
        for(int tick=0;tick<tickRate;tick++){if(tick%8==0)sample(hash,d);d.step(dt);}
        require(traits.insert(hash).second,"Trait effect duplicated");
        require(d.parts.empty()&&d.impactCount==prior&&f.actors[ant].hp==f.maxHP,
                "Trait effect applied damage or failed to expire");
    }
    // Five overlapping drill casts and an independent scatter fan must
    // retain separate damage budgets, even in the same frame.
    Camera c=g.fixedTarget(2,5,false);
    for(int cast=0;cast<5;++cast){
        d.attack(5,false,c,m.pose,1,m.radius);
        if(!cast)d.attack(1,true,c,m.pose,1,m.radius);
        for(int t=0;t<primaryTicks;++t)d.step(dt);
    }
    for(int t=0;t<tickRate;++t)d.step(dt);
    require(f.actors[ant].hp==f.maxHP-5*20-30,"Overlapping casts lost or duplicated damage");
    // A second tap still deals damage without restarting stagger. In
    // particular a 100 ms trigger interval must not loop the hurt animation.
    c=g.fixedTarget(1,0,false);
    auto& target=f.actors[ant];
    d.attack(0,false,c,m.pose,1,m.radius);
    for(int t=0;t<primaryTicks;++t){d.step(dt);f.step(dt,1);}
    require(target.state==Critter::Hurt&&target.age>0,"Initial stagger was never triggered");
    const float age=target.age;
    d.attack(0,false,c,m.pose,1,m.radius);
    require(target.age==age&&target.hp==f.maxHP-40,"Rapid taps reset stagger or lost damage");
    // Simultaneous kills should be counted once each. No visual shockwave
    // echo may resurrect damage against a new occupant of the original spot.
    g.start(2,19);
    for(int i=0;i<speciesCount;++i)f.actors[i].feet={.7f,.7f,.001f};
    for(int i=0;i<2;++i){
        f.actors[i].feet={.085f,(i?1:-1)*.025f,.000036f};
        f.actors[i].hp=120;
    }
    d.ultimate(4,c,m.pose,1,m.radius);
    require(f.kills==2,"Shockwave failed to count two kills");
    f.actors[2].feet=f.actors[1].feet;
    for(int t=0;t<tickRate;++t)d.step(dt);
    require(f.kills==2&&f.actors[2].hp==f.maxHP,"Shockwave echo dealt damage");

    // A protected wall must block the actual ultimate, not only test blasts.
    Room covered=floorArena();
    covered.pos.insert(covered.pos.end(),{{.05f,-1,0},{.05f,1,0},{.05f,1,1},{.05f,-1,1}});
    covered.idx.insert(covered.idx.end(),{4,5,6,4,6,7});
    covered.pieces.push_back({{.05f,-1,0},{.05f,1,1},{.8f,.8f,.8f},1,1,6,6});
    Motion cm(covered);cm.teleport(Z*cm.radius);
    Fauna cf(cm);cf.start(2,13);
    Damage cd(covered);cd.motion=&cm;cd.fauna=&cf;
    cf.actors[ant].feet={.08f,0,.000036f};
    for(int id=0;id<heroes;id++){
        cd.ultimate(id,c,cm.pose,1,cm.radius);
        require(cf.actors[ant].hp==cf.maxHP,"Ultimate leaked through solid cover");
    }
    std::printf("PASS: %d heroes, %d standard and %d trait damage checks, %zu skill and %zu trait geometries, overlapping casts, stagger, simultaneous kills and cover\n",
        heroes,heroes*5,heroes*4,signatures.size(),traits.size());
}
