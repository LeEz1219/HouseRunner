#pragma once
#include <algorithm>
#include <cmath>

// Survival only. Distances are in metres, times in simulation seconds.
// No changes to character damage, weapon recovery, hit budgets or fuel.
namespace balance {
struct Profile {
    int killHeal,dawnHeal;
    float bite,senses,speed,join,quiet,daySweep,nightSweep;
    int group;
};
extern const Profile levels[3]; // Tuning table in fauna.cpp
inline int hp(int base,int day){
    // A staircase rather than simultaneous damage breakpoints every morning.
    // Multiply it out. Some products land exactly halfway between two values,
    // where the last bit of pow would decide the HP.
    double growth=1;
    for(int step=std::min(32,(day-1)/3);step>0;--step)growth*=1.05;
    return int(std::lround(base*growth));
}
struct Pacing {
    static constexpr int dailyTraitHP=35;
    int traitHP=dailyTraitHP;
    bool live=false;
    int light=0;
    float age=0, ramp=0, wake=1;
    float nextWave=0, nextLead=0, relief=0, quiet=0, longestQuiet=0;
    float bite=1,speed=1,senses=1,join=0,tempo=1;
    int group=0;
    double sinceContact=0;
    struct Stats {
        int remoteCalls=0,remoteOrders=0,unsensedCalls=0;
        int routes=0,replans=0,reroutes=0;
        double reliefSeconds=0,searchSeconds=0,contactSeconds=0,longGap=0;
        float peakMenace=0;
        int damage[3]{},healing=0,traitHealing=0,prevented=0;
        int hunts=0,attacks=0,hits=0,dispatches=0;
    } stats;
    void morning(int day,int tier,int daylight){
        const auto& p=levels[tier];
        const int n=day-1;
        const bool first=day==1;
        const float protect=std::min(first?30.f:35.f,daylight*.3f);
        ramp=std::min(first?240.f:55.f,daylight*.80f);
        traitHP=dailyTraitHP;
        age=0;light=0;wake=first?.40f:1.f;
        bite=p.bite*std::min(2.5f,1.f+.08f*n);
        speed=p.speed*std::min(1.15f,1.f+.01f*n);
        senses=p.senses;
        join=std::min(.95f,p.join*(1.f+.05f*n));
        tempo=std::max(.48f,1.f-.05f*n);
        group=std::min(7,p.group+n/2);
        relief=protect;quiet=0;nextWave=ramp;nextLead=protect;
    }
};
}
