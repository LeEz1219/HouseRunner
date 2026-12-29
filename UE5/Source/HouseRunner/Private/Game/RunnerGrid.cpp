#include "navgrid.hpp"

namespace navgrid
{
namespace
{
constexpr float pad=.000002f;
struct FaceHit{int column;float height;bool up;};

// Clip to the vertical prism of an occupied column. Projecting the
// resulting convex polygon on Z gives an interval of occupied cells.
int clipSide(const V* input,int count,V* output,int dim,float sign,float bound)
{
    if(count==0)return 0;
    V prev=input[count-1];
    float d=(prev[dim]-bound)*sign;
    int total=0;
    for(int i=0;i<count;++i)
    {
        const V next=input[i];
        float e=(next[dim]-bound)*sign;
        if((d>0)!=(e>0) && d!=0 && e!=0)
            output[total++]=mix(prev,next,d/(d-e));
        if(e>=0)output[total++]=next;
        prev=next;
        d=e;
    }
    return total;
}
}

void updateSculpted(const Room& room,std::vector<Record>& records)
{
    auto changed=[&](int id){return room.pieces[id].first!=room.survey[id].first;};
    std::erase_if(records,[&](const Record& r){return changed(r.piece);});
    std::vector<int> slots(cells,-1);
    std::vector<FaceHit> crossings;
    for(int id=0;id<int(room.pieces.size());++id)
    {
        const Piece& part=room.pieces[id];
        if(part.retired() || !changed(id))continue;
        auto mark=[&](int key,uint16_t flags=0,float top=0)
        {
            int& pos=slots[key];
            if(pos<0 || records[pos].piece!=id)
            {
                pos=int(records.size());
                records.push_back({uint32_t(key),uint16_t(id),flags,top});
            }
            else if(flags==walk && (records[pos].flags!=walk || top>records[pos].top))
                records[pos]={uint32_t(key),uint16_t(id),walk,top};
        };
        crossings.clear();
        for(int t=part.first;t<part.first+part.count;t+=3)
        {
            V a=room.pos[room.idx[t]],b=room.pos[room.idx[t+1]],c=room.pos[room.idx[t+2]];
            V ab=b-a,ac=c-a,n=cross(ab,ac);
            auto gridAt=[](float p,int d){return int(std::floor((p-origin[d])/step));};
            int i0=std::max(0,gridAt(std::min({a.x,b.x,c.x})-pad,0));
            int j0=std::max(0,gridAt(std::min({a.y,b.y,c.y})-pad,1));
            int i1=std::min(nx-1,gridAt(std::max({a.x,b.x,c.x})+pad,0));
            int j1=std::min(ny-1,gridAt(std::max({a.y,b.y,c.y})+pad,1));
            for(int j=j0;j<=j1;++j)for(int i=i0;i<=i1;++i)
            {
                int key=index(i,j,0);
                V q=center(key);
                V p[10]={a,b,c},tmp[10];
                int count=3;
                if(i0!=i1 || j0!=j1)
                {
                    const float half=step*.5f+pad;
                    count=clipSide(p,count,tmp,0,1,q.x-half);
                    count=clipSide(tmp,count,p,0,-1,q.x+half);
                    count=clipSide(p,count,tmp,1,1,q.y-half);
                    count=clipSide(tmp,count,p,1,-1,q.y+half);
                    if(!count)continue;
                }
                float lo=p[0].z,hi=lo;
                for(int h=1;h<count;++h){lo=std::min(lo,p[h].z);hi=std::max(hi,p[h].z);}
                int k0=std::max(0,gridAt(lo-pad,2)),k1=std::min(nz-1,gridAt(hi+pad,2));
                for(int k=k0;k<=k1;++k)mark(key+k*plane);

                if(n.z==0)continue;
                V aq=q-a;
                float u=cross(aq,ac).z/n.z,v=cross(ab,aq).z/n.z;
                if(u<-.000001f || v<-.000001f || u+v>1.000001f)continue;
                float height=a.z+ab.z*u+ac.z*v;
                crossings.push_back({key,height,n.z>0});
                int k=axis(height,origin.z,nz);
                if(k>=0 && n.z>=.65f*len(n))mark(key+k*plane,walk,height);
            }
        }
        std::sort(crossings.begin(),crossings.end(),[](FaceHit a,FaceHit b)
        {
            if(a.column!=b.column)return a.column<b.column;
            if(a.height!=b.height)return a.height<b.height;
            return a.up<b.up;
        });
        int column=-1;
        float lower=0;
        for(const FaceHit& h:crossings)
        {
            if(!h.up){column=h.column;lower=h.height;continue;}
            if(column!=h.column)continue;
            for(int key=column;key<cells;key+=plane)
            {
                float height=center(key).z;
                if(height>=h.height)break;
                if(height>lower)mark(key,interior);
            }
            column=-1;
        }
    }
    std::sort(records.begin(),records.end(),[](const Record& a,const Record& b)
    {
        return a.cell==b.cell?a.piece<b.piece:a.cell<b.cell;
    });
}
}
