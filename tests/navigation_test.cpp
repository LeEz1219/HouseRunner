// Run from the extracted game directory alongside the room and grid assets.
#include "room_fixture.hpp"
#include "../src/navigation.hpp"
#include "../src/navgrid.hpp"

namespace {
constexpr V spawn[]={{1.605f,.344f,.00004f},{.346f,-.184f,.480f},{.674f,-.353f,.00004f},
    {1.482f,-.305f,.00004f},{2.039f,-.772f,.755f},{-.092f,.671f,.00004f},
    {2.53f,.541f,.00004f},{4.645f,.094f,.03956f},{4.544f,-.492f,.03956f}};
void pathCheck(Navigation& nav,const Room& room,V from,V to,bool fly){
    constexpr float climb=.04f;
    PathPlan p;
    check(nav.plan(room,from,to,fly,climb,p),"No path between connected spawn areas");
    check(p.valid&&!p.points.empty()&&p.generation==room.revision,"Stale or empty plan");
    check(len(p.points.front()-from)<.061f,"Start snapped too far");
    check(len(p.points.back()-to)<.061f,"Partial path instead of reachable destination");
    for(size_t i=0;i<p.points.size();++i){
        V q=p.points[i],prev=i?p.points[i-1]:q;
        V delta=q-prev;
        check(navgrid::cell(q)>=0&&q.z>=-.0011f&&q.z<2.10f,"Path left apartment");
        check(std::abs(delta.x)<.001f||std::abs(delta.y)<.001f,"Crossed row boundary diagonally");
        if(fly){
            // The path compressor can replace many collinear steps by one.
            // Probe at quarter-cell spacing to catch skipped wall voxels.
            int steps=std::max(1,int(std::ceil(len(delta)/(navgrid::step*.25f))));
            for(int t=0;t<=steps;t++)
                check(nav.passable(room,mix(prev,q,float(t)/steps)),"Flight path crosses a solid cell");
        }else{
            check(std::abs(delta.z)<climb+.0001f,"Ground path jumps over a high lip");
            if(std::abs(delta.z)>.001f)check(len(delta)<.060f,"Ground path skips climb");
            // At every original column there must be a solid floor under
            // the feet and an empty cell for the body.
            int steps=std::max(1,int(std::lround(std::max(std::abs(delta.x),std::abs(delta.y))/navgrid::step)));
            for(int t=0;t<=steps;t++){
                V foot=mix(prev,q,float(t)/steps)-V{0,0,.000036f};
                check(!nav.passable(room,foot),"Unsupported ground path");
                check(nav.passable(room,foot+V{0,0,navgrid::step}),"Blocked ground path");
            }
        }
    }
}
void invalidate(Navigation& nav,Room& room){
    // Remove a tabletop tile and ensure a fresh query sees both the gap
    // and the restored support after repair. Other pieces stay intact.
    const auto records=navgrid::load(room);
    int single=-1,shared=-1;
    for(size_t i=0;i<records.size();++i){
        const auto& r=records[i];
        if(room.pieces[r.piece].flags&1)continue;
        bool other=(i&&records[i-1].cell==r.cell)||(i+1<records.size()&&records[i+1].cell==r.cell);
        V p=navgrid::center(r.cell);
        if(other&&shared<0&&len(p-spawn[1])<.3f)shared=int(i);
        if(!other&&r.flags==navgrid::walk&&std::abs(r.top-.48f)<.0001f&&
           len(p-spawn[1])<.3f&&nav.passable(room,p+V{0,0,.04f}))single=int(i);
    }
    check(single>=0&&shared>=0,"No eligible single or shared voxel");
    for(int i:{single,shared}){
        const auto& r=records[i];V p=navgrid::center(r.cell);
        check(!nav.passable(room,p),"Missed intact piece");
        room.pieces[r.piece].gone=true;++room.revision;
        check(nav.passable(room,p)==(i==single),"Destruction ignored or erased an overlapping blocker");
        pathCheck(nav,room,spawn[1],spawn[2],true);
        room.pieces[r.piece].gone=false;++room.revision;
        check(!nav.passable(room,p),"Restored piece stale in planner");
    }
}
}
int main()try{
    Room room=loadRoom();Navigation nav;
    nav.prepare(room);check(nav.ready(),"Missing grid");
    for(int i=0;i<9;++i)for(int j=0;j<9;++j)if(i!=j)
        pathCheck(nav,room,spawn[i],spawn[j],true);
    constexpr int floor[]={0,2,3,5,6,7,8};
    for(int i:floor)for(int j:floor)if(i!=j)pathCheck(nav,room,spawn[i],spawn[j],false);
    PathPlan approach;
    if(nav.plan(room,spawn[0],spawn[4],false,.04f,approach)){
        check(!approach.points.empty()&&len(approach.points.back()-spawn[4])>.1f,
              "Ground walker reached high desk without a climb");
        for(size_t i=1;i<approach.points.size();++i)
            check(std::abs(approach.points[i].z-approach.points[i-1].z)<=.0401f,"Impossible step on partial path");
    }
    invalidate(nav,room);
    std::cout<<"PASS navigation, 72 directed flights, 42 ground paths, threshold, overlapping pieces and repair\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
