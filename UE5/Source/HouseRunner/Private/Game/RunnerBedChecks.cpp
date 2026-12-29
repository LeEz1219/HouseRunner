#include "RunnerChecks.hpp"
#include "game.hpp"
#include "../RunnerWorld.h"
#include <sstream>

// -RunnerTour -RunnerBedTest exercises the live pawn and the same 120 Hz
// controls as play. Coordinates below are measured in apartment mm, +Y north.
bool RunBedChecks(Game& g, std::string& report)
{
    if(!Runner::Collision || g.persist || g.page!=Play)return false;
    auto& m=g.m;
    std::ostringstream log;
    constexpr float dt=1.f/tickRate;
    int failures=0;
    auto expect=[&](bool ok,const char* reason,int id=0){
        if(!ok){++failures;log<<" FAIL "<<reason<<"["<<id<<"]";}
    };
    auto place=[&](V mm,V direction){
        g.travel(6);
        m.look(std::atan2(direction.x,direction.y)-.04f,0);
        m.teleport(mm*.001f);
    };
    // Boundary points measured separately from the original fabric projections.
    // Trace the reported corner back in from clear floor along the logged tangent.
    struct Route{V edge,dir;};
    const Route routes[]={
        {{3036.5f,681.4f},{-.766f,.716f}},
        {{2530,627.2f},{0,1}},{{2467.45f,627.5f},{0,1}},
        {{2664,627.3f},{0,1}},{{2860.55f,627.3f},{0,1}},{{2954,631.6f},{0,1}},
        {{2271,1078},{1,0}},{{3057,1078},{-1,0}},{{2696,1528.5f},{0,-1}},
        {{2314.8f,652.3f},{1,1}},{{2293.85f,1484.45f},{.9f,-.43f}},{{3034.8f,1484.58f},{-.89f,-.45f}}
    };
    // A diagonal slide can travel beyond the original tangent point while
    // staying outside the rounded bed. Measure the separating plane at every
    // tick, and check a real approach to each independently measured edge.
    auto clearance=[&](V p,V* exitNormal=nullptr){
        float gap=1.f;
        for(const auto& s:m.bedSections()){
            if(!m.geometry.pieces[s.id].present())continue;
            float side=-1.f;
            V normal{};
            const int n=s.ringSize();
            // Grip climbs the sloped shoulder. At that height the base outline
            // extends beyond the surface, so sample the local cross section.
            const float low=s.vertices[n][2],high=s.vertices[2*n][2];
            const float f=clamp((p.z-low)/(high-low),0,1);
            auto point=[&](int i){
                const auto& a=s.vertices[n+i];
                const auto& b=s.vertices[2*n+i];
                return mix(V{a[0],a[1],0},V{b[0],b[1],0},f);
            };
            for(int i=0;i<n;++i){
                V a=point(i),b=point((i+1)%n);
                V outward=unit({b.y-a.y,a.x-b.x,0});
                float d=dot(p-a,outward);
                if(d>side){side=d;normal=outward;}
            }
            if(side<gap){gap=side;if(exitNormal)*exitNormal=normal;}
        }
        return gap*1000;
    };
    expect(m.bedSections().size()==20,"section count");
    int trials=0,aisleExits=0;
    float worstRatio=1.f,shortestExit=1000;
    for(auto [scale,box]:{std::pair{100,100},std::pair{50,75},std::pair{200,125}}){
        g.travel(6);
        expect(g.equip(0,scale,box),"equip",scale);
        const float r=m.radius*1000;
        for(const bool hover:{false,true})for(const auto& route:routes){
            const V dir=unit(route.dir);
            const V edge=route.edge+V{0,0,r+.04f};
            place(edge-dir*32,dir);
            float closest=100,nearEdge=100;
            for(int t=0;t<90;++t){
                if(hover)m.step(dt,1,0,true,false,true,true);
                else g.tick(dt,1,0,&route!=routes);
                V q=m.pose.center*1000;
                if(q.z<32)closest=std::min(closest,clearance(m.pose.center));
                nearEdge=std::min(nearEdge,len(q-edge));
            }
            if(trials==0)log<<"corner walk clearance (mm) "<<closest;
            worstRatio=std::min(worstRatio,closest/r);
            // The runner must actually approach, stop outside and be able to leave.
            expect(nearEdge<r+6 && closest>=.75f*r && closest<r+6,"approach",trials);
            // After rounding a corner, move away from the *current* face.
            // Reversing the initial heading can be parallel to that face.
            auto steer=[&](V toward){
                m.step(dt,dot(toward,dir),dot(toward,cross(dir,{0,0,1})),true,false);
            };
            // The back corner can slide into the 12 mm aisle by piece 2795.
            // Its face at Y=1541 precludes a 15 mm straight retreat. Walk to
            // the nearer end of the aisle, checking every step. Large bodies
            // must leave by the same end they reached.
            if(m.pose.center.y>1.527f && m.pose.center.x>2.49f && m.pose.center.x<2.669f){
                ++aisleExits;
                bool east=m.pose.center.x>2.578f;
                auto clearEnd=[&]{return east?m.pose.center.x>=2.684f:m.pose.center.x<=2.475f;};
                log<<" aisle "<<trials<<" from "<<m.pose.center.x*1000<<","<<m.pose.center.y*1000;
                bool outside=true;
                for(int k=0;k<90&&!clearEnd();++k){
                    steer({east?1.f:-1.f,0,0});
                    outside&=clearance(m.pose.center)>.75f*r;
                }
                log<<" to "<<m.pose.center.x*1000<<","<<m.pose.center.y*1000;
                expect(outside&&clearEnd(),"aisle",trials);
            }
            V before=m.pose.center,out{};
            clearance(before,&out);
            for(int t=0;t<18;++t)steer(out);
            const float exit=dot(m.pose.center-before,out)*1000;
            shortestExit=std::min(shortestExit,exit);
            expect(exit>15 && clearance(m.pose.center)>12,"exit",trials);
            if(closest<.75f*r||nearEdge>=r+6||clearance(m.pose.center)<=12||exit<=15)
                log<<" (closest "<<closest<<", edge "<<nearEdge<<", exit "<<exit<<", from "
                   <<before.x*1000<<","<<before.y*1000<<")";
            ++trials;
        }
    }
    log<<", routes "<<trials<<", via aisle "<<aisleExits<<", min radius fraction "<<worstRatio<<", shortest exit mm "<<shortestExit;
    g.travel(6);
    expect(g.equip(0,50,75),"small");
    // Independently query the native and materialization paths. Neither a
    // floor slot nor a hollow core should be a legal place to finish Phase Walk.
    int clear=0,legal=0,landed=0;
    for(int i=1999;i<=2018;++i){
        const auto& part=m.geometry.pieces.at(i);
        expect(part.group==405,"piece",i);
        const V mid=(part.lo+part.hi)*500;
        for(float z:{2.f,22.f}){
            const Runner::Vec p{mid.x*.001f,mid.y*.001f,z*.001f};
            // A sweep from clear air through an open side alone cannot detect
            // a fully enclosed center. Check the simulation volume as well.
            place({mid.x,mid.y,z},{0,1});
            legal+=m.canMaterialize();
            if(z==2.f){
                const Runner::Vec from{p[0],.57f,p[2]};
                if(i<=2002)clear+=Runner::Collision->Clearance(from,p,m.radius)==1.f;
            }
        }
        place({mid.x,mid.y,82},{0,1});
        for(int t=0;t<40;++t)m.step(dt,0,0,false,false);
        if(m.pose.center.z>.034f&&m.pose.center.z<.049f)++landed;
    }
    log<<", unblocked front sweeps "<<clear<<", legal interior centers "<<legal<<", supported drops "<<landed;
    expect(clear==0&&legal==0&&landed==20,"volume");
    // A sight line can still see the real floor gap. A body cannot enter
    // it or grow through the hidden side contact.
    expect(m.ray({2.53f,.58f,.002f},{0,1,0},.10f).piece<0,"sight line");
    place({2530,625,1.30f},{0,1});
    expect(!m.fits(1.f,.00345f,m.pose.center),"growth");
    // Test the observed underside contact itself and the exact X of the
    // reported incident independently of the new collision shape.
    place({3020.546f,696.342f,3.450f},{.766f,-.716f});
    expect(!m.canMaterialize(),"reported location");
    place({3020.546f,607,1.35f},{0,1});
    for(int j=0;j<95;++j)g.tick(dt,1,0,true);
    expect(clearance(m.pose.center)>1.f,"logged X");
    // Grip may climb the sides and reach the pile, never latch underneath.
    place({2530,575,1.35f},{0,1});
    m.toggleGrip();
    float highest=0,gripGap=100;
    for(int j=0;j<80;++j){
        g.tick(dt,1,0,true);
        highest=std::max(highest,m.pose.center.z*1000);
        if(m.pose.center.z<.0375f)gripGap=std::min(gripGap,clearance(m.pose.center));
    }
    log<<", grip high mm "<<highest<<", grip min side clearance mm "<<gripGap;
    expect(gripGap>0&&highest>39,"grip");
    place({2950,587,2},{0,1});
    m.beginPhase();
    for(int j=0;j<50;++j)m.step(dt,1,0,true,false);
    expect(m.pose.center.y>.66f,"phase traversal");
    expect(m.endPhase()&&m.pose.center.y<.632f,"phase return");
    // Destroy the reported section through normal damage, cross its open
    // footprint, then hit the neighboring section's newly exposed cut edge.
    g.travel(6);
    auto hit=m.ray({2.95f,.70f,.079f},{0,0,-1},.08f);
    expect(hit.piece==2002,"target",hit.piece);
    if(hit.piece==2002)g.d.fire(hit,.002f,false);
    expect(m.geometry.pieces[2002].gone&&m.geometry.pieces[2006].present(),"partial break");
    auto advance=[&](){
        place({2890,585,m.radius*1000+.05f},{0,1});
        for(int t=0;t<115;++t)g.tick(dt,1,0,true);
        return m.pose.center.y*1000;
    };
    float breach=advance();
    expect(breach>800&&breach<808,"cut edge");
    const Runner::Vec cutStart{2.89f,.759f,.030f},cutEnd{2.89f,.835f,.030f};
    const float cut=Runner::Collision->Clearance(cutStart,cutEnd,m.radius);
    expect(cut>.56f&&cut<.66f,"upper cut");
    g.repair();
    float repaired=advance();
    expect(repaired>622&&repaired<633,"repair");
    log<<", breach Y "<<breach<<", repaired Y "<<repaired<<", failures "<<failures;
    g.travel(6);
    g.equip(0,100,100);
    place({2950,567,3.5f},{0,1});
    report=log.str();
    return !failures;
}
