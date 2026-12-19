// Exercise live movement packets, evidence priority and pacing transitions
// independently of a GPU, a particular nest shuffle or pathfinding luck.
#include "../src/game.hpp"
#include "combat_fixture.hpp"
#include "room_fixture.hpp"
#include <memory>

namespace {
using combat::dt;
using combat::require;
using C=Critter;
Critter& scout(Fauna& f,int i,float x){
    auto& a=f.actors[i];
    a={};a.spawned=true;a.hp=f.maxHP;a.home=a.feet={x,.14f,.07f};
    f.enter(i,C::Rest);
    return a;
}
void begin(Game& g,int tier){
    g.beginRun(true,tier,137);
    auto& f=g.fauna;
    g.m.teleport(combat::Z*g.m.radius);
    f.previous=g.m.pose.center;f.director.anchor=f.previous;
    for(auto& a:f.actors){a={};a.state=C::Down;}
    scout(f,11,.79f); // housefly, well outside its own sensing range
    f.updatePacing(0,f.pace.relief);
    f.director.pulse=0;
}
void walk(Fauna& f){
    f.m.pose.center.x+=.001f;
    f.step(dt,0);
}
}
struct DirectorFixture {
static void remote(Game& g,int tier){
    begin(g,tier);
    auto& f=g.fauna;auto& d=f.director;auto& a=f.actors[11];auto& s=f.pace.stats;
    f.grace=.02f;walk(f);f.grace=0;
    f.cloaked=true;walk(f);f.cloaked=false;
    require(!d.pulses&&!s.remoteCalls,"Grace or veil leaked a report");
    walk(f);
    require(s.remoteCalls==1&&s.unsensedCalls==1&&s.remoteOrders==1&&d.hasSector&&
            a.assigned&&a.report>0&&a.revision==1&&a.state==C::Search,
            "Successful movement failed to reach a remote investigator");
    require(!a.visible&&!a.heard&&a.seen<=0&&!s.hunts&&len(a.goal-f.m.pose.center)>.01f,
            "A radio-only job provided a target lock");
    const float slow[]={3,5,7},fast[]={3,1.8f,1};
    const float fraction=f.pace.age/f.pace.ramp;
    require(std::abs(d.pulse-(slow[tier]+fraction*(fast[tier]-slow[tier])))<.001f,
            "Early report cooldown");
    const V prior=a.clue;
    walk(f);require(d.pulses==1,"Movement cooldown ignored");
    d.pulse=0;f.step(dt,0);
    require(d.pulses==1&&s.remoteCalls==1,"Stationary player issued a fresh movement report");
    f.updatePacing(0,f.pace.ramp);
    f.pace.nextWave=f.pace.age+10;
    a.path.failures=1;
    f.m.pose.center.x=-.34f;f.previous=f.m.pose.center;
    walk(f);
    require(a.revision==2&&len(prior-a.clue)>.14f&&a.path.failures==1&&
            d.pulses==2&&std::abs(d.pulse-fast[tier])<.001f,
            "Failure history, packet update or full-speed report cooldown");
    // Failures release a radio-only order. Another scout can take the job
    // from the stored sector without a fresh report or player movement.
    f.stalled(11);f.stalled(11);
    require(!a.assigned&&a.state==C::Return&&a.excluded>0&&s.reroutes==1&&d.needsScout,
            "Stalled assignment not released");
    auto& replacement=scout(f,12,.70f);
    d.nextRetry=0;f.pace.quiet=5;
    auto sector=d.sector;
    f.pressureWave(dt,0,false);
    require(replacement.assigned&&!a.assigned&&d.pulses==2&&len(d.sector-sector)<.0001f,
            "Retry did not reuse the last area");
    replacement.heard=true;replacement.assigned=false;replacement.report=0;
    replacement.seen=1;replacement.goal={.11f,0,0};
    f.broadcast({-.6f,0,0},3,false);
    require(!replacement.assigned&&replacement.goal.x==.11f&&replacement.seen==1,
            "Broadcast displaced local evidence");
}
static void pressure(Game& g){
    begin(g,1);auto& f=g.fauna;auto& d=f.director;
    auto& scoutA=f.actors[11];
    f.broadcast({.2f,0,0},1,false);
    for(int j=0;j<12;++j)f.assess(.2f,0,false);
    require(scoutA.assigned&&d.menace==0&&!d.backstage,"A remote job raised menace");
    auto& hunter=scout(f,0,.03f);f.enter(0,C::Attack);hunter.visible=true;
    f.lastHit=1;
    for(int j=0;j<4;++j)f.assess(.2f,1,true);
    require(d.backstage&&d.withdrawals==1&&scoutA.withdraw>0&&hunter.state==C::Attack&&
            f.pace.sinceContact==0,"Did not withdraw only remote support at high menace");
    const auto n=f.pace.stats.remoteCalls;
    f.broadcast({},2,false);
    require(f.pace.stats.remoteCalls==n,"Reinforced during recovery");
    f.lastHit=0;hunter.visible=false;f.enter(0,C::Return);
    for(int j=0;j<11;++j)f.assess(.2f,0,false);
    require(d.backstage&&d.menace<26,"Recovery hold ended too early");
    for(int j=0;j<7;++j)f.assess(.2f,0,false);
    require(!d.backstage&&d.relax>0&&f.pace.stats.reliefSeconds>2.8,
            "Did not ease out of recovery");
    g.command("director on");require(g.directorHud,"Cannot enable panel");
    g.command("director off");require(!g.directorHud,"Cannot hide panel");
    g.beginRun(false,1,137);
    require(!f.pace.live&&!f.director.hasSector&&!f.pace.stats.remoteOrders,
            "Survival assignments leaked across restart");
}

// One successful step and then silence. Start with solid cover separating
// the animal and player in the actual apartment. Smoke-test the complete
// path from a movement packet through traversal to local sight and impact.
static void acrossRooms(){
    Room room=loadRoom();
    Motion m(room);
    Fauna f(m);
    int journeys=0;
    float longest=0;
    for(int id:{11,15,16})for(int destination=0;destination<9;++destination){
        const bool flies=airborne(id);
        // Mice cannot jump onto the table or the desk from the floor.
        if(!flies&&(destination==1||destination==4))continue;
        m.travel(destination>=7?0:8);
        const V start=m.pose.center;
        m.travel(destination);
        f.start(1,211);f.morning(300);f.updatePacing(0,100);
        f.director.pulse=0;
        for(auto& a:f.actors){a={};a.state=C::Down;}
        auto& a=f.actors[id];
        a.hp=f.maxHP;a.spawned=true;a.feet=start;
        a.feet.z+=flies?.08f:.000036f-m.radius;
        a.home=a.feet;a.turn=1;f.enter(id,C::Rest);
        require(f.blocked(f.center(id),m.pose.center),"Test must start behind cover");
        m.pose.center.x+=.001f;
        int ticks=0;bool seen=false;
        const auto& stats=f.pace.stats;
        while(!stats.hits&&ticks<45*tickRate){
            f.updatePacing(0,100+ticks*dt);
            f.step(dt,0);
            if(!ticks)require(a.assigned&&a.state==C::Search&&stats.unsensedCalls==1&&
                              !a.visible&&!a.heard,"No initial unsensed search");
            seen|=a.visible;
            require(seen||(!stats.hunts&&!stats.attacks&&!stats.hits),"Chase or attack without sight");
            ++ticks;
        }
        require(stats.routes>0&&stats.hits==1&&f.director.pulses==1,
                "A single movement cue and follow-up sweeps did not lead to a physical hit");
        longest=std::max(longest,ticks*dt);++journeys;
    }
    std::printf("PASS %d occluded crossings at 120 Hz, one movement report, longest time to hit %.2f s\n",journeys,longest);
}
};
int main(){
    Renderer r;r.room=combat::floorArena();
    auto g=std::make_unique<Game>(r);
    for(int tier=0;tier<3;++tier)DirectorFixture::remote(*g,tier);
    DirectorFixture::pressure(*g);
    DirectorFixture::acrossRooms();
    std::puts("PASS unsensed movement, radio schedule, stationary silence, cloak, retasking, retries, local evidence, menace, withdrawal, reset and overlay");
}
