#pragma once

#include "../src/damage.hpp"
#include "../src/fauna.hpp"
#include "../src/roster.hpp"
#include "../src/session.hpp"
#include <stdexcept>

// A protected floor permits repeated volleys from every hero. The damage
// system still runs terrain queries, timed projectiles and fragment effects.
namespace combat {
constexpr V X{1,0,0},Z{0,0,1};
constexpr float dt=1.f/tickRate;
constexpr int heroes=std::size(roster);
constexpr int ant=0;
inline void require(bool condition,const char* message){
    if(!condition)throw std::runtime_error(message);
}
inline Room floorArena(){
    Room room;
    room.pos={{-1,-1,0},{1,-1,0},{1,1,0},{-1,1,0}};
    room.idx={0,1,2,0,2,3};
    room.pieces.push_back({{-1,-1,0},{1,1,0},{.6f,.6f,.6f},0,1,0,6});
    return room;
}
struct Arena {
    Room room=floorArena();
    Motion m{room};
    Fauna f{m};
    Damage d{room};
    Arena(){
        m.teleport(Z*m.radius);
        d.motion=&m;
        d.fauna=&f;
    }
    void start(int tier,uint32_t seed) {
        d.repair();
        m.teleport(Z*m.radius);
        m.pose.facing=X;
        f.start(tier,seed);
        int alive=0;
        for(const auto& a:f.actors)if(a.hp>0){
            require(a.hp==120+40*tier,"Unexpected starting HP");
            ++alive;
        }
        require(alive==10+15*tier,"Unexpected population size");
    }
    void isolate(int target,float range){
        for(int i=0;i<speciesCount;++i){
            auto& a=f.actors[i];
            if(i!=target){
                a.hp=0;
                a.spawned=false;
                f.enter(i,Critter::Down);
                a.age=a.delay;
                continue;
            }
            require(a.hp==f.maxHP&&a.spawned,"Selected animal was never spawned");
            a.yaw=3.14159265f;
            a.home=a.feet={range,0,airborne(i)?.046f:.000036f};
            a.sense=0;
            f.enter(i,Critter::Rest);
        }
        f.grace=0;
    }
    Camera aimAt(V target){
        const V facing=unit({target.x,target.y,0},X);
        const V eye=m.pose.center-facing*.035f+Z*.01155f;
        const V forward=unit(target-eye),right=unit(cross(facing,Z));
        m.pose.facing=facing;
        return {eye,right,cross(right,forward),forward};
    }
    Camera fixedTarget(int tier,int hero,bool secondary){
        // Ring, arc and cross attacks each have a different damage footprint.
        // Place the stationary subject in a full-strength patch of that skill.
        constexpr float range[]={.082f,.095f,.073f,.064f,.075f,.032f,.024f,.082f,.092f,.118f};
        const float centre=hero<int(std::size(range))?range[hero]:.08f;
        for(unsigned seed=1;seed<=100;++seed){
            start(tier,seed);
            if(f.actors[ant].hp>0)break;
        }
        isolate(ant,secondary?centre:.12f);
        const Camera c=aimAt(f.center(ant));
        require(d.targetRay(c.eye,c.forward,1).foe==ant,"Failed to aim at target");
        return c;
    }
};
}
