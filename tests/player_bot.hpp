#pragma once
#include "../src/game.hpp"
#include <array>
#include <cstdint>

// The test harness owns one policy per run. All changes to the playable world
// go through the same input handlers, camera and simulation step as the game.
// No randomized input draws from the room, creature or scare streams.
struct PlayerBot {
    int taps=0,charged=0,secondaries=0,ultimates=0,traits=0,flights=0;
    int ultKills=0,maxChain=0;

    PlayerBot(unsigned seed,int profile,bool useTraits)
        :level(std::clamp(profile,0,4)),useClass(useTraits),
         state((seed^0x93ed17a1u)|1u){}

    void step(Game& g){
        const auto& p=levels[level];
        const bool blind=g.run.scares.id>=0;
        const V pos=g.m.pose.center;
        // Sample the visual field at 20 Hz. A scare blocks new observations,
        // aim updates, weapon decisions and new evasive maneuvers.
        if(blind){target=-1;close=0;wary=false;}
        else if(t%scan==0)observe(g,p);
        const bool ready=target>=0 && t>=reactAt;
        const bool covered=g.fauna.cloaked;
        const float distance=ready?len(mark-pos):10.f;
        if(!blind){
            if(ready){
                if(useClass&&!g.traitCooldown&&!g.traitLeft&&wantTrait(g,distance)){
                    press(g,ClassTrait);
                    if(g.traitLeft>0)++traits;
                }
                track(g,p);
            }else roam(g);
            if(t>=nextCast&&!covered&&!g.fauna.cloaked){
                if(ready)attack(g,p,distance);
                else if(g.charging&&target<0)release(g);
            }
        }
        // If momentum stalls, change direction before considering flight.
        if(t%90==0){
            stuck=t&&len(pos-anchor)<.012f&&g.m.pose.grounded;
            if(stuck&&!blind){turn=sign()*1.7f;nextTurn=t+80;}
            anchor=pos;
        }
        const bool danger=ready&&(wary||distance<.1f);
        const bool retreat=covered||g.fauna.cloaked||(danger&&
            (g.fauna.health<p.fleeHP||close>=2||level>=3));
        const bool urgent=danger&&(close>=2||g.fauna.health<p.fleeHP);
        if(!blind&&t>=nextLift&&lift<0&&g.m.pose.grounded&&!g.run.skills.depleted&&
           g.run.skills.fuel>Abilities::capacity/3&&(urgent||stuck)){
            nextLift=t+p.flightGap;
            if(random()<p.escape||(stuck&&level>=1)){
                lift=t;
                hoverAt=lift+48+int(48*random());
                landAt=hoverAt+24+int((30+level*34)*random());
            }
        }
        if(lift>=0){
            // Two Space presses 150 ms apart, followed by sustained thrust.
            if(t==lift||t==lift+18)input(g,Jump,true);
            if(t==lift+8)input(g,Jump,false);
            if(t==hoverAt)input(g,Hover,true);
            if(t>=landAt||g.run.skills.depleted){
                input(g,Hover,false);input(g,Jump,false);lift=-1;
            }
        }
        if(t>=strideAt){
            strafe=sign();
            sprint=random()<(.1f+.08f*level);
            strideAt=t+72+int(155*random());
        }
        float forward=1,side=0;
        bool fast=sprint;
        if(ready&&!g.m.flying){
            forward=retreat?-1:distance>.25f?1:0;
            side=(retreat||level>=2)?strafe:0;
            fast=retreat&&level>0;
        }else if(ready&&g.m.flying){
            forward=-1;side=strafe;fast=level>=2;
        }
        if(stuck&&!ready)side=strafe;
        bool airborneBefore=g.m.flying;
        g.tick(1.f/tickRate,forward,side,fast);
        if(!airborneBefore&&g.m.flying)++flights;
        ++t;
    }

private:
    struct Ability {
        int reaction,lag,interval; // ticks from sighting, aim lag in scans, ticks per tap
        float degrees,turnRate;
        int fleeHP,flightGap;
        float escape;
    };
    inline static constexpr Ability levels[]={
        {54,6,40,5.f,2.6f,20,1200,.10f}, // beginner
        {30,3,20,2.f,4.1f,35,960,.36f},  // ordinary
        {22,2,18,1.2f,5.6f,48,720,.61f}, // experienced
        {14,1,14,.5f,7.4f,60,540,.82f},  // expert
        { 4,0,12,0.f,11.f,75,300,1.f}    // exploit
    };
    static constexpr int scan=tickRate/20;
    int level;
    bool useClass;
    uint32_t state;
    int t=0,target=-1,reactAt=0,nextCast=0,nextTurn=0,close=0;
    int nextLift=0,lift=-1,hoverAt=0,landAt=0,strideAt=0;
    int chain=0,prevX=-ultimateTicks;
    bool sprint=false,stuck=false,wary=false;
    V anchor{},mark{};
    std::array<V,7> seen{};
    float turn=0,strafe=0,xError=0,yError=0;

    float random(){
        state^=state<<13;state^=state>>17;state^=state<<5;
        return float(state>>8)*(1.f/16777216.f);
    }
    float sign(){return random()<.5f?-1.f:1.f;}
    void input(Game& g,int action,bool down)const{
        Event e{};
        e.time=U(std::int64_t(t)*1000/tickRate);
        int key=g.prefs.keys[action];
        if(key>=512){e.type=down?0x401:0x402;e.button.id=B(key-512);}
        else{e.type=down?0x300:0x301;e.key.scan=key;}
        g.input(nullptr,e);
    }
    void press(Game& g,int action)const{
        input(g,action,true);input(g,action,false);
    }
    void observe(Game& g,const Ability& p){
        auto& f=g.fauna;auto& c=g.m.camera;
        const float aspect=float(g.prefs.width)/g.prefs.height;
        const float fy=(g.mode==2?1.353f:1.73205f)*std::min(1.f,aspect/1.24f);
        const float fx=fy/aspect;
        int winner=-1;float best=1e5f;
        close=0;wary=false;
        V point{};
        for(int i=0;i<speciesCount;i++){
            const auto& a=f.actors[i];
            if(a.hp<=0)continue;
            const V center=f.center(i),d=center-g.m.pose.center;
            if(dot(d,d)>.62f*.62f)continue;
            const V v=center-c.eye;
            const float z=dot(v,c.forward);
            const bool screen=z>.00072f&&std::abs(dot(v,c.right))*fx<z&&std::abs(dot(v,c.up))*fy<z;
            // The camera shows a directional threat indicator for the HUD
            // target. A nearby audible attacker can also trigger a turn.
            const bool aggro=a.state==Critter::Attack||a.state==Critter::Chase||a.state==Critter::Alert;
            const bool cue=aggro&&(i==f.focus||dot(d,d)<.15f*.15f);
            if((!screen&&!cue)||f.blocked(c.eye,center))continue;
            float dist=len(d);
            if(dist<.18f)++close;
            float score=dist-(aggro?.14f:0)-(i==target?.055f:0)-(a.state==Critter::Attack?.07f:0);
            if(score>=best)continue;
            best=score;winner=i;wary=aggro;point=center;
            // Outside the camera frustum turn toward a coarse bearing only.
            if(!screen){
                float angle=std::round(std::atan2(d.y,d.x)*2.546479f)*.39269908f;
                point=g.m.pose.center+V{std::cos(angle),std::sin(angle),.03f}*.14f;
            }
        }
        if(winner<0){target=-1;return;}
        if(target!=winner){
            target=winner;seen.fill(point);reactAt=t+p.reaction;
        }
        seen[t/scan%7]=point;
        mark=seen[(t/scan+7-p.lag)%7];
        if(t%(2*scan)==0){
            float error=p.degrees*.017453293f;
            xError=(2*random()-1)*error;
            yError=(2*random()-1)*error;
        }
    }
    void track(Game& g,const Ability& p){
        auto& m=g.m;
        const auto& c=m.camera;
        V aim=unit(mark-c.eye);
        float yaw=std::atan2(dot(aim,c.right),dot(aim,unit({c.forward.x,c.forward.y,0})));
        float pitch=std::asin(clamp(aim.z,-1,1))-std::asin(clamp(c.forward.z,-1,1));
        const float limit=p.turnRate/tickRate;
        m.look(clamp(yaw+xError,-limit,limit),clamp(pitch+yError,-limit,limit));
    }
    void roam(Game& g){
        if(t>=nextTurn){
            turn=sign()*(.32f+random()*1.9f);
            nextTurn=t+104+int(random()*278);
        }
        float yaw=clamp(turn,-.022f,.022f);
        turn-=yaw;
        float pitch=-.105f-std::asin(clamp(g.m.camera.forward.z,-1,1));
        g.m.look(yaw,clamp(pitch,-.02f,.02f));
    }
    bool wantTrait(Game& g,float dist){
        if(level==0&&random()>.012f)return false;
        switch(roster[g.prefs.model].classId){
            case FantasyClass:return g.fauna.health<=(level>1?65:55);
            case CthulhuClass:return dist<.26f&&(g.fauna.health<=90||close>1||dist<.115f);
            case MarineClass:return dist<.11f||close>1;
            case GhostClass:return dist<.095f||close>1;
            case AlienClass:return (g.fauna.health<65||close>1)&&dist<.2f&&!g.charging;
            case PetClass:return g.fauna.stun>0||dist<.13f;
            default:return dist<.31f||wary;
        }
    }
    void release(Game& g){
        if(g.m.pose.charge>=1)++charged;else ++taps;
        input(g,Primary,false);
    }
    void attack(Game& g,const Ability& p,float dist){
        auto& s=g.run.skills;
        const bool aligned=dot(g.m.camera.forward,unit(mark-g.m.camera.eye))>.983f;
        if(!s.ultimate&&dist<.19f&&(close>=2||dist<.09f||level>=2)){
            int before=g.fauna.kills;
            press(g,Ultimate);++ultimates;
            int n=g.fauna.kills-before;ultKills+=n;
            if(t-prevX>=ultimateTicks)chain=0;
            if(n>0)maxChain=std::max(maxChain,++chain);
            else chain=0;
            prevX=t;
        }else if(!s.secondary&&dist<.115f){
            press(g,Secondary);++secondaries;
        }else if(g.charging){
            if(g.m.pose.charge<1.f&&dist>.14f)return;
            release(g);
        }else if(!s.primary&&aligned){
            if(dist>.32f){input(g,Primary,true);return;}
            press(g,Primary);++taps;
        }else return;
        nextCast=t+p.interval;
    }
};
