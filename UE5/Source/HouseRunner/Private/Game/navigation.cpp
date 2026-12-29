#include "navigation.hpp"
#include "navgrid.hpp"
#include <algorithm>
#include <array>
#include <queue>
#include <bit>

namespace {
using namespace navgrid;
constexpr int indoor=55; // Below the roof slab of the scanned apartment.
// Flyers can also use the air over a breached roof, up to 2.46 m. A column
// of occupancy bits must fit in 64 layers.
constexpr int depth=64;
constexpr int span=depth*plane;
constexpr uint64_t lower=(uint64_t(1)<<indoor)-1;
// A breach is a column that is clear from under the ceiling to above it.
constexpr int shaftLow=53,shaftHigh=58;
constexpr uint64_t shaftMask=((uint64_t(1)<<(shaftHigh+1))-1)&~((uint64_t(1)<<shaftLow)-1);
constexpr int cx=(nx+3)/4,cy=(ny+3)/4;
int block(int id){return x(id)/4+cx*(y(id)/4+cy*(z(id)/4));}
bool inside(int id){
    if(unsigned(id)>=unsigned(span))return false;
    V p=center(id);
    return p.z>=-.00001f&&apartmentBounds::contains(p);
}
uint64_t bit(int id){return uint64_t(1)<<z(id);}
struct Edge {
    int id,cost,rank;
    bool operator<(const Edge& b)const{
        if(rank!=b.rank)return rank>b.rank;
        if(cost!=b.cost)return cost<b.cost;
        return id>b.id;
    }
};
}

struct Navigation::Grid {
    std::vector<Record> records;
    std::vector<std::vector<int>> pieces;
    std::vector<int> first,parents,costs,touched;
    std::vector<unsigned char> gone,blocks;
    std::vector<uint64_t> solid,surfaces;
    std::vector<float> tops;
    std::vector<Edge> queue;
    std::vector<int> path,breaches;
    uint64_t revision;

    explicit Grid(const Room& room):records(load(room)),pieces(room.pieces.size()),
        first(span+1),parents(span),costs(span),gone(pieces.size()),
        blocks(cx*cy*((depth+3)/4)),solid(plane),surfaces(plane),tops(span,-10),revision(room.revision){
        for(size_t i=0;i<pieces.size();i++)gone[i]=room.pieces[i].gone;
        for(const Record& r:records)if(r.cell<span){
            pieces[r.piece].push_back(int(r.cell));++first[r.cell+1];
        }
        for(int cell=0;cell<span;++cell){
            first[cell+1]+=first[cell];
            if(first[cell+1]!=first[cell])update(cell);
        }
        findBreaches();
        touched.reserve(8192);queue.reserve(2048);
    }
    void update(int id){
        const uint64_t mask=bit(id);
        auto& col=solid[id%plane];auto& floor=surfaces[id%plane];
        const bool before=(col&mask)!=0;
        col&=~mask;floor&=~mask;tops[id]=-10;
        for(int k=first[id];k<first[id+1];k++){
            const Record& r=records[k];
            if(gone[r.piece])continue;
            col|=mask;
            if(r.flags&walk){floor|=mask;tops[id]=std::max(tops[id],r.top);}
        }
        const bool after=(col&mask)!=0;
        if(after!=before&&z(id)<indoor)blocks[block(id)]+=after?1:-1;
    }
    void sync(const Room& room){
        if(revision==room.revision)return;
        // A volley changes a subset of columns. Re-evaluate every contributor
        // to the affected voxels, including co-located, intact wall pieces.
        for(size_t i=0;i<pieces.size();++i)if(room.pieces[i].gone!=bool(gone[i])){
            gone[i]=room.pieces[i].gone;
            for(int id:pieces[i])update(id);
        }
        findBreaches();
        revision=room.revision;
    }
    void findBreaches(){
        breaches.clear();
        for(int c=0;c<plane;++c)if(!(solid[c]&shaftMask)&&inside(c+shaftLow*plane))breaches.push_back(c);
    }
    bool open(int id)const{
        return inside(id)&&!(solid[id%plane]&bit(id));
    }
    V point(int id,bool air)const{
        V p=center(id);
        if(!air)p.z=tops[id]+.000036f;
        return p;
    }
    bool standing(int id)const{
        return inside(id)&&z(id)<indoor&&tops[id]>-.01f&&!(solid[id%plane]&lower&(bit(id)<<1));
    }
    int snap(V p,bool air,bool start,int top)const{
        // Find a legal cell around an approximate hint. Ground and air
        // projections use different heights, even in the same XY column.
        const int a=int((p.x-origin.x)/step),b=int((p.y-origin.y)/step),c=int((p.z-origin.z)/step);
        int best=-1,limit=start?3:5;
        float distance=100;
        for(int r=0;r<=limit;r++){
            for(int v=-r;v<=r;v++)for(int u=-r;u<=r;u++){
                if(std::max(std::abs(u),std::abs(v))!=r||!navgrid::valid(a+u,b+v,0))continue;
                int column=index(a+u,b+v,0);
                if(air){
                    for(int j=std::max(0,c-limit);j<=std::min(top-1,c+limit);++j){
                        const int cell=column+plane*j;
                        if(!open(cell))continue;
                        V d=center(cell)-p;
                        if(dot(d,d)<distance){distance=dot(d,d);best=cell;}
                    }
                }else{
                    for(uint64_t bits=surfaces[column];bits;bits&=bits-1){
                        int cell=column+plane*std::countr_zero(bits);
                        if(!standing(cell))continue;
                        V d=point(cell,false)-p;
                        if(start&&std::abs(d.z)>.017f)continue;
                        d.z*=start?3.f:1.2f;
                        if(dot(d,d)<distance){distance=dot(d,d);best=cell;}
                    }
                }
            }
            if(distance<r*r*step*step*.65f)break;
        }
        return best;
    }
    bool solve(V from,V goal,bool air,float climb,PathPlan& out,bool hops){
        // Indoor searches never look above the ceiling.
        const int top=air&&std::max(from.z,goal.z)>roofline?depth:indoor;
        const int start=snap(from,air,true,top),end=snap(goal,air,false,top);
        if(start<0||end<0)return false;
        // Weighted A* with a bounded search window. In empty 16 cm blocks
        // add express edges across both blocks. At furniture boundaries
        // fall back to individual 4 cm cells. No diagonal corner cutting.
        const int ex=x(end),ey=y(end),ez=z(end);
        auto distance=[&](int n){
            return std::abs(x(n)-ex)+std::abs(y(n)-ey)+std::abs(z(n)-ez);
        };
        for(int n:touched)costs[n]=0;
        touched.clear();queue.clear();
        auto push=[&](int n,int cost,int prev){
            if(costs[n]&&costs[n]<=cost)return;
            if(!costs[n])touched.push_back(n);
            parents[n]=prev;costs[n]=cost;
            queue.push_back({n,cost,cost+13*distance(n)});
            std::push_heap(queue.begin(),queue.end());
        };
        push(start,1,-1);
        int best=start,bestDist=distance(start);
        const int avoid=out.avoidFor>0?cell(out.avoid):-1;
        int budget=air?4608:2400;
        while(!queue.empty()&&--budget>0){
            std::pop_heap(queue.begin(),queue.end());
            auto front=queue.back();queue.pop_back();
            const int n=front.id;
            if(costs[n]!=front.cost)continue;
            int dist=distance(n);
            if(dist<bestDist){bestDist=dist;best=n;}
            if(n==end)break;
            if(air){
                // Block counts stop at the ceiling. Cross it one cell at a time.
                bool wide=blocks[block(n)]==0&&(top==indoor||z(n)<indoor-3);
                for(int d:{1,-1,nx,-nx,plane,-plane}){
                    int next=n+d;
                    if(!open(next)||z(next)>=top||next==avoid)continue;
                    push(next,front.cost+10,n);
                    if(wide&&inside(n+4*d)&&z(n+4*d)<(top==indoor?indoor:indoor-3)&&!blocks[block(n+4*d)]&&
                       inside(n+2*d)&&inside(n+3*d)&&
                       std::abs(x(n+4*d)-x(n))+std::abs(y(n+4*d)-y(n))+std::abs(z(n+4*d)-z(n))==4&&
                       avoid!=n+2*d&&avoid!=n+3*d&&avoid!=n+4*d)
                        push(n+4*d,front.cost+40,n);
                }
            }else{
                for(int d:{1,-1,nx,-nx}){
                    const int col=(n+d)%plane;
                    const int k=z(n);
                    for(uint64_t bits=surfaces[col];bits;bits&=bits-1){
                        int h=std::countr_zero(bits),next=col+h*plane;
                        if(next==avoid||!standing(next))continue;
                        const float rise=std::abs(tops[n]-tops[next]);
                        if(rise>climb+.0001f)continue;
                        // Beyond a short step, a climb needs a continuous
                        // face on the high side and headroom on the low side.
                        if(rise>.081f){
                            int low=h>k?n:next, high=h>k?next:n;
                            uint64_t shaft=bit(high)*2-bit(low)*2;
                            if((solid[low%plane]&shaft)||(solid[high%plane]&shaft)!=shaft)continue;
                        }
                        // A hop needs takeoff, a clear arc and a landing.
                        // Prefer a short level detour to repeated jumps.
                        const int vertical=std::abs(h-k)*(hops?27:15);
                        const int lip=rise>.005f?(hops?55:12):0;
                        push(next,front.cost+10+vertical+lip,n);
                    }
                }
            }
        }
        // A disconnected destination may still have a useful approach,
        // e.g. the ground under a tabletop. A stalled approach triggers
        // reassignment rather than an implicit success.
        if(best!=end&&(best==start||bestDist>distance(start)-2))return false;
        path.clear();
        for(int n=best;n!=-1;n=parents[n])path.push_back(n);
        out.clear();
        V old=from;
        int previous=0;
        for(auto it=path.rbegin();it!=path.rend();++it){
            int n=*it;
            V pt=point(n,air);
            int delta=it==path.rbegin()?0:n-*(it-1);
            if(previous&&previous==delta&&!out.points.empty()&&
               (air||(std::abs(pt.z-old.z)<.001f&&out.points.size()>=2&&std::abs(old.z-out.points[out.points.size()-2].z)<.001f)))out.points.back()=pt;
            else out.points.push_back(pt);
            old=pt;previous=delta;
        }
        out.destination=goal;out.generation=revision;out.valid=true;
        return true;
    }
};

Navigation::Navigation()=default;
Navigation::~Navigation()=default;
void Navigation::prepare(const Room& room){
    // Isolated test arenas contain no apartment assets. A missing or
    // mismatched production bake is a load error, never a silent fallback.
    if(!grid&&room.pieces.size()>1000)grid=std::make_unique<Grid>(room);
    if(grid)grid->sync(room);
}
bool Navigation::plan(const Room& room,V from,V clue,bool fly,float climb,PathPlan& track,bool hops){
    prepare(room);
    if(!grid)return false;
    if(fly&&(from.z>roofline)!=(clue.z>roofline))return cross(room,from,clue,climb,track);
    // Coarse zone transition at the kitchen doorway. Snap the portal to
    // today's mesh before solving either leg. Open sight uses the direct
    // follower instead. If the doorway is lost, try the whole grid. The
    // open roof has no such wall between its two halves.
    if(from.z<=roofline&&((from.x<3.56f&&clue.x>3.72f)||(clue.x<3.56f&&from.x>3.72f))){
        const V gate{3.62f,.63f,fly?clamp((from.z+clue.z)*.5f,.20f,1.38f):.047f};
        PathPlan first;
        first.avoid=track.avoid;first.avoidFor=track.avoidFor;
        if(grid->solve(from,gate,fly,climb,first,hops)&&len(first.points.back()-gate)<.09f&&
           grid->solve(first.points.back(),clue,fly,climb,track,hops)){
            track.points.insert(track.points.begin(),first.points.begin(),first.points.end());
            return true;
        }
    }
    return grid->solve(from,clue,fly,climb,track,hops);
}
// Enter or leave through a breach. As at the kitchen doorway, solve a leg on
// each side of it. Try the shortest few that are clearly apart.
bool Navigation::cross(const Room& room,V from,V clue,float climb,PathPlan& track){
    const bool leaving=from.z>roofline;
    std::array<V,3> tried{};
    for(int n=0;n<int(tried.size());++n){
        float best=100;V low{};
        for(int c:grid->breaches){
            const V p=center(c+shaftLow*plane);
            float total=len(p-from)+len(p-clue);
            for(int k=0;k<n;++k)if(len(p-tried[k])<.25f)total=100;
            if(total<best){best=total;low=p;}
        }
        if(best>=100)return false;
        tried[n]=low;
        const V high=low+V{0,0,(shaftHigh-shaftLow)*step};
        const V near=leaving?high:low,far=leaving?low:high;
        PathPlan first;
        first.avoid=track.avoid;first.avoidFor=track.avoidFor;
        // Partial paths are useful during a search, but the vertical leg
        // must start in the open shaft rather than an adjacent cell.
        if(plan(room,from,near,true,climb,first)&&cell(first.points.back())==cell(near)&&
           plan(room,far,clue,true,climb,track)){
            track.points.insert(track.points.begin(),first.points.begin(),first.points.end());
            return true;
        }
    }
    return false;
}
bool Navigation::overhead(const Room& room,V at){
    // Quantized reports put a player just under the slab at 2.108 m. Look
    // down from above only if the opening is close by.
    if(at.z<2.07f)return false;
    prepare(room);
    if(!grid)return false;
    for(int c:grid->breaches){
        const V p=center(c);
        if(at.z>roofline||steady::hypot(p.x-at.x,p.y-at.y)<.35f)return true;
    }
    return false;
}
bool Navigation::follows(const Room& room,V at,V* approach){
    if(approach)*approach=at;
    if(at.z<=roofline)return true;
    // Without the apartment grid, hunters only steer by sight.
    prepare(room);
    if(!grid)return true;
    // A partial search route cannot establish reachability. Require the
    // actual goal cell, allowing for the roof slab and one cell of clearance.
    if(!apartmentBounds::contains(at))return false;
    const int goal=grid->snap(at,true,false,depth);
    if(goal<0||center(goal).z<=roofline||len(center(goal)-at)>2*step)return false;
    PathPlan route;
    if(!plan(room,{.5f,0,1.2f},at,true,.04f,route)||cell(route.points.back())!=goal)return false;
    if(approach)*approach=route.points.back();
    return true;
}
bool Navigation::passable(const Room& room,V position){
    prepare(room);return grid&&grid->open(navgrid::cell(position));
}
