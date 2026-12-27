// Play the simulation with nothing around it. This program links to the
// simulation library alone: no window, picture, sound, settings or screens.
#include "combat_fixture.hpp"
#include "../src/world.hpp"
#include <cstdio>
#include <memory>
#include <vector>

using combat::require;
namespace {
struct Reporter final : World {
    using World::World;
    std::vector<Signal> heard;
    float charge=-1;
    int count(Signal::Kind kind)const{
        int n=0;
        for(const auto& s:heard)n+=s.kind==kind;
        return n;
    }
    const Signal& last(Signal::Kind kind)const{
        const Signal* found=nullptr;
        for(const auto& s:heard)if(s.kind==kind)found=&s;
        require(found,"An expected signal never came");
        return *found;
    }
protected:
    void on(const Signal& s)override{
        heard.push_back(s);
        if(s.kind==Signal::Attack)charge=m.pose.charge;
    }
};
void run(World& w,int ticks){
    for(int i=0;i<ticks&&!w.over;++i)w.step(combat::dt,0,0,false);
}

// A listener must not change the outcome, so the lab and the game agree.
void sameWithoutListener(){
    Room quietRoom=combat::floorArena(),loudRoom=combat::floorArena();
    auto quiet=std::make_unique<World>(quietRoom);
    auto loud=std::make_unique<Reporter>(loudRoom);
    for(World* w:{quiet.get(),static_cast<World*>(loud.get())}){
        w->start(true,2,311,{});
        for(int i=0;i<40*tickRate&&!w->over;++i){
            const unsigned ms=unsigned(i*1000/tickRate);
            if(i%90==0)w->primary(1,true);
            if(i%90==50)w->primary(1,false);
            if(i%400==200)w->secondary();
            if(i==5*tickRate)w->useTrait();
            if(i==9*tickRate)w->ultimate();
            if(i%700==300||i%700==318)w->jumpKey(true,ms);
            if(i%700==308||i%700==400)w->jumpKey(false,ms);
            w->m.look(.01f,0);
            w->step(combat::dt,1,i%240<120?1.f:-1.f,i%480<200);
        }
    }
    const World& a=*quiet;
    const World& b=*loud;
    require(a.run.ticks==b.run.ticks&&a.over==b.over&&a.fauna.health==b.fauna.health&&
            a.fauna.kills==b.fauna.kills&&a.d.serial==b.d.serial&&a.d.impactCount==b.d.impactCount&&
            a.run.skills.fuel==b.run.skills.fuel,"A listener changed the run");
    require(len(a.m.pose.center-b.m.pose.center)==0,"A listener moved the player");
    for(int i=0;i<speciesCount;++i)
        require(a.fauna.actors[i].hp==b.fauna.actors[i].hp&&
                len(a.fauna.actors[i].feet-b.fauna.actors[i].feet)==0,"A listener moved an animal");
    require(loud->count(Signal::Step)==int(b.run.ticks),"Every step must be reported once");
    require(loud->count(Signal::Attack)>5&&loud->count(Signal::Jump)&&
            loud->count(Signal::Ultimate)==1&&loud->count(Signal::Trait)==1,"The run used too few controls");
}

void attacks(Reporter& w){
    w.start(true,1,311,{});w.fauna.grace=1e6f;
    w.primary(1,true);run(w,3*tickRate);
    require(!w.count(Signal::Attack)&&w.charging,"A held shot must wait");
    // The second button keeps the shot until both are up.
    w.primary(2,true);w.primary(1,false);
    require(!w.count(Signal::Attack),"The shot left while a button was down");
    w.primary(2,false);
    require(w.count(Signal::Attack)==1&&!w.last(Signal::Attack).value&&w.charge==1,
            "The charge must still be readable when the shot is reported");
    require(w.m.pose.charge==0&&!w.heavy,"The shot must spend its charge");
    w.secondary();
    require(w.count(Signal::Attack)==2&&w.last(Signal::Attack).value&&w.heavy,"Secondary report");
    w.secondary();
    require(w.count(Signal::Attack)==2,"Recovery was ignored");
}

void clockAndLight(Reporter& w){
    w.heard.clear();
    CycleSettings brief{};brief.seconds[0]=brief.seconds[1]=brief.seconds[2]=30;
    require(brief.valid(),"Invalid test clock");
    w.start(true,0,311,brief);w.fauna.grace=1e6f;w.heard.clear();
    for(int i=0;i<90*tickRate;++i){w.fauna.health=100;w.step(combat::dt,0,0,false);}
    int changes=0;
    for(const auto& s:w.heard)changes+=s.kind==Signal::Light&&s.value;
    require(changes==3,"One report per phase change");
    require(w.count(Signal::Day)==1&&w.mode==0&&w.fauna.day==2,"Dawn report");
}

void bodies(Reporter& w){
    w.start(false,1,311,{});w.heard.clear();
    require(w.equip(3,120,100)&&w.hero==3&&w.bodySize==120&&!w.standardBody(),"Body change");
    require(!w.equip(heroCount,100,100)&&!w.equip(0,49,100)&&!w.equip(0,100,126),"Limits");
    require(w.hero==3&&w.bodySize==120&&w.hitbox==100,"A refused body must change nothing");
    require(w.equip(0,100,100)&&w.standardBody(),"Default body");
}

void defeats(Reporter& w){
    w.start(true,1,311,{});w.heard.clear();
    w.fauna.health=0;
    require(!w.step(combat::dt,0,0,false)&&w.over,"A Survival defeat must end the run");
    require(w.count(Signal::Defeat)==1&&!w.count(Signal::Travel),"Survival defeat report");
    w.start(false,1,311,{});
    require(!w.over,"A new run must clear the defeat");
    w.heard.clear();w.fauna.health=0;w.fauna.slayer=-1;
    require(!w.step(combat::dt,0,0,false)&&!w.over,"Exploration goes on after a defeat");
    require(w.heard.back().kind==Signal::Downed&&w.heard.back().value==-1&&
            w.count(Signal::Travel)==1&&w.fauna.health>0,"The return must be complete when it is reported");
    require(w.step(combat::dt,0,0,false),"A standing player must be reported as standing");
}
}

int main(){
    sameWithoutListener();
    Room room=combat::floorArena();
    auto w=std::make_unique<Reporter>(room);
    attacks(*w);clockAndLight(*w);bodies(*w);defeats(*w);
    std::puts("World passed without a renderer, sound or settings");
}
