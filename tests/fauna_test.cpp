// g++ -std=c++17 -O2 tests/fauna_test.cpp src/motion.cpp src/fauna.cpp -o /tmp/hr-fauna
// The default test is asset-free. Pass --room to check the packaged mesh too.
#include "../src/fauna.hpp"
#include "room_fixture.hpp"
#include <cmath>
#include <string>

namespace {
using C=Critter;
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr float dt=1.f/120;
float floorZ(int id){return wildlife[id].home.z-(airborne(id)?.04f:0.f);}
float wallX(int id){return std::max(.018f,wildlife[id].length*.65f);}

Room arena(int id){
    Room r;
    auto panel=[&](V origin,V u,V v){
        // All rectangles are axis aligned with positive edge coordinates.
        Piece p{};
        p.lo=origin;p.hi=origin+u+v;p.first=int(r.idx.size());p.count=6;
        uint32_t start=uint32_t(r.pos.size());
        r.pos.insert(r.pos.end(),{origin,origin+u,origin+u+v,origin+v});
        for(unsigned index:{0,1,2,0,2,3})r.idx.push_back(start+index);
        r.pieces.push_back(p);
    };
    V floor=wildlife[id].home;floor.z=floorZ(id);
    panel(floor-X*2-Y*2,X*4,Y*4);
    panel(floor+X*wallX(id)-Y*2,Y*4,Z*2);
    panel(floor-X*2-Y*2-Z*.032f,X*4,Y*4);
    r.pieces[1].gone=true;
    return r;
}

void isolate(Fauna& f,int i){
    // Leave exactly one combatant alive, without touching this actor's AI.
    for(int n=0;n<speciesCount;n++)if(n!=i){
        f.actors[n].hp=0;f.enter(n,C::Down);
    }
}

struct Encounter {
    int i;
    const Species& s;
    Room room;
    Motion motion;
    Fauna f;
    C& a;
    explicit Encounter(int id):i(id),s(wildlife[i]),room(arena(i)),motion(room),
        f(motion),a(f.actors[i]){}
    void placePlayer(float dx,float dy=0){
        V point=s.home+X*dx+Y*dy;
        point.z=floorZ(i)+motion.radius;
        motion.teleport(point);
    }
    void start(float offset){
        room.pieces[0].gone=false;
        room.pieces[1].gone=true;
        placePlayer(offset);
        f.reset();
        isolate(f,i);
        a.yaw=0;a.sense=0;f.grace=0;
    }
    void tick(int light=0){
        motion.step(dt,0,0,false,false);
        f.step(dt,light);
        check(std::isfinite(a.feet.x+a.feet.y+a.feet.z+a.yaw+a.phase),"Nonfinite actor transform");
        check(a.clip>=0&&a.clip<6,"Unknown animation clip");
    }
    void patrol(){
        start(.9f);
        bool moved=false;
        for(int n=0;n<1800;n++){
            tick();
            check(!a.visible&&!a.heard&&f.health==100,"Remote player disturbed unprovoked patrol");
            if(a.state==C::Patrol&&len(a.feet-a.home)>.01f){moved=true;break;}
        }
        check(moved,"Never moved on patrol or left starting hideout");
        if(!airborne(i)){
            float before=a.feet.z;
            room.pieces[0].gone=true;
            for(int n=0;n<60;n++)tick();
            room.pieces[0].gone=false;
            check(a.hp==f.maxHP&&std::abs(a.feet.z-(before-.032f))<.0002f,
                  "Ground actor stayed in the air or fell through the lower floor");
        }
    }
    void senses(){
        for(int light=0;light<3;light++){
            start(.42f*s.sight);
            // A charge is a visual stimulus with no footstep noise.
            motion.pose.charge=.25f;
            tick(light);
            check(a.visible&&!a.heard&&a.state==C::Alert,"Failed to notice a visible player");
            check(len(a.last-motion.pose.center)<.0001f,"Sight did not record the player position");
        }
        start(.42f*s.sight);
        motion.pose.charge=.25f;
        f.onTravel();
        for(int n=0;n<30;n++)tick();
        check(!a.visible&&!a.heard&&f.health==100,"Spawn protection failed");
    }
    void cover(){
        start(wallX(i)+.021f);
        V body=f.center(i), eye=body+X*.31f;
        auto shot=[&](){return f.trace(eye,-X,.5f);};
        Hit h=shot();
        check(h.foe==i&&h.piece<0&&h.distance>0&&h.distance<.31f,"Missed unoccluded target");
        check(std::abs(len(h.normal)-1)<.001f,"Invalid target normal");
        check(f.trace(eye,-X,h.distance*.75f).foe<0,"Hit beyond range limit");
        check(f.trace(eye+Y*s.length,-X,.5f).foe<0,"Off-axis shot hit a target");
        f.enabled=false;
        check(shot().foe<0,"Disabled enemy intercepted shot");
        f.enabled=true;
        room.pieces[1].gone=false;
        check(shot().piece==1&&shot().foe<0,"Enemy intercepted a shot through a wall");
        check(f.blocked(body,motion.pose.center),"Sight ray ignored the wall");
        f.blast(body+X*(wallX(i)+.005f),.21f);
        check(a.hp==f.maxHP,"Blast damage leaked through a wall");
        motion.pose.charge=.25f;
        tick();
        check(!a.visible&&!a.heard,"Occluded, quiet target was detected");
        f.alarm(motion.pose.center);a.sense=0;
        tick();
        check(!a.visible&&a.heard&&a.state==C::Alert,"Noise behind cover did not trigger an alert");
        check(len(a.last-motion.pose.center)>.0001f,"Hearing gave an exact target position");
        for(int n=0;n<240;n++){
            tick();
            check(!a.visible&&f.health==100,"Actor saw or hit a player through cover");
            check(a.feet.x<s.home.x+wallX(i),"Actor crossed a solid wall");
        }
        room.pieces[1].gone=true;
        check(!f.blocked(f.center(i),motion.pose.center),"Removed cover still blocks sight");
    }
    void dodge(){
        start(std::max(f.reach(i)+.017f,s.sight*.63f));
        motion.pose.charge=.25f;
        for(int n=0;n<1200&&a.state!=C::Attack;n++)tick();
        check(a.state==C::Attack&&f.health==100,"Attack lacks a windup");
        check(len(a.aim-motion.pose.center)<.0001f,"Strike missed its initial aim point");
        placePlayer(0,.33f);
        for(int n=0;n<180&&a.state==C::Attack;n++)tick();
        check(a.state==C::Recover&&f.health==100,"Strike followed a dodging target or skipped recovery");
    }
    void knockout(){
        start(std::max(f.reach(i)+.017f,s.sight*.63f));
        f.health=1;f.lastHit=6;
        if(i==12)a.hp-=10;
        motion.pose.charge=.25f;
        for(int n=0;n<720&&f.health>0;n++)tick();
        check(f.health==0&&f.slayer==i,"Failed to attribute a lethal strike");
        if(i==12)check(a.hp==f.maxHP-3,"Mosquito did not regain health");
        for(int n=0;n<780;n++)tick();
        check(f.health==0,"Health regenerated after defeat");
        f.onTravel();
        check(f.health==100&&f.grace>0&&f.slayer<0,"No protection or healing after respawning");
    }
    void combat(){
        start(std::max(f.reach(i)+.017f,s.sight*.63f));
        // A stationary charging player permits the complete attack to land.
        motion.pose.charge=.25f;
        bool alert=false,chase=false,attack=false;
        for(int n=0;n<1200&&f.health==100;n++){
            tick();
            alert|=a.state==C::Alert;chase|=a.state==C::Chase;
            attack|=a.state==C::Attack;
        }
        check(alert&&chase&&attack,"Did not progress from alert through chase to attack");
        check(f.health==100-s.damage,"First attack did not deal the configured damage");
        check(len(a.feet-a.home)>.001f,"Actor hit without closing the gap");
        if(i==4||i==9||i==10)check(f.stun>0,"Missing slow effect");
        // Escape without calling onTravel, which would otherwise clear aggro.
        int hp=f.health;
        placePlayer(0,1.1f);
        bool lost=false;
        for(int n=0;n<1800;n++){
            tick();
            check(f.health>=hp,"Escaped player still received damage");
            if(a.seen<=0&&(a.state==C::Return||a.state==C::Rest||a.state==C::Patrol)){
                lost=true;break;
            }
        }
        check(lost&&!a.heard&&!a.visible,"Pursuit continued after target escaped");
    }
    void damage(){
        start(.3f);
        f.blast(f.center(i),.001f,i);
        check(a.hp>0&&a.hp<f.maxHP&&a.state==C::Hurt,"Nonlethal direct hit did not trigger hurt");
        check(f.hitId==i&&f.hitMarker>0,"Missing hit indicator");
        int remaining=a.hp;
        f.blast(f.center(i),.4f,i);
        check(remaining==a.hp,"Unintended multi-hit during guard");
        for(int hit=0;hit<12&&a.hp>0;hit++){
            for(int n=0;n<12;n++)tick();
            f.blast(f.center(i),.32f);
        }
        check(a.hp==0&&a.state==C::Down&&f.kills==1,"Defeat was not counted once");
        f.blast(f.center(i),.4f,i);
        check(f.trace(f.center(i)+X*.31f,-X,.5f).foe<0&&f.kills==1,"Defeated body still targetable");
        f.onTravel();
        check(a.hp==0&&f.kills==1,"Travel resurrected defeated enemy");
        f.reset();
        check(a.hp==f.maxHP&&len(a.home-a.feet)<.0001f&&f.kills==0&&f.health==100,"Reset failed");
    }
};

void tierChecks(){
    // Verify Medium before changing difficulty, including casts that overlap
    // in flight and guards that must never eat a subsequent legal attack.
    Room room=arena(0); Motion motion(room);Fauna f(motion);
    for(int tier:{1,0,2}){
        for(uint32_t seed=1;seed<=128;++seed){
            f.start(tier,seed*1859u);
            int count=0,wings=0;
            bool covers[9]{};
            for(int i=0;i<speciesCount;i++){
                auto& a=f.actors[i];
                if(!a.spawned){
                    check(a.hp==0&&a.state==C::Down&&a.age>=a.delay,"An inactive enemy can still interact");
                    continue;
                }
                check(a.hp==120+40*tier&&a.hp==f.maxHP,"Wrong starting HP");
                covers[wildlife[i].location]=true;
                ++count;wings+=airborne(i);
            }
            check(count==10+15*tier&&count==f.population,"Incorrect population");
            for(bool occupied:covers)check(occupied,"An apartment region was left empty");
            check(wings>=count/5,"Not enough flyers");
        }
        // Nominal weapon damage with a stationary target.
        for(int damage:{20,60,30,120}){
            f.start(tier,41);
            int i=0;while(!f.actors[i].spawned)i++;
            isolate(f,i);
            const int expected=(f.maxHP+damage-1)/damage;
            for(int n=1;n<=expected;++n){
                f.blast(f.center(i),.035f,i,damage,n);
                check(f.actors[i].hp==std::max(0,f.maxHP-n*damage),"Incorrect per-cast damage");
                f.blast(f.center(i),.035f,i,damage,n);
                check(f.kills==(n==expected),"Wrong number of casts to kill");
            }
            // Dawn waits for the death clip and for the nest to be out of view.
            f.actors[i].age=f.actors[i].delay;
            const auto pose=f.m.pose;const auto camera=f.m.camera;
            f.m.pose.center=f.m.camera.eye=wildlife[i].home+X;f.m.camera.forward=X;
            f.health=54;f.day=3;f.dawn();
            f.m.pose=pose;f.m.camera=camera;
            check(f.health==54&&f.day==3&&f.kills==1&&f.actors[i].hp==f.maxHP,
                  "Dawn incorrectly reset player health or failed to replenish fallen enemies");
        }
    }
    f.start(1,913);
    int i=0;while(!f.actors[i].spawned)i++;
    isolate(f,i);
    float radius=.04f;
    f.blast(f.center(i)+X*(radius*.99f+f.size(i)),radius,-1,30,7);
    check(f.actors[i].hp<f.maxHP&&f.actors[i].hp>f.maxHP-30,"Splash edge did not graze");
    f.blast(f.center(i),radius,i,20,8);
    f.blast(f.center(i),radius,i,30,7);
    f.blast(f.center(i),radius,i,20,8);
    check(f.actors[i].hp==f.maxHP-50,"Overlapping volley damaged twice or lost the direct-hit correction");
    std::cout<<"PASS: tier rosters, Medium first, 384 seeds, 9 territories, airborne minimum, HP, dawn and volley accounting\n";
}

void directorChecks(){
    Encounter e(0);
    auto& f=e.f;
    auto& a=e.a;
    e.start(.74f);
    f.director.pulse=0;
    for(int n=0;n<300;n++){
        e.motion.pose.speed=.345f;
        f.step(dt,1);
    }
    check(f.director.pulses==0&&!a.heard&&a.report<=0,"Idle or blocked input triggered a report");
    e.motion.pose.center.x+=.001f;
    f.step(dt,1);
    check(f.director.pulses==1&&a.report>0&&a.state==C::Search,"No area search outside hearing");
    check(!a.heard&&!a.visible&&a.seen<=0&&len(a.clue-e.motion.pose.center)>.04f,
          "Radio report became a sighting or revealed exact coordinates");
    for(int n=0;n<3600;++n)f.step(dt,1);
    check(f.director.pulses==1&&a.report<=0,"Stale radio search persisted after movement stopped");
    e.start(.04f);
    e.motion.pose.charge=.5f;
    e.tick();
    check(a.visible,"Direct sight not established");
    f.director.pulse=0;
    e.motion.pose.center.x+=.001f;
    f.step(dt,1);
    check(a.report<=0&&a.visible&&a.seen>0,"Dispatch displaced a firsthand hunt");
    for(int n=0;n<360&&a.state!=C::Attack;++n)e.tick();
    check(a.state==C::Attack&&a.cooldown>0,"Missing attack cooldown");
    float remaining=a.cooldown;
    f.blast(f.center(0),.03f,0,20,5);
    check(a.state==C::Attack,"A normal tap cancelled a strike");
    f.blast(f.center(0),.03f,0,60,6);
    check(a.state==C::Hurt,"A heavy strike did not interrupt an unprotected windup");
    for(int n=0;n<60;n++)e.tick();
    check(a.cooldown>0&&std::abs(remaining-a.cooldown-.5f)<.001f&&a.state!=C::Attack,
          "Hurt reset or suspended a monster cooldown");
    std::cout<<"PASS: moving-only coarse reports, local evidence precedence, cooldown through interruption\n";
}

void sensitivityChecks(){
    Encounter e(0);
    auto& a=e.a;
    auto& f=e.f;
    for(int light=0;light<3;light++){
        // At 115% baseline range only the bright profile can see the charge.
        e.start(1.15f*e.s.sight);
        e.motion.pose.charge=.25f;
        e.tick(light);
        check(a.visible==(light==0),"Bright profile did not have the longest sight range");
        e.start(.84f*e.s.sight);
        e.motion.pose.charge=.25f;
        e.tick(light);
        check(a.visible==(light!=2),"Theater sight did not fall between daylight and night");
        for(float ratio:{.8f,1.25f}){
            e.start(ratio*e.s.hearing);
            e.room.pieces[1].gone=false;
            e.motion.pose.speed=.305f;
            e.motion.pose.center.y+=.002f;
            f.step(dt,light);
            bool expected=light==2||(light==1&&ratio<1);
            check(!a.visible&&a.heard==expected,"Hearing profiles out of order through cover");
        }
    }
    e.start(.38f);
    float lastSight=2,lastHearing=0;
    for(int n=0;n<=300;n++){
        f.daylightBlend=n/300.f;
        check(f.sightFactor(0)<lastSight&&f.hearingFactor(0)>lastHearing,
              "Dimming changed a sense in the wrong direction");
        lastSight=f.sightFactor(0);lastHearing=f.hearingFactor(0);
    }
    check(std::abs(lastSight-1)<1.e-5f&&std::abs(lastHearing-1)<1.e-5f,"Dimming did not reach theater balance");

    e.start(.38f);
    f.enter(0,C::Search);
    a.seen=.6f;
    const V mark=f.center(0)+X*.039f;
    f.director.trail[0]={mark,0};
    f.director.next=1;
    e.room.pieces[1].gone=false;
    e.tick();
    check(a.scentTime<0,"Scent crossed solid cover");
    e.room.pieces[1].gone=true;
    a.sense=0;
    e.tick();
    check(a.scentTime==0&&len(a.last-mark)<.0001f&&a.seen>.6f,"Fresh trail missed");
    for(int i=0;i<220;i++)e.tick();
    check(a.seen<=0&&a.state!=C::Search,"One footprint renewed its own trail");
    std::cout<<"PASS: Bright, Theater and night detection boundaries, 300 brightness steps, occluded and fading scent\n";
}

void packChecks(){
    Encounter e(0);
    auto& f=e.f;
    e.start(.74f);
    for(int i:{1,2}){
        auto& a=f.actors[i];
        a.hp=f.maxHP;a.feet=a.home=e.a.home+Y*(.03f*i);
        f.enter(i,C::Rest);
    }
    f.director.pulse=0;
    f.director.pressure=1;
    e.motion.pose.center.x+=.001f;
    f.step(dt,1);
    check(f.director.alerts==0,"High pressure did not suppress a dispatch");
    f.director.pressure=0;
    // Sustained motion creates one packet with three different destinations.
    for(int n=0;n<96;++n){
        e.motion.pose.center.x+=.001f;
        f.step(dt,1);
    }
    check(f.director.pulses==1&&f.director.alerts==3&&f.director.habit>0,"Missing pack dispatch or repeated heading");
    for(int i=0;i<3;i++)for(int j=i+1;j<3;j++){
        auto& a=f.actors[i];
        auto& b=f.actors[j];
        check(a.role!=b.role&&len(a.clue-b.clue)>.05f,"Radio responders converged on a single target");
    }
    std::cout<<"PASS: pressure gate, heading adaptation and distributed pack search\n";
}

void checkPatrolDay(Motion& motion,Fauna& f){
    // Leave the player out of range to inspect the ambient behavior alone.
    // This is a support/animation soak test, not a player survival estimate.
    motion.teleport({4,1.2f,2.1f});
    for(int tier:{1,0,2}){
        f.start(tier,17643);
        std::array<float,speciesCount> moved{};
        for(int tick=0;tick<600*120;tick++){
            std::array<V,speciesCount> before{};
            for(int i=0;i<speciesCount;i++)before[i]=f.actors[i].feet;
            f.daylightBlend=std::min(1.f,tick/(300.f*120));
            f.step(dt,tick<300*120?0:tick<480*120?1:2);
            for(int i=0;i<speciesCount;i++){
                auto& a=f.actors[i];
                moved[i]+=len(a.feet-before[i]);
                if(a.spawned)check(a.hp>0&&std::isfinite(a.phase+a.feet.x+a.feet.y+a.feet.z),
                                   "Lost patrol actor during day cycle");
            }
        }
        int visits=0;
        for(auto& a:f.actors)visits+=a.visits;
        check(visits>=2,"No cross-room foraging");
        std::cout<<"Tier "<<tier<<" completed "<<visits<<" feeding routes\n";
        f.day=2;f.dawn();
        for(int i=0;i<speciesCount;i++)if(f.actors[i].spawned)
            check(moved[i]>.1f,"Static patrol in apartment");
        check(f.director.alerts==0&&f.health==100&&f.kills==0,"Unprovoked aggression");
    }
    std::cout<<"PASS: apartment patrols for one 600-second day per difficulty, 216000 simulation steps\n";
}

void checkApartment(){
    Room room=loadRoom();
    Motion motion(room);
    Fauna f(motion);
    checkPatrolDay(motion,f);
    int attempts=0,hits=0;
    for(int i=0;i<speciesCount;i++){
        const auto& s=wildlife[i];
        auto& a=f.actors[i];
        f.reset();
        auto ground=motion.ray(a.feet+Z*.001f,-Z,2.f);
        if(ground.piece<0||(!airborne(i)&&ground.distance>.0012f)||
           (airborne(i)&&ground.distance<.010f))
            throw std::runtime_error(std::string(s.name)+" has no suitable support or flight clearance");
        // Probe a ring just beyond attack range. Reject positions where the
        // player could not stand, or the spawn cannot actually see the player.
        // Furniture, flanks and territory limits can make some angles safe.
        int successes=0;
        for(int j=0;j<12;j++){
            float angle=j*6.2831853f/12;
            V dir=rotate(X,Z,angle);
            motion.travel(s.location);f.reset();
            auto floor=motion.ray(a.home+Z*.012f+dir*(f.reach(i)+.018f),-Z,.17f);
            if(floor.piece<0||floor.normal.z<.7f)continue;
            V target=floor.point+Z*motion.radius;
            if(f.blocked(f.center(i),target)||len(f.center(i)-target)>.95f*s.sight)continue;
            motion.teleport(target);
            motion.step(dt,0,0,false,false);
            if(!motion.pose.grounded||len(motion.pose.center-target)>.0001f)continue;
            f.onTravel();f.grace=0;
            isolate(f,i);
            a.yaw=angle;a.sense=0;motion.pose.charge=.3f;
            ++attempts;
            for(int n=0;n<960&&f.health==100;n++){
                motion.step(dt,0,0,false,false);
                f.step(dt,0);
            }
            if(f.health<100){++successes;++hits;}
        }
        if(!successes)throw std::runtime_error(std::string(s.name)+" failed to attack from its apartment spawn");
    }
    std::cout<<"PASS: all 40 home positions and encounters in room.d3, "
             <<hits<<" attacks landed from "<<attempts<<" valid player positions\n";
}
}

int main(int argc,char** argv){
    tierChecks();
    directorChecks();
    sensitivityChecks();
    packChecks();
    int failures=0;
    for(int i=0;i<speciesCount;i++){
        Encounter e(i);
        auto run=[&](const char* name,auto test){
            try{(e.*test)();}
            catch(const std::exception& ex){
                ++failures;
                std::cerr<<e.s.name<<" / "<<name<<" — "<<ex.what()
                         <<" (t="<<e.f.time<<", "<<behaviorNames[e.a.state]<<", distance="
                         <<len(e.f.center(i)-e.motion.pose.center)<<", hp="<<e.f.health<<")\n";
            }
        };
        run("patrol",&Encounter::patrol);
        run("senses",&Encounter::senses);
        run("cover",&Encounter::cover);
        run("combat",&Encounter::combat);
        run("dodge",&Encounter::dodge);
        run("knockout",&Encounter::knockout);
        run("damage",&Encounter::damage);
    }
    if(argc>1&&std::string(argv[1])=="--room")checkApartment();
    if(failures)return 1;
    std::cout<<"PASS: all 40 species, patrol, support, three lighting modes, aim, cover, detection, pursuit, attacks, dodge, escape, defeat and reset\n";
}
