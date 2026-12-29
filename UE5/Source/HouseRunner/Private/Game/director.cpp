// Survival's strategic layer. Only direct() observes player movement. The
// order allocator and planner see one uncertain sector shared by the pack.
#include "fauna.hpp"
#include <array>

namespace {
using C=Critter;
constexpr V up{0,0,1};
constexpr float airTop=2.42f; // highest search point over a breached roof
V bearing(float angle){return {steady::cos(angle),steady::sin(angle),0};}
V flat(V a){return {a.x,a.y,0};}
bool fixedHunter(int i){return i==9||i==10||i==21||i==27;}
V quantize(V p,int tier){
    // Discrete boxes prevent repeated reports averaging down to a precise fix.
    const float side=.21f-.045f*tier;
    return {(std::floor(p.x/side)+.5f)*side,(std::floor(p.y/side)+.5f)*side,
            std::floor(p.z/.09f)*.09f+.038f};
}
}
void Fauna::release(int i,bool failed){
    auto& a=actors[i];
    if(failed){
        ++pace.stats.reroutes;
        a.excluded=7.f+random()*4.f;
        director.nextRetry=std::min(director.nextRetry,.4f);
        director.needsScout=true;
    }else{
        a.withdraw=3.5f+random()*2;
        a.excluded=a.withdraw+1;
        ++director.withdrawals;
    }
    a.report=0;a.seen=0;a.assigned=false;
    enter(i,C::Return);
}
void Fauna::assess(float dt,int engaged,bool contact){
    auto& d=director;
    auto& s=pace.stats;
    if(d.reportAge>=0)d.reportAge+=dt;
    d.nextRetry=std::max(0.f,d.nextRetry-dt);
    pace.sinceContact=contact?0.:pace.sinceContact+dt;
    s.longGap=std::max(s.longGap,pace.sinceContact);
    if(contact)s.contactSeconds+=dt;
    int reports=0;
    for(const auto& a:actors)reports+=a.hp&&a.state==C::Search&&a.report>0;
    if(reports)s.searchSeconds+=dt;
    if(d.backstage)s.reliefSeconds+=dt;
    d.hold=std::max(0.f,d.hold-dt);
    d.relax=std::max(0.f,d.relax-dt);
    d.assess-=dt;
    if(d.assess<=0){
        d.assess=.2f;
        // Count real threats. A remote job (even a new one) has zero weight.
        int close=0,attacking=0;
        for(int i=0;i<speciesCount;++i){
            const auto& a=actors[i];if(a.hp<=0)continue;
            if(a.state==C::Attack)++attacking;
            if(a.visible&&len(a.feet-m.pose.center)<.24f)++close;
        }
        const float impact=lastHit>0?34.f:0.f;
        const float peak=grace>0?0.f:clamp(17.f*engaged+21.f*close+18.f*attacking+
            impact+(health<=30&&lastHit>0?13.f:0),0,100);
        d.menace+=(peak-d.menace)*(peak>d.menace?.57f:.15f);
        s.peakMenace=std::max(s.peakMenace,d.menace);
        if(!d.backstage&&d.menace>=76){
            d.backstage=true;d.hold=std::max(1.4f,4.f-difficulty);
            // Withdraw support. A monster defending itself or maintaining
            // sight keeps its evidence and finishes any committed attack.
            for(int i=0;i<speciesCount;++i){
                auto& a=actors[i];
                if(a.hp&&a.state==C::Search&&a.report>0&&!a.visible&&!a.heard&&
                   a.seen<=0&&!a.climb.active)release(i,false);
            }
        }else if(d.backstage&&d.hold<=0&&d.menace<=26){
            d.backstage=false;d.relax=8-2*difficulty;
            d.pulse=std::max(1.4f,d.pulse);
        }
    }
    d.stage=grace>0?0:d.backstage?4:engaged?3:reports?2:1;
}

// Remote jobs are independent of sound and sight. Select investigators
// by travel time, mobility, evidence priority and progress on the last job.
void Fauna::broadcast(V area,int requested,bool sweep){
    auto& d=director;
    if(cloaked||grace>0||health<=0||d.backstage)return;
    const bool quiet=pace.quiet>=balance::levels[difficulty].quiet*pace.tempo;
    int slots=(pace.age<pace.ramp?1:2)+difficulty+(pace.light==2?1:0);
    if(quiet)slots+=1+int(pace.quiet>45);
    slots=std::min(8,std::max(slots,requested));
    if(d.relax>0)slots=std::max(1,slots/2);
    const int cap=std::min(slots,requested+(quiet?2:0));
    bool detected=false;
    int occupied=0;
    std::array<bool,speciesCount> eligible{};
    for(int i=0;i<speciesCount;i++){
        auto& a=actors[i];
        if(a.hp<=0)continue;
        detected|=a.visible||a.heard;
        if(a.assigned&&a.report>0)++occupied;
        if(a.drop>0||a.dread>0||a.visible||a.heard||a.seen>0||a.excluded>0||a.climb.active)continue;
        if(a.state!=C::Rest&&a.state!=C::Patrol&&a.state!=C::Return&&
           !(a.state==C::Search&&a.report>0))continue;
        if(fixedHunter(i)&&len(area-a.feet)>.34f)continue;
        eligible[i]=true;
    }
    // Every candidate uses the same latest packet. The active roster is
    // capped so an update cannot turn all 40 animals into a single swarm.
    d.hasSector=true;d.sector=area;++d.revision;
    int orders=0;
    const V forward=unit(flat(d.heading),bearing(d.revision*2.4f));
    const V side=cross(up,forward);
    const bool roof=navigation.overhead(m.geometry,area);
    for(int role=0;role<slots;++role){
        float best=1e8f;int id=-1;
        for(int i=0;i<speciesCount;i++)if(eligible[i]){
            auto& a=actors[i];
            if(!a.assigned&&(occupied>=slots||orders>=cap))continue;
            V delta=area-a.feet;
            float range=len(delta);
            const bool fly=airborne(i);
            // Fast aerial responders take priority on an elevated report.
            const float heightPenalty=fly?0.f:std::max(0.f,std::abs(delta.z)-.075f);
            if(!fly&&heightPenalty>climbLimit(i)+.12f&&role<2)continue;
            float eta=range/(wildlife[i].speed*pace.speed);
            float score=eta+heightPenalty*14.f+(a.path.failures*2.4f);
            if(fly&&quiet&&role==0)score*=.35f;
            if(a.assigned)score=score*.83f-.45f;
            if(a.assigned&&a.role==role)score-=.33f;
            if(role==1)score-=dot(unit(flat(a.feet-area)),forward)*.68f;
            if(role==2)score-=dot(unit(flat(a.feet-area)),side)*.68f;
            if(score<best){best=score;id=i;}
        }
        if(id<0)break;
        auto& a=actors[id];eligible[id]=false;
        V cue=area;
        // Probe the clue, cut a predicted route, flank and check exits.
        // The offsets depend on broadcast history, never live coordinates.
        float radius=quiet?.042f:.072f;
        if(role==0)cue+=bearing(d.revision*2.4f)*(radius*.43f);
        else if(role==1)cue+=forward*(radius+.14f*d.habit)+side*.043f;
        else if(role==2)cue-=side*(radius*1.42f);
        else if(role==3)cue-=forward*(radius+.05f);
        else cue+=bearing(role*2.4f)*(.13f+.025f*role);
        if(airborne(id))cue.z=roof?clamp(cue.z+.012f,2.19f,airTop):clamp(cue.z+.012f, .028f,2.11f);
        if(!a.assigned){
            ++occupied;
            a.path={};a.sweep=0;
            if(a.state!=C::Search)enter(id,C::Search);
        }
        a.assigned=true;a.revision=d.revision;a.role=role;
        a.clue=a.goal=cue;
        a.sector=area;
        // Updating an order never resets stall history, recovery or sight.
        const float eta=len(cue-a.feet)/(wildlife[id].speed*pace.speed);
        a.report=clamp(3.1f+eta*1.43f,4.4f,29.f);
        ++orders;
    }
    d.needsScout=orders==0;
    d.nextRetry=orders?2.0f:1.2f;
    if(orders){
        d.alerts+=orders;d.reportAge=0;
        ++pace.stats.dispatches;
        ++pace.stats.remoteCalls;
        pace.stats.remoteOrders+=orders;
        if(!detected)++pace.stats.unsensedCalls;
    }
    if(sweep)d.pulse=std::max(.68f,d.pulse);
}

// Called on the periodic and quiet clocks, even if a player stands still.
// Investigate the last credible sector. No new movement cue while idle.
void Fauna::pressureWave(float dt,int engaged,bool contact){
    const auto& p=balance::levels[difficulty];
    auto& d=director;
    pace.quiet=contact?0:pace.quiet+dt;
    pace.longestQuiet=std::max(pace.longestQuiet,pace.quiet);
    if(grace>0||cloaked||health<=0||d.backstage||d.pressure>.63f||engaged>=2)return;
    const bool retry=d.needsScout&&d.hasSector&&d.nextRetry<=0&&pace.quiet>4;
    if(pace.age<pace.nextLead&&!retry)return;
    const bool wave=pace.age>=pace.nextWave;
    const bool restless=pace.quiet>=p.quiet*pace.tempo;
    if(!wave&&!restless&&!retry)return;
    int n=1;
    if(wave){
        int phase=pace.light;
        n=phase==2?pace.group:phase==1?(pace.group+1)/2:(pace.group+2)/3;
        float interval=phase==2?p.nightSweep:phase==1?2*p.nightSweep:p.daySweep;
        pace.nextWave=pace.age+interval*pace.tempo*(.94f+.12f*random());
        // Refill vacant slots only at authored nests out of view.
        int start=int(random()*speciesCount),returned=0;
        for(int j=0;j<speciesCount&&returned<2*n;++j){
            returned+=refill((start+j)%speciesCount);
        }
    }
    const V clue=d.hasSector?d.sector:quantize(d.anchor,difficulty);
    broadcast(clue,n,true);
    pace.nextLead=pace.age+std::max(3.f,p.quiet*.45f*pace.tempo);
}

void Fauna::direct(float dt){
    auto& d=director;
    d.pulse=std::max(0.f,d.pulse-dt);d.radio=std::max(0.f,d.radio-dt);d.tread-=dt;
    int engaged=0;bool contact=false;
    for(const auto& a:actors){
        if(a.hp<=0)continue;
        if(a.state==C::Attack||a.state==C::Chase||a.state==C::Recover)++engaged;
        if(a.state==C::Attack||(a.visible&&(a.state==C::Alert||a.state==C::Chase)&&
           len(a.feet-m.pose.center)<.38f))contact=true;
    }
    float danger=clamp(.44f*engaged+(lastHit>0?.56f:0),0,1);
    d.pressure+=clamp(dt*(danger>d.pressure?2.3f:.31f),0,1)*(danger-d.pressure);
    V p=m.pose.center;
    if(len(p-d.anchor)>.19f){d.anchor=p;d.still=0;}
    else d.still=std::min(d.still+dt,30.f);
    if(pace.live){
        assess(dt,engaged,contact);
        pressureWave(dt,engaged,contact);
    }
    if(!d.moving||grace>0||health<=0)return;
    if(d.tread<=0&&len(p-d.previousStep)>.026f){
        // Draw in separate statements. Operands of an overloaded operator run
        // in an order each compiler picks, which gave a seed several outcomes.
        const V drift=bearing(random()*6.2831853f);
        const V mark=p+drift*(.006f+random()*.009f);
        V step=flat(mark-d.previousStep);
        if(len(step)>.01f){
            float align=dot(unit(step),d.heading);
            d.habit=clamp(.78f*d.habit+.22f*align,0,1);
            d.heading=unit(mix(d.heading,unit(step),.61f));
        }
        d.previousStep=mark;d.tread=.14f;
        if(m.pose.grounded&&!m.flying){
            d.trail[d.next]={mark,time};
            d.next=(d.next+1)%int(d.trail.size());
        }
    }
    if(d.pulse>0||d.pressure>.62f||engaged>=2||d.backstage)return;
    if(pace.live){
        const float early[]={3,5,7},full[]={3,1.8f,1};
        float progress=day>1?1.f:clamp(pace.age/pace.ramp,0,1);
        float interval=early[difficulty]+(full[difficulty]-early[difficulty])*progress;
        broadcast(quantize(p,difficulty),1+difficulty,false);
        ++d.pulses;
        d.pulse=interval*(d.relax>0?2.f:1.f);
    }else{
        // Optional Exploration wildlife and isolated encounter fixtures.
        const float error=(.078f+.036f*(2-difficulty))*(.79f+random()*.67f)+.059f*clamp(d.still/12.f,0,1);
        V approximate=p+bearing(random()*6.2831853f)*error;
        approximate.z=std::round(p.z/.06f)*.06f+.029f;
        dispatch(approximate,-1,1+difficulty);
        ++d.pulses;d.pulse=(9.f-1.93f*difficulty+random()*3.f)*(1+.45f*d.pressure);
    }
}

void Fauna::stalled(int i){
    auto& a=actors[i];auto& path=a.path;
    if(path.next<path.points.size()){
        path.avoid=path.points[path.next];path.avoidFor=3.f;
    }
    path.clear();path.reconsider=.19f;
    ++pace.stats.replans;
    if(++path.failures<3)return;
    // Do not discard real first-hand evidence simply because a ground
    // route was poor. A radio-only scout can yield its slot to a better one.
    if(a.assigned&&!a.heard&&!a.visible&&a.seen<=0)release(i,true);
    else{path.failures=0;path.reconsider=1.1f;}
}

// Direct steering cannot always close on a player in plain sight, for example
// one gripping a wall above the floor. Measure progress towards striking
// range while the player stays put. After a short stall try a route or climb.
// If that fails too, hand the sighting to a hunter that can get there.
// Returns true if the chase needs no direct steering in this step.
bool Fauna::pursue(int i,float gap,float dt){
    auto& a=actors[i];
    const V at=m.pose.center;
    const bool moved=len(at-a.quarry)>.05f;
    if(moved||gap<=0||gap<a.closest-.004f){
        a.closest=gap;a.quarry=at;a.lull=0;
        if((moved||gap<=0)&&a.routing){a.routing=false;a.path.clear();}
    }else a.lull+=dt;
    if(a.lull>(a.path.valid?12.f:4.f)){
        const V area=quantize(a.last,difficulty);
        a.closest=100;a.lull=0;a.routing=false;
        release(i,true);
        a.foiled=a.excluded;
        broadcast(area,1,false);
        return true;
    }
    a.routing=a.lull>1.2f||(a.routing&&a.path.valid);
    if(!a.routing)return false;
    a.goal=a.last;
    investigate(i,dt);
    return true;
}

void Fauna::investigate(int i,float dt){
    auto& a=actors[i];auto& path=a.path;const auto& species=wildlife[i];
    const bool fly=airborne(i);
    const float speed=species.speed*(a.report>0?.86f:.72f);
    path.reconsider-=dt;path.avoidFor-=dt;
    V dest=a.goal;
    if(fly)dest.z=clamp(dest.z,.006f,navigation.overhead(m.geometry,dest)?airTop:2.12f);
    V delta=dest-a.feet;
    if(path.valid&&path.generation!=m.geometry.revision){
        path.clear();path.reconsider=0;++pace.stats.replans;
    }
    if(path.valid&&path.reconsider<=0&&len(dest-path.destination)>.135f){
        path.clear();path.reconsider=0;
    }
    // Finish the search using the physical motion solver, not the centre
    // of a voxel. Keep very short goals local unless progress has stopped.
    const bool near=fly?len(delta)<.115f:(len(flat(delta))<.095f&&std::abs(delta.z)<.072f);
    if(!path.valid&&path.reconsider<=0&&(!near||path.failures)&&director.navBudget>0){
        --director.navBudget;
        if(navigation.plan(m.geometry,a.feet,dest,fly,climbLimit(i),path,spring(i))){
            ++pace.stats.routes;path.reconsider=.40f;
        }else{
            stalled(i);
            if(a.state!=C::Search)return;
            path.reconsider=std::max(.72f,path.reconsider);
        }
    }
    if(path.valid){
        while(path.next<path.points.size()&&len(path.points[path.next]-a.feet)<(fly?.019f:.009f)){
            ++path.next;path.best=100;path.stall=0;
        }
        if(path.next==path.points.size()){
            if(len(dest-a.feet)>.19f&&len(dest-path.destination)<.07f){
                stalled(i);
                if(a.state!=C::Search)return;
            }else{path.clear();path.failures=0;path.reconsider=.58f;}
        }else{
            dest=path.points[path.next];
            const bool ledge=path.next+1<path.points.size()&&std::abs(path.points[path.next+1].z-dest.z)>=.0005f;
            if(!fly&&(ledge||std::abs(dest.z-a.feet.z)>=.0005f)&&len(flat(dest-a.feet))<=.080f){
                if(beginClimb(i,dest)){
                    ++path.next;path.stall=0;path.best=100;path.failures=0;
                    return;
                }
                // Do not let coarse support samples authorize a jump through
                // a surface. A nearby toe-height change can be walked locally.
                if(std::abs(dest.z-a.feet.z)>.004f){stalled(i);return;}
            }
        }
    }
    const float before=len(fly?dest-a.feet:flat(dest-a.feet));
    if(before+.003f<path.best||before<.016f){
        path.best=before;path.stall=0;
    }else path.stall+=dt;
    if(path.stall>1.0f){
        stalled(i);if(a.state!=C::Search)return;
    }
    steer(i,dest,speed,dt);
}
