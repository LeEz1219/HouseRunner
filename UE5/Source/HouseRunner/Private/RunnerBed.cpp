#include "RunnerBed.h"
#include "Game/common.hpp"

namespace Runner
{
namespace
{
using Point=std::array<float,3>;
float turn(const Point& a,const Point& b,const Point& c)
{
    return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
}

// The 4 x 5 upholstered sections have convex plan outlines, including
// four rounded corners. Project each separately so a removed piece leaves
// its own opening, even when the exposed cut in its neighbor has no cap.
BedSection makeSection(const Room& room,int id,V lo,V hi)
{
    const auto& part=room.pieces[id];
    constexpr float base=-.00025f,shoulder=.024f,top=.0375f;
    std::vector<Point> points;
    points.reserve(part.count);
    for(int i=part.first;i<part.first+part.count;++i){
        const V p=room.pos[room.idx[i]];
        points.push_back({p.x,p.y,base});
    }
    std::sort(points.begin(),points.end());
    points.erase(std::unique(points.begin(),points.end()),points.end());
    BedSection result{id,{part.lo.x,part.lo.y,base},{part.hi.x,part.hi.y,top},{},{}};
    auto& hull=result.vertices;
    auto append=[&](const Point& p,size_t start){
        while(hull.size()>start+1 && turn(hull[hull.size()-2],hull.back(),p)<=0)
            hull.pop_back();
        hull.push_back(p);
    };
    for(const auto& p:points)append(p,0);
    const size_t last=hull.size()-1;
    for(auto it=points.rbegin()+1;it!=points.rend();++it)append(*it,last);
    hull.pop_back();
    const int n=int(hull.size());
    hull.reserve(3*n);
    for(int i=0;i<n;++i)hull.push_back({hull[i][0],hull[i][1],shoulder});
    // Taper only the outer 100 mm of the assembled bed. The same function
    // on either side of a split keeps the cut faces aligned. At the outline
    // the inset reaches 8 mm, beneath the rolled fabric edge.
    for(int i=0;i<n;++i){
        Point p=hull[i];
        for(int k=0;k<2;++k)
            p[k]+=.08f*(clamp(p[k],lo[k]+.1f,hi[k]-.1f)-p[k]);
        p[2]=top;
        hull.push_back(p);
    }
    auto& ix=result.indices;
    for(int i=0;i<n;++i){
        const int j=(i+1)%n;
        for(int offset:{0,n}){
            int a=offset+i,b=offset+j;
            ix.insert(ix.end(),{a,b,n+b,a,n+b,n+a});
        }
        if(i>0&&j!=0)ix.insert(ix.end(),{0,j,i,2*n,2*n+i,2*n+j});
    }
    return result;
}
}

std::vector<BedSection> BuildBedSections(const Room& room)
{
    std::vector<BedSection> sections;
    V lo{100,100,100},hi{-100,-100,-100};
    for(const auto& p:room.pieces)if(p.group==405){
        for(int k=0;k<2;++k){
            lo[k]=std::min(lo[k],p.lo[k]);
            hi[k]=std::max(hi[k],p.hi[k]);
        }
    }
    for(int i=0;i<int(room.pieces.size());++i){
        const auto& part=room.pieces[i];
        if(part.group==405 && part.count>=3)sections.push_back(makeSection(room,i,lo,hi));
    }
    return sections;
}

bool BedSection::contains(float x,float y,float z) const
{
    if(z<lo[2]||z>hi[2]||x<lo[0]||x>hi[0]||y<lo[1]||y>hi[1])return false;
    // Do not materialize in a pocket between the taper and the textile.
    const int n=ringSize();
    for(int i=0;i<n;++i)
        if(turn(vertices[i],vertices[(i+1)%n],{x,y,z})<0)return false;
    return n>=3;
}
}
