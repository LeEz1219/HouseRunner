// Fixed-step Survival checks. Use a protected floor so these tests exercise
// the live gameplay paths without requiring an OpenGL device or a bot.
#include "../src/game.hpp"
#include "combat_fixture.hpp"
#include <memory>

namespace {
using combat::dt;
using combat::require;
void step(Game& g,int ticks=1){
    for(int i=0;i<ticks;i++)g.tick(dt,0,0,false);
}
void start(Game& g,int tier){
    g.prefs.cycle.seconds.fill(CycleSettings::minSeconds);
    g.beginRun(true,tier,311);
    g.m.teleport(combat::Z*g.m.radius);
    auto& f=g.fauna;
    f.previous=g.m.pose.center;
    for(auto& a:f.actors){a={};a.state=Critter::Down;}
}
Critter& place(Fauna& f,int i,V at){
    auto& a=f.actors[i];
    a={};a.spawned=true;a.hp=f.maxHP;
    a.home=a.feet=at;
    f.enter(i,Critter::Rest);
    return a;
}
void windup(Fauna& f){
    auto& a=place(f,0,{.007f,0,.000036f});
    f.enter(0,Critter::Attack);
    a.age=wildlife[0].windup-dt*.5f;
}
void opening(Game& g,int tier){
    start(g,tier);
    auto& f=g.fauna;
    auto& p=f.pace;
    const float daylight=g.run.clock.seconds[0],wake=p.wake;
    require(p.live&&p.age==0&&f.grace>0&&f.grace<p.ramp&&p.ramp<=daylight,
            "Opening protection or ramp does not fit a short day");
    require(wake>0&&wake<1&&p.nextWave>0,"Missing warmup");
    f.alarm(g.m.pose.center);
    windup(f);
    step(g);
    require(f.health==100&&f.grace>0&&!p.stats.hits&&!p.stats.dispatches,
            "Noise, bite or wave breached opening protection");
    f.actors[0]={};f.actors[0].state=Critter::Down;
    f.health=42;f.lastHit=0;
    step(g,int(p.ramp*tickRate*.5f));
    require(wake<p.wake&&p.wake<1,"No intermediate wake value");
    step(g,g.run.afternoonAt()-int(g.run.ticks));
    require(p.wake==1&&p.light==1&&f.grace==0&&f.health==42&&p.stats.healing==0,
            "Compressed clock lost its ramp or Survival regenerated HP");
    step(g,g.run.nightAt()-int(g.run.ticks));
    require(p.light==2&&p.nextWave>p.age,"Night opened with an instant wave");
    f.guarded=true;
    windup(f);step(g);
    const int bite=f.biteDamage(0);
    require(f.health==42&&p.stats.prevented==bite&&!p.stats.hits,"Guard did not absorb bite");
    f.guarded=false;windup(f);step(g);
    require(f.health==42-bite&&p.stats.hits==1&&p.stats.damage[2]==bite&&
            !p.stats.damage[0]&&!p.stats.damage[1],"Damage was not attributed to night");
}
void recovery(Game& g,int tier){
    start(g,tier);
    auto& f=g.fauna;
    auto& p=f.pace;
    const auto& profile=balance::levels[tier];
    require(g.equip(0,100,100,true),"Cannot equip Cindercrest");
    f.health=35;
    g.useTrait();
    require(g.traitCooldown>0&&g.traitLeft>0,"Trait failed to arm");
    auto& s=g.run.skills;
    s.primary=primaryTicks;s.secondary=secondaryTicks;s.depleted=true;s.fuel=0;
    place(f,0,{.04f,0,.000036f}).hp=1;
    place(f,2,{-.04f,0,.000036f}).hp=1;
    g.ultimate();
    const int earned=std::min(65,2*profile.killHeal);
    require(f.kills==2&&f.health==35+earned&&p.stats.healing==earned,
            "Multi-kill healing did not match profile");
    require(!s.primary&&!s.secondary&&!s.ultimate&&!s.depleted&&s.fuel==s.capacity&&
            !g.traitCooldown&&g.traitLeft>0,"Kill did not restore skills, trait and fuel");
    step(g);
    require(f.health==35+earned&&f.kills==2,"Delayed effects counted the same kill twice");

    // Cross a real midnight-to-dawn tick with one injured hunter and one
    // healthy survivor. Pick the first HP increase from the tuning function.
    int day=2;
    while(day<100&&balance::hp(f.maxHP,day)==f.maxHP)++day;
    const int maximum=balance::hp(f.maxHP,day);
    require(maximum>f.maxHP,"No escalation of monster health");
    auto& hurt=place(f,3,{.45f,0,.000036f});hurt.hp=19;
    f.enter(3,Critter::Chase);hurt.seen=1;hurt.visible=true;
    auto& whole=place(f,6,{-.50f,0,.000036f});
    f.director.pressure=1;
    // Let both death clips finish. Without its shelf the ant's nest
    // lands beside the player, so only the silverfish may return at once.
    for(int i:{0,2})f.actors[i].age=f.actors[i].delay;
    g.run.ticks=(day-1)*g.run.dayTicks()-1;g.survivalLight();
    step(g);
    const int dawnHP=std::min(100,35+earned+profile.dawnHeal);
    require(f.day==day&&p.light==0&&f.grace>0&&f.health==dawnHP&&p.stats.healing==dawnHP-35,
            "Dawn recovery did not match profile");
    require(f.maxHP==maximum&&whole.hp==maximum&&hurt.hp==19&&f.actors[2].hp==maximum&&
            !f.actors[0].hp&&f.actors[0].returning&&
            !f.actors[1].spawned,"Dawn changed damage or revived an unassigned slot");
    require(hurt.state!=Critter::Chase&&!hurt.visible&&hurt.seen<=0&&f.director.pressure<.1f,
            "Hunter retained a chase across dawn");
    step(g);
    require(f.health==dawnHP,"Dawn paid twice");
    const int before=p.stats.healing;
    f.heal(100,true);f.heal(35,true);
    require(f.health==dawnHP+p.dailyTraitHP&&p.stats.healing-before==p.dailyTraitHP&&
            p.stats.traitHealing==p.dailyTraitHP&&!p.traitHP,"Exceeded daily trait allowance");
    f.morning(30);f.health=97;f.heal(35,true);
    require(f.health==100&&p.traitHP==p.dailyTraitHP-3&&p.stats.traitHealing==p.dailyTraitHP+3,
            "Overheal counted as recovered HP or allowance failed to reset");
    f.health=0;f.heal(10);
    require(!f.health,"Healing resurrected a defeated player");
}
void reports(Game& g,int tier){
    start(g,tier);
    auto& f=g.fauna;
    auto& p=f.pace;
    auto& scout=place(f,11,{.72f,0,.08f});
    const auto& profile=balance::levels[tier];
    f.updatePacing(0,p.ramp);
    p.nextWave=p.age+profile.quiet+1;
    p.quiet=profile.quiet*p.tempo;
    f.pressureWave(dt,0,true);
    require(!p.quiet&&!p.stats.dispatches,"Near miss failed to reset quiet time");
    p.quiet=profile.quiet*p.tempo;
    f.pressureWave(dt,2,false);
    f.director.pressure=1;f.pressureWave(dt,0,false);
    require(!p.stats.dispatches,"Already intense encounter received reinforcements");
    f.director.pressure=0;f.pressureWave(dt,0,false);
    require(p.stats.dispatches==1&&scout.state==Critter::Search&&scout.report>0&&
            !scout.visible&&!scout.heard&&scout.seen<=0&&len(scout.clue-g.m.pose.center)>.001f,
            "Quiet run did not produce an approximate search-only lead");
    require(p.nextLead>p.age,"Missing lead cooldown");
}
void refill(Game& g,int tier){
    start(g,tier);
    auto& f=g.fauna;
    auto& p=f.pace;
    f.updatePacing(2,float(g.run.nightAt())/tickRate);
    auto wave=[&]{
        p.nextLead=p.nextWave=p.age;
        f.pressureWave(dt,0,false);
        require(p.nextWave>p.age,"No cooldown after wave");
    };
    constexpr int nest=32;
    auto& fallen=place(f,nest,wildlife[nest].home);
    fallen.hp=0;f.enter(nest,Critter::Down);
    auto& camera=g.m.camera;
    camera.eye=g.m.pose.center;
    const V facing=unit(wildlife[nest].home-camera.eye);
    camera.forward=-facing;
    wave();require(!fallen.hp,"Reused a corpse before the death clip ended");
    fallen.age=fallen.delay;
    camera.forward=facing;
    wave();require(!fallen.hp,"Refilled a visible nest");
    camera.forward=-facing;
    camera.eye=g.m.pose.center=wildlife[nest].home-facing*.1f;
    wave();require(!fallen.hp,"Refilled a nearby nest");
    camera.eye=g.m.pose.center=combat::Z*g.m.radius;
    wave();
    require(fallen.hp==f.maxHP&&len(fallen.feet-wildlife[nest].home)<.0001f&&
            fallen.state==Critter::Search&&fallen.report>0,"Off-screen nest did not supply a searcher");
    const V survivor=fallen.feet+combat::X*.05f;fallen.feet=survivor;fallen.hp=7;
    wave();
    require(fallen.hp==7&&len(fallen.feet-survivor)<.0001f,"Wave replaced an active hunter");
    for(int i=0;i<speciesCount;i++)if(i!=nest)
        require(!f.actors[i].spawned&&!f.actors[i].hp,"Wave added a new species");
}
// Dawn restores every fallen member, but none of them may pop into view.
void dawnReturn(Game& g,int tier){
    start(g,tier);
    auto& f=g.fauna;
    auto& camera=g.m.camera;
    constexpr int nest=32;
    const V home=wildlife[nest].home,post=combat::Z*g.m.radius,facing=unit(home-post);
    auto wait=[&](float seconds){for(int i=0;i<int(seconds*tickRate);++i)f.step(dt,0);};
    auto fall=[&](bool watched){
        auto& a=place(f,nest,home);
        a.hp=0;f.enter(nest,Critter::Down);a.age=a.delay;
        camera.eye=g.m.pose.center=post;
        camera.forward=watched?facing:-facing;
        return &a;
    };
    auto* a=fall(false);
    f.dawn();require(a->hp==f.maxHP&&!a->returning,"Dawn did not restore an unseen animal at once");
    a=fall(true);
    f.dawn();wait(2);require(!a->hp&&a->returning,"Dawn restored an animal in plain view");
    camera.forward=-facing;
    wait(.15f);require(a->hp==f.maxHP&&!a->returning,"Animal did not return after the player looked away");
    a=fall(false);
    camera.eye=g.m.pose.center=home-facing*.1f;
    f.dawn();wait(1);require(!a->hp,"Dawn restored an animal beside the player");
    camera.eye=g.m.pose.center=post;
    wait(.15f);require(a->hp==f.maxHP,"Animal did not return after the player moved off");
    a=fall(false);a->age=0;
    f.dawn();require(!a->hp,"Dawn cut a death clip short");
    wait(a->delay+.15f);require(a->hp==f.maxHP,"Animal did not return after its death clip");
}
// The corner of a 3440 x 1440 view at night is 62.4 degrees off centre.
void wideView(Game& g,int tier){
    start(g,tier);
    auto& f=g.fauna;
    auto& p=f.pace;
    auto& camera=g.m.camera;
    constexpr int nest=32;
    f.updatePacing(2,float(g.run.nightAt())/tickRate);
    camera.eye=g.m.pose.center;
    const V to=unit(wildlife[nest].home-camera.eye),side=unit(cross(to,combat::Z));
    for(float degrees:{56.f,60.f,62.f,66.f}){
        auto& a=place(f,nest,wildlife[nest].home);
        a.hp=0;f.enter(nest,Critter::Down);a.age=a.delay;
        const float angle=degrees*.01745329252f;
        camera.forward=to*std::cos(angle)+side*std::sin(angle);
        p.nextLead=p.nextWave=p.age;
        f.pressureWave(dt,0,false);
        require((a.hp>0)==(degrees>63),"Refill ignored the edge of an ultrawide view");
    }
}
void limits(int tier){
    balance::Pacing late,far;
    late.morning(1000,tier,CycleSettings::defaults[0]);
    far.morning(100000,tier,CycleSettings::defaults[0]);
    require(late.bite==far.bite&&late.speed==far.speed&&late.join==far.join&&late.join<=1&&
            late.tempo==far.tempo&&late.tempo>0&&late.group==far.group&&late.group<=Fauna::tierCount(tier)&&
            balance::hp(Fauna::tierHP(tier),1000)==balance::hp(Fauna::tierHP(tier),100000),
            "Runaway late-day scaling");
}
}
int main()try{
    Renderer r;r.room=combat::floorArena();
    auto state=std::make_unique<Game>(r);
    for(int tier:{1,0,2}){
        opening(*state,tier);recovery(*state,tier);reports(*state,tier);refill(*state,tier);
        dawnReturn(*state,tier);wideView(*state,tier);limits(tier);
    }
    state->beginRun(false,1,311);
    require(!state->fauna.pace.live&&!state->fauna.pace.stats.dispatches,"Survival pressure leaked into Exploration");
    std::puts("PASS three tiers, short-day ramp, bite attribution, kill and dawn recovery, trait refresh, search-only leads, unseen dawn returns, ultrawide and safe nest refill and late-day caps");
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"FAIL %s\n",e.what());return 1;}
