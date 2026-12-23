// Exercise the real input, session, damage, movement and AI paths without
// opening a window. A closed block on the combat floor gives reproducible
// occlusion and lets the entire player sphere fit *inside* solid geometry.
#include "../src/game.hpp"
#include "combat_fixture.hpp"
#include "room_fixture.hpp"
#include <memory>

namespace {
using combat::dt;
constexpr float front=.04f,back=.11f;
Room arena(){
    Room r=combat::floorArena();
    V a{front,-.1f,-.02f},b{back,.1f,.22f};
    r.pieces.push_back({a,b,{},1,0,int(r.idx.size()),36});
    auto base=unsigned(r.pos.size());
    for(int n=0;n<8;n++)r.pos.push_back({n&1?b.x:a.x,n&2?b.y:a.y,n&4?b.z:a.z});
    for(int n:{0,2,3,0,3,1, 4,5,7,4,7,6, 0,4,6,0,6,2,
               1,3,7,1,7,5, 0,1,5,0,5,4, 2,6,7,2,7,3})r.idx.push_back(base+n);
    return r;
}
void ticks(Game& g,int n,float walk=0,bool sprint=false){
    for(int i=0;i<n;i++)g.tick(dt,walk,0,sprint);
}
void button(Game& g,int id,bool down){
    Event e{};e.type=down?0x401:0x402;e.button.id=id;g.input(nullptr,e);
}
void click(Game& g,int id=2){button(g,id,true);button(g,id,false);}
void setup(Game& g,int hero,bool live=true){
    g.initialLocation=1;g.beginRun(live,1,311);
    check(g.equip(hero,100,100,true),"Could not equip hero");
    g.captured=true;
    // Face +X, starting in the unobstructed lane alongside the block.
    g.m.look(1.57079633f+1.245f,-.14f);
    g.m.teleport({0,.3f,g.m.radius});
    auto& f=g.fauna;
    for(auto& a:f.actors){a={};a.state=Critter::Down;}
    f.onTravel();f.grace=0;f.pace.relief=0; // Exercise protection outside the spawn grace period.
}
Critter& enemy(Game& g,int i,float x,float y=.3f){
    auto& f=g.fauna;
    auto& a=f.actors[i];a={};a.hp=f.maxHP;a.spawned=true;
    a.feet=a.home={x,y,.000036f};a.yaw=3.14159265f;a.turn=1;
    f.enter(i,Critter::Rest);
    return a;
}
void flags(const Game& g,int cls=-1){
    for(int n=0;n<classCount;n++)check(g.activeTrait(n)==(cls==n),"Wrong active class");
    check(g.d.empowered==(cls==0)&&g.fauna.guarded==(cls==4||cls==6)&&
          g.fauna.cloaked==(cls==5)&&g.m.phasing==(cls==6)&&g.m.zoomies==(cls==7),
          "Wrong or stale class effect");
}
void lifecycle(Game& g,int id){
    const int cls=roster[id].classId;
    const int life=heroClasses[cls].duration*tickRate,delay=heroClasses[cls].cooldown*tickRate;
    setup(g,id);flags(g);
    click(g);flags(g,cls);
    check(g.traitLeft==life&&g.traitCooldown==delay&&g.traitTotal==delay&&delay>life,
          "Wrong Survival duration or recovery");
    g.change(Pause);ticks(g,8);click(g);
    check(g.traitLeft==life&&g.traitCooldown==delay,"Pause advanced trait timers");
    g.change(Play);ticks(g,life-1);click(g);
    check(g.traitLeft==1&&g.traitCooldown==delay-life+1,"Repeated cast extended a Survival trait");
    flags(g,cls);ticks(g,1);flags(g);
    ticks(g,delay-life-1);click(g);
    check(!g.traitLeft&&g.traitCooldown==1,"Trait available one tick too early");
    ticks(g,1);click(g);flags(g,cls);
    ticks(g,5);
    for(int other:{classMember(cls,(classRow(id)+1)%classSize(cls)),classMember((cls+1)%classCount,0),id}){
        g.change(Cast);
        check(g.equip(other,100,100),"Cast menu could not change hero");
        click(g);flags(g);
        check(!g.traitLeft&&g.traitCooldown==delay-5,"Changing hero bypassed Survival recovery");
    }
    g.travel(2);g.repair();
    check(g.traitCooldown==delay-5,"Travel or repair bypassed Survival recovery");
    g.beginRun(true,1,311);flags(g);click(g);flags(g,cls);
    g.returnToTitle();click(g);flags(g);
    check(!g.traitCooldown&&!g.traitLeft,"Title retained a live trait");
    setup(g,id,false);click(g);ticks(g,9);click(g);
    check(g.traitLeft==life&&!g.traitCooldown&&!g.traitTotal,"Exploration trait could not be repeated");
    flags(g,cls);g.travel(1);flags(g);
    click(g);g.beginRun(true,1,311);flags(g);
    check(!g.traitLeft&&!g.traitCooldown,"Restart carried a trait across modes");
}

void controls(Game& g){
    setup(g,0);
    check(g.prefs.action(514)==ClassTrait,"Middle mouse is not bound to class trait");
    g.captured=false;
    button(g,2,true);
    Event e{};e.type=0x400;e.motion.buttons=2;e.motion.dx=18;
    g.input(nullptr,e);button(g,2,false);flags(g);
    click(g);flags(g,0);
    setup(g,0);
    check(g.prefs.assign(ClassTrait,9)!=-2,"Trait cannot be rebound");
    click(g);flags(g);
    e={};e.type=0x300;e.key.scan=9;g.input(nullptr,e);flags(g,0);
    g.prefs.defaults();
}
void surge(Game& g){
    setup(g,0);
    auto& a=enemy(g,0,.12f);
    auto& f=g.fauna;
    g.m.camera.forward=unit(f.center(0)-g.m.camera.eye);
    click(g);click(g,1);
    check(a.hp==f.maxHP-30&&g.traitCooldown&&!f.kills,"Surge damage or nonlethal refresh");
    ticks(g,primaryTicks);
    auto& s=g.run.skills;
    a.hp=30;s.ultimate=145;s.secondary=26;s.fuel=100;s.depleted=true;
    g.m.camera.forward=unit(f.center(0)-g.m.camera.eye);
    click(g,1);
    check(f.kills==1&&!s.primary&&!s.secondary&&!s.ultimate&&!s.depleted&&
          s.fuel==s.capacity&&!g.traitCooldown,"Kill failed to refresh skills, fuel or trait");
    click(g);
    check(g.traitCooldown&&g.traitLeft==heroClasses[0].duration*tickRate,"Kill did not permit a recast");
}
void dread(Game& g,int id){
    setup(g,id);
    g.m.teleport({0,0,g.m.radius});
    auto& f=g.fauna;
    auto& a=enemy(g,0,-.006f,0);f.enter(0,Critter::Attack);
    enemy(g,1,0,.06f);enemy(g,2,.14f,0);enemy(g,3,-.42f,0);
    check(f.blocked(g.m.pose.center,f.center(2)),"Dread fixture missing cover");
    f.health=41;f.lastHit=10;
    click(g);
    check(f.health==61&&a.dread>0&&f.actors[1].dread>0&&!f.actors[2].dread&&!f.actors[3].dread,
          "Dread drain ignored range, life, or cover");
    f.actors[2].state=f.actors[3].state=Critter::Down;
    V pos=a.feet;ticks(g,g.traitLeft-1);
    check(a.dread>0&&a.clip==5&&len(pos-a.feet)<1e-6f&&f.health==61,"Stunned enemy moved or struck");
    ticks(g,3);
    check(a.dread==0&&a.state!=Critter::Hurt,"Dread never released its target");
}
void overclock(Game& g,int id){
    setup(g,id);
    auto& s=g.run.skills;
    click(g);button(g,1,true);ticks(g,6);
    check(g.windTicks==12,"Overclock did not double primary charge rate");
    button(g,1,false);click(g,3);g.ultimate();
    s.fuel=0;s.depleted=true;ticks(g,4);
    check(!s.primary&&s.secondary==secondaryTicks-12&&s.ultimate==ultimateTicks-12&&
          s.fuel==12*s.recharge,"Overclock did not triple weapon and jet recovery");
    ticks(g,196);
    check(s.fuel==s.capacity&&!s.depleted,"Overclock failed to release a drained jet");
    ticks(g,g.traitLeft);
    s.fuel=0;s.depleted=true;s.secondary=10;
    button(g,1,true);ticks(g,1);
    check(g.windTicks==1&&s.secondary==9&&s.fuel==s.recharge,"Overclock persisted past expiry");
    button(g,1,false);
}
void sun(Game& g,int id){
    setup(g,id);
    auto& s=g.run.skills;
    s.depleted=true;s.fuel=0;g.fauna.health=43;
    click(g);
    check(g.fauna.health==78&&!s.depleted&&s.fuel==s.capacity,"Second sun did not heal and restore fuel");
    g.allowThrust=g.jumpDown=true;g.pressedFor=.2f;
    ticks(g,24);g.hoverDown=true;ticks(g,g.traitLeft);
    check(g.m.flying&&g.m.hovering&&g.m.pose.center.z>.05f&&s.fuel==s.capacity,"Second sun spent fuel");
    ticks(g,1);check(s.fuel==s.capacity-20,"Free flight survived Second sun expiry");
    setup(g,id,false);g.fauna.health=95;click(g);check(g.fauna.health==100,"Second sun overhealed");
}
// A real bite lands on the final protected frame, then again on the first
// unprotected one. A swing suppressed by spawn grace cannot pass both tests.
void protection(Game& g,int id){
    setup(g,id);click(g);ticks(g,g.traitLeft-1);
    auto bite=[&]{
        auto& a=enemy(g,0,.005f);
        g.fauna.enter(0,Critter::Attack);a.age=wildlife[0].windup-dt*.5f;
        ticks(g,1);check(a.hits==1,"Fixture attack did not reach contact");
    };
    bite();check(g.fauna.health==100,"Incoming damage penetrated protection");
    bite();check(g.fauna.health==100-g.fauna.biteDamage(0),"Protection leaked past expiry");
}
void veil(Game& g,int id){
    for(int attack:{0,1,2,3}){
        setup(g,id);
        auto& f=g.fauna;
        auto& a=enemy(g,0,.012f);f.enter(0,Critter::Attack);
        a.visible=a.heard=true;a.seen=a.report=2;
        f.director.trail[0]={g.m.pose.center,f.time};f.director.next=1;
        f.director.hasSector=f.director.needsScout=true;
        auto& responder=enemy(g,11,.49f);f.enter(11,Critter::Search);
        responder.report=8;responder.assigned=true;
        g.danger=2;g.dangerHold=30;f.alarm(g.m.pose.center);
        click(g);
        check(f.cloaked&&!a.visible&&!a.heard&&!a.seen&&!a.report&&!f.noise&&!g.danger&&!g.dangerHold&&
              !f.director.next&&f.director.trail[0].time<0&&a.state==Critter::Return,
              "Veil did not erase pursuit, cues and scent");
        check(!f.director.hasSector&&!f.director.needsScout&&!responder.assigned&&!responder.report,
              "Veil left a live remote order");
        ticks(g,16,1,true);
        check(f.health==100&&!a.visible&&!a.heard&&!f.director.next,"Movement exposed a cloaked player");
        if(!attack){
            ticks(g,g.traitLeft);flags(g);
            enemy(g,0,g.m.pose.center.x+.01f);ticks(g,1);
            check(f.actors[0].visible,"Monsters could not see after Veil expired");
            continue;
        }
        g.run.skills.primary=g.run.skills.ultimate=1;
        g.run.skills.secondary=secondaryBuffer+1;
        click(g,1);click(g,3);g.ultimate();
        check(f.cloaked,"A rejected attack broke Veil");
        g.run.skills.secondary=1;
        ticks(g,1);
        if(attack==1){button(g,1,true);ticks(g,1);check(f.cloaked,"Charging broke Veil");button(g,1,false);}
        if(attack==2)click(g,3);
        if(attack==3)g.ultimate();
        check(!g.traitLeft&&!f.cloaked&&f.noise>0&&g.traitCooldown,"Attack did not break Veil correctly");
    }
}
void phase(Game& g,int id){
    auto& m=g.m;
    auto start=[&](bool live=true){setup(g,id,live);m.teleport({0,0,m.radius});};
    start();ticks(g,70,1);
    check(m.pose.center.x<=front-m.radius+.00002f,"Ordinary movement crossed the intact wall");
    start();m.toggleGrip();click(g);m.toggleGrip();
    check(!m.grip,"Phase retained or allowed wall grip");
    auto& a=enemy(g,0,.019f,0);g.fauna.enter(0,Critter::Attack);
    bool overlap=false;
    for(int i=0;i<140;i++){
        ticks(g,1,1);
        overlap|=len(m.pose.center-g.fauna.center(0))<m.radius+g.fauna.size(0);
    }
    check(overlap&&a.hits==1&&g.fauna.health==100&&m.pose.center.x>back+m.radius,
          "Ghost failed to cross an attacking monster and a solid wall");
    // Re-enter from the far side. Expiry must return to the latest clear
    // position, not to the side on which the ghost originally cast the skill.
    ticks(g,64,-1);
    check(m.pose.center.x>front+m.radius&&m.pose.center.x<back-m.radius&&!m.canMaterialize(),
          "Deep solid interior accepted as clear space");
    auto last=m.safePhase;
    check(last.x>back,"Lost safe point on far side");
    ticks(g,g.traitLeft);flags(g);
    check(m.canMaterialize()&&len(m.pose.center-last)<1e-6f,"Ghost expiry stranded player in solid");
    start(false);click(g);ticks(g,65,1);
    check(!m.canMaterialize(),"Ghost failed to enter block on recast test");
    last=m.safePhase;click(g);ticks(g,1);
    check(g.equip(0,100,100)&&m.canMaterialize()&&len(m.pose.center-last)<1e-6f,
          "Recasting or changing hero overwrote safe point inside a solid");
    flags(g);
}
void zoomies(Game& g,int id){
    auto speed=[&](bool boost,bool slow){
        setup(g,id);if(slow)g.fauna.stun=2;
        if(boost){click(g);check(!g.fauna.stun,"Zoomies retained an existing slow");}
        if(slow)g.fauna.stun=2;
        ticks(g,36,1,true);
        return g.m.pose.center.x;
    };
    float normal=speed(false,false),slowed=speed(false,true),fast=speed(true,true);
    check(normal>.08f&&slowed<.5f*normal&&std::abs(fast-2*normal)<1.e-5f&&g.fauna.stun<=0,
          "Zoomies failed to double sprint distance or prevent slows");
    auto jump=[&](bool boost){
        setup(g,id);if(boost)click(g);
        g.jump=true;float peak=0;
        for(int i=0;i<80;i++){ticks(g,1);peak=std::max(peak,g.m.pose.center.z-g.m.radius);}
        check(g.m.pose.grounded,"Jump did not land");
        return peak;
    };
    float base=jump(false),high=jump(true);
    check(base>.01f&&high>1.8f*base,"Zoomies did not increase jump height");
}
}
int main()try{
    Renderer r;r.room=arena();
    auto state=std::make_unique<Game>(r);Game& g=*state;
    controls(g);
    for(int id=0;id<heroCount;id++)try{
        lifecycle(g,id);
        switch(roster[id].classId){
        case 0:if(id==0)surge(g);break; // combat_test exercises every empowered damage budget.
        case 1:dread(g,id);break;
        case 2:overclock(g,id);break;
        case 3:sun(g,id);break;
        case 4:protection(g,id);break;
        case 5:veil(g,id);break;
        case 6:protection(g,id);phase(g,id);break;
        case 7:zoomies(g,id);break;
        default:check(false,"Unknown class");
        }
    }catch(const std::exception& e){throw std::runtime_error(std::string(roster[id].name)+" / "+e.what());}
    state.reset();
    r.room=loadRoom();
    state=std::make_unique<Game>(r);
    for(int i=0;i<9;i++){
        auto& game=*state;
        game.initialLocation=i;game.beginRun(false,1,311);
        check(game.equip(classMember(6,0),100,100,true),"Ghost could not equip at spawn");
        ticks(game,12);auto pos=game.m.pose.center;click(game);flags(game,6);
        ticks(game,game.traitLeft);flags(game);
        check(game.m.canMaterialize()&&len(pos-game.m.pose.center)<.0001f,"Unsafe phase at apartment spawn");
    }
    printf("PASS %d heroes / %d traits, MMB and rebinding, cooldowns, class changes, combat, stealth, flight, speed, solid recovery and 9 apartment spawns\n",heroCount,classCount);
    return 0;
}catch(const std::exception& e){fprintf(stderr,"FAIL %s\n",e.what());return 1;}
