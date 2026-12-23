#include "../src/fauna.hpp"
#include "room_fixture.hpp"

namespace {
constexpr float skin=.000036f;
void panel(Room& room,V p,V a,V b){
    Piece piece{};
    piece.lo=p;piece.hi=p+a+b;
    piece.first=int(room.idx.size());piece.count=6;
    auto base=uint32_t(room.pos.size());
    room.pos.insert(room.pos.end(),{p,p+a,p+a+b,p+b});
    for(int i:{0,1,2,0,2,3})room.idx.push_back(base+i);
    room.pieces.push_back(piece);
}

Room step(float high){
    Room r;
    panel(r,{-1,-1,0},{2,0,0},{0,2,0});
    panel(r,{0,-1,0},{0,2,0},{0,0,high});
    panel(r,{0,-1,high},{.4f,0,0},{0,2,0});
    return r;
}

void place(Fauna& f,int i,V p){
    auto& a=f.actors[i];a={};a.hp=100;a.state=Critter::Search;a.feet=p;
}
void crossStep(Fauna& f,int i,V dest,bool wall,bool hop){
    auto& a=f.actors[i];
    V start=a.feet;
    if(!f.beginClimb(i,dest)){
        std::cerr<<wildlife[i].name<<" from "<<start.x<<","<<start.z
                 <<" to "<<dest.x<<","<<dest.z<<"\n";
        check(false,"Could not cross a reachable surface edge");
    }
    check(a.climb.hop==hop,"Unexpected crossing style");
    check(len(a.feet-start)<1e-6f,"Moved before the first physics tick");
    float peak=0,tilt=0;
    for(int tick=0;a.climb.active&&tick<1800;++tick){
        V prev=a.feet;
        f.advanceClimb(i,1.f/120);
        check(len(a.feet-prev)<.012f,"Discontinuous movement");
        V d=a.feet-prev;
        if(len(d)>1.e-6f)
            check(f.m.ray(prev+V{0,0,.0003f},d,len(d)).piece<0,"Crossed solid mesh");
        if((wall||hop)&&std::min(start.x,dest.x)<0)
            check(a.feet.x<0||a.feet.z>=std::max(start.z,dest.z)-skin,
                  "Crossed a vertical face");
        peak=std::max(peak,a.feet.z);
        tilt=std::max(tilt,(dest.z>start.z?1:-1)*a.climb.tilt);
    }
    check(!a.climb.active&&len(a.feet-dest)<.0001f,"Landing missed");
    check(a.state==Critter::Search&&a.climb.tilt==0,"Search did not resume upright");
    if(wall)check(tilt>1.55f,"Climber did not rotate onto the wall");
    if(hop)check(peak>std::max(start.z,dest.z)+.001f,"No ballistic arc");
}

void vertical(){
    Room r=step(.48f);
    Motion m(r);Fauna f(m);
    V lo={-.02f,0,skin},hi={.02f,0,.48f+skin};
    for(int i:{0,8,18,27,31}){
        place(f,i,lo);
        crossStep(f,i,hi,true,false);
        crossStep(f,i,lo,true,false);
    }
    for(int i:{3,7,11,17,22,39}){
        place(f,i,lo);
        check(!f.beginClimb(i,hi),"Unreachable rise accepted");
    }
    place(f,18,lo);
    check(!f.beginClimb(18,{.12f,0,hi.z}),"Distant ledge accepted");
    check(f.beginClimb(18,hi),"Could not grip wall");
    auto& g=f.actors[18];
    f.advanceClimb(18,.5f);++r.revision;
    f.advanceClimb(18,.1f);
    check(g.climb.active&&g.feet.z>.04f,"Unrelated edit interrupted climb");
    V before=g.feet;
    r.pieces[1].gone=true;++r.revision;
    f.advanceClimb(18,.1f);
    check(!g.climb.active&&g.drop>0&&len(g.feet-before)<1e-6f,"Missing wall did not release grip");
    place(f,18,lo);
    check(!f.beginClimb(18,hi),"Unsupported shelf accepted");
    r.pieces[1].gone=false;++r.revision;
    check(f.beginClimb(18,hi),"Failed to reattach");
    f.advanceClimb(18,.5f);
    r.pieces[2].gone=true;++r.revision;
    f.advanceClimb(18,.1f);
    check(!g.climb.active&&g.drop>0,"Destroyed landing did not cancel climb");
}

void threshold(){
    Room r=step(.03956f);
    panel(r,{-.5f,-1,.042f},{1,0,0},{0,2,0});
    r.pieces.back().gone=true;
    Motion m(r);Fauna f(m);
    V lo={-.02f,0,skin},hi={.02f,0,.03956f+skin};
    for(int i:{7,16,17,19,22,38,39}){
        place(f,i,lo);
        crossStep(f,i,hi,false,true);
        crossStep(f,i,lo,false,true);
    }
    r.pieces.back().gone=false;++r.revision;
    check(!f.beginClimb(39,hi),"Hop passed through a low ceiling");
    place(f,18,lo);
    check(!f.beginClimb(18,hi),"Climb passed through a low ceiling");
}

void apartment(){
    Room r=loadRoom();Motion m(r);Fauna f(m);
    // A real 27.4 cm furniture face in the apartment mesh.
    const V lo{.42f,.27f,skin},hi{.46f,.27f,.274f+skin};
    place(f,18,lo);
    crossStep(f,18,hi,true,false);
    crossStep(f,18,lo,true,false);
    V stops[6]{};
    for(int j=0;j<6;++j){
        auto h=m.ray({3.46f+j*.04f,.45f,.1f},{0,0,-1},.18f);
        check(h.piece>=0,"Missing kitchen threshold geometry");
        stops[j]=h.point;stops[j].z+=skin;
    }
    check(stops[5].z-stops[0].z>.035f,"Fixture missed the threshold");
    for(int i:{0,3,16,18}){
        place(f,i,stops[0]);
        for(int j:{1,2,3,4,5,4,3,2,1,0}){
            if(std::abs(f.actors[i].feet.z-stops[j].z)<.0005f)f.actors[i].feet=stops[j];
            else crossStep(f,i,stops[j],false,false);
        }
    }
    // Repeat using the real path planner and its coarse off-camera updates.
    // A large body must not stall just before a ramp because the look-ahead
    // of a normal flat steering probe intersects the next slope.
    f.navigation.prepare(r);f.pace.live=true;f.grace=120.f;
    for(auto& a:f.actors){a={};a.state=Critter::Down;}
    for(int i:{0,3,16,18})for(bool reverse:{false,true}){
        V start{3.42f,.63f,skin},goal{3.70f,.63f,.0496f+skin};
        if(reverse)std::swap(start,goal);
        place(f,i,start);
        auto& a=f.actors[i];
        a.goal=a.clue=goal;a.report=20;a.assigned=true;a.turn=1;
        bool used=false;
        for(int k=0;k<1200&&len(goal-a.feet)>.02f;++k){
            f.step(1.f/120,0);used|=a.climb.active;
        }
        check(used&&len(goal-a.feet)<=.02f,"Search did not cross kitchen threshold");
        a={};a.state=Critter::Down;
    }
}
}

int main(){
    vertical();threshold();apartment();
    std::cout<<"Climbs, hops, clearance, destruction and kitchen slopes passed\n";
}
