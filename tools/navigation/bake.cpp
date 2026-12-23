// Build from the full collision geometry rather than the rendered LODs.
#include "../../src/navgrid.hpp"
#include "../../tests/room_fixture.hpp"
#include "../../src/fauna.hpp"
#include <cstdio>
#include <string>
namespace {
using namespace navgrid;

// Triangle-box separating axis test. The three coordinate axes are
// already accounted for by the voxel iteration bounds. Keep all cells
// touching a shared face, even for zero-thickness panels.
constexpr float tolerance=0.000002f;
bool intersects(V c,V a,V b,V d,V normal){
    const V u=a-c,v=b-c,w=d-c;
    auto extent=[](V n){return (step*.5f+tolerance)*(std::abs(n.x)+std::abs(n.y)+std::abs(n.z));};
    if(std::abs(dot(normal,u))>extent(normal))return false;
    for(V edge:{b-a,d-b,a-d}){
        for(V n:{V{0,edge.z,-edge.y},V{-edge.z,0,edge.x},V{edge.y,-edge.x,0}}){
            float p=dot(n,u),q=dot(n,v),r=dot(n,w),h=extent(n);
            if(std::min({p,q,r})>h||std::max({p,q,r})< -h)return false;
        }
    }
    return true;
}
struct Crossing { int column; float height; bool up; };
struct Bake {
    std::vector<Record> records;
    std::vector<int> last=std::vector<int>(cells,-1);
    std::vector<Crossing> crossings;
    int id=0;
    void mark(int key,uint16_t flags=0,float height=0){
        int& slot=last[key];
        if(slot<0||records[slot].piece!=id){
            slot=int(records.size());
            records.push_back({uint32_t(key),uint16_t(id),flags,height});
        }else if(flags==walk){
            auto& r=records[slot];
            if(r.flags!=walk||height>r.top){r.flags=walk;r.top=height;}
        }
    }
    // Intersections of the voxel column's vertical centreline with
    // horizontal and slanted triangles. Use double precision for thin bevels.
    void column(int i,int j,V a,V b,V c,V n){
        V p=center(index(i,j,0));
        double abx=double(b.x)-a.x,aby=double(b.y)-a.y;
        double acx=double(c.x)-a.x,acy=double(c.y)-a.y;
        double det=abx*acy-aby*acx;
        if(std::abs(det)<1.e-15)return;
        double px=double(p.x)-a.x,py=double(p.y)-a.y;
        double u=(px*acy-py*acx)/det, v=(py*abx-px*aby)/det;
        if(u< -1.e-7||v< -1.e-7||u+v>1.0000001)return;
        float h=float(a.z+u*(double(b.z)-a.z)+v*(double(c.z)-a.z));
        crossings.push_back({index(i,j,0),h,det>0});
        if(n.z>=.65f*len(n)&&n.z>0){
            int k=axis(h,origin.z,nz);
            if(k>=0)mark(index(i,j,k),walk,h);
        }
    }
    void triangle(V a,V b,V c){
        const V normal=cross(b-a,c-a);
        int lo[3],hi[3];constexpr int dim[]={nx,ny,nz};
        for(int i=0;i<3;i++){
            lo[i]=std::max(0,int(std::floor((std::min({a[i],b[i],c[i]})-origin[i]-tolerance)/step)));
            hi[i]=std::min(dim[i]-1,int(std::floor((std::max({a[i],b[i],c[i]})-origin[i]+tolerance)/step)));
        }
        for(int j=lo[1];j<=hi[1];++j)for(int i=lo[0];i<=hi[0];++i){
            if(normal.z!=0)column(i,j,a,b,c,normal);
            for(int k=lo[2];k<=hi[2];++k){
                int key=index(i,j,k);
                if(last[key]>=0&&records[last[key]].piece==id)continue;
                if(intersects(center(key),a,b,c,normal))mark(key);
            }
        }
    }
    void fill(){
        // Fill only paired, opposing faces of the SAME piece. Never fill
        // the gap between a desk and the floor, or below an open mesh.
        std::sort(crossings.begin(),crossings.end(),[](auto a,auto b){
            if(a.column!=b.column)return a.column<b.column;
            return a.height!=b.height?a.height<b.height:a.up<b.up;
        });
        int column=-1;
        float start=0;
        for(auto h:crossings){
            if(!h.up){
                if(column!=h.column){column=h.column;start=h.height;}
            }else if(column==h.column){
                int k0=std::max(0,int(std::floor((start-origin.z)/step)));
                int k1=std::min(nz-1,int(std::floor((h.height-origin.z)/step)));
                for(int k=k0;k<=k1;++k){
                    int key=column+k*plane;
                    float z0=center(key).z;
                    if(z0>start&&z0<h.height)mark(key,interior);
                }
                column=-1;
            }
        }
        crossings.clear();
    }
    void build(const Room& room){
        check(room.pieces.size()<=65536,"Too many pieces for navigation grid");
        for(const auto& piece:room.pieces){
            for(int i=piece.first;i<piece.first+piece.count;i+=3){
                triangle(room.pos[room.idx.at(i)],room.pos[room.idx.at(i+1)],room.pos[room.idx.at(i+2)]);
            }
            fill();
            ++id;
        }
        std::sort(records.begin(),records.end(),[](const auto& a,const auto& b){
            return a.cell!=b.cell?a.cell<b.cell:a.piece<b.piece;
        });
    }
};

void save(const Room& room,const std::vector<Record>& records,const char* path){
    Header header;
    header.roomTag=roomTag(room);
    header.count=uint32_t(records.size());header.checksum=checksum(records);
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(&header),sizeof header);
    out.write(reinterpret_cast<const char*>(records.data()),sizeof(Record)*records.size());
    out.close();
    check(out.good(),"Could not save navigation grid");
}
void verifyGeometry(){
    for(int i=0;i<cells;++i)check(cell(center(i))==i,"Grid centre did not round trip");
    constexpr int size[]={nx,ny,nz};
    for(int dim=0;dim<3;++dim){
        float start=origin[dim];
        for(int k=0;k<=size[dim];++k){
            float p=start+step*k;
            check(axis(p,start,size[dim])==(k<size[dim]?k:-1),"Wrong cell on voxel boundary");
            check(axis(std::nextafter(p,-INFINITY),start,size[dim])==k-1,"Wrong cell under voxel boundary");
        }
    }
    check(cell({NAN,0,0})<0&&cell({1,INFINITY,0})<0,"Nonfinite position accepted");
    check(z(cell({0,0,0}))==2&&z(cell({0,0,.0395f}))==3,"Wrong ground elevation");

    Bake test;
    // One 0.2 m high slab with a top surface and a cavity beneath it.
    const V c=center(index(33,44,25));
    V a=c+V{-.18f,-.18f,0},b=c+V{.18f,-.18f,0},d=c+V{0,.18f,0};
    const V dz{0,0,.20f};
    test.triangle(a,d,b);test.triangle(a+dz,b+dz,d+dz);test.fill();
    auto flags=[&](int key){
        int r=test.last[key];
        return r==-1?-1:int(test.records.at(r).flags);
    };
    check(flags(cell(c))==0&&flags(cell(c+dz))==walk,"Underside classified as a floor");
    check(flags(cell(c+dz*.5f))==interior&&flags(cell(c-dz*.5f))<0,"Slab fill exceeded its paired faces");
    check(flags(cell(c+V{.16f,.16f,0}))<0,"Triangle bounding box blocked a clear corner");
    int oldSlot=test.last[cell(c+dz)];
    test.id++;
    test.triangle(a+dz,b+dz,d+dz);test.fill();
    check(test.records.at(oldSlot).piece==0&&test.records.at(test.last[cell(c+dz)]).piece==1,
          "Overlapping pieces lost independent occupancy");
}

void verifyConnectivity(const std::vector<Record>& records){
    // Keep inside the physical room and below the wall tops. Reaching the
    // kitchen by leaving the building or going over a wall would be a false pass.
    auto indoors=[](V p){
        const float ymax=p.x>3.62f?2.71f:p.x>1.47f?2.41f:p.x<-.805f?2.186f:1.92f;
        return p.x>=-1.35f&&p.x<6.08f&&p.y>=(p.x>3.62f?-1.46f:-1.4f)&&
               p.y<ymax&&p.z>.005f&&p.z<2.08f;
    };
    std::vector<uint8_t> occupied(cells),connected(cells);
    std::vector<float> surface(cells,-1);
    for(auto r:records){
        occupied[r.cell]=1;
        if(r.flags==walk)surface[r.cell]=std::max(surface[r.cell],r.top);
    }
    std::vector<int> queue;
    auto add=[&](int key){
        if(unsigned(key)<cells&&!occupied[key]&&!connected[key]&&indoors(center(key))){
            connected[key]=1;queue.push_back(key);
        }
    };
    add(cell({1.6f,.34f,1.f}));
    for(size_t i=0;i<queue.size();++i)
        for(int stride:{-plane,-nx,-1,1,nx,plane})add(queue[i]+stride);
    int exposed=0;
    for(int key:queue)exposed+=surface.at(key-plane)>-1;
    check(queue.size()>500000&&exposed>15000,"Apartment lost a major connected region");
    check(occupied[cell({-.25f,1.95f,1.f})]&&occupied[cell({0,-1.43f,1.f})],
          "Permanent wall lost occupancy");
    const V spots[]={{1.605f,.344f,.00004f},{.346f,-.184f,.480f},{.674f,-.353f,.00004f},
        {1.482f,-.305f,.00004f},{2.039f,-.772f,.755f},{-.092f,.671f,.00004f},
        {2.53f,.541f,.00004f},{4.645f,.094f,.03956f},{4.544f,-.492f,.03956f}};
    auto verify=[&](V p,bool floor){
        const int key=cell(p);
        check(key>=0,"Home outside grid");
        bool air=false,ground=false;
        for(int k=z(key)-2;k<=z(key)+2;k++)
            for(int j=y(key)-1;j<=y(key)+1;j++)
                for(int i=x(key)-1;i<=x(key)+1;i++){
                    if(!valid(i,j,k))continue;
                    int at=index(i,j,k);
                    if(!connected[at])continue;
                    V point=center(at);
                    if(len(point-p)<.06f)air=true;
                    point.z=surface.at(at-plane);
                    if(len(point-p)<.035f)ground=true;
                }
        check(air,"No reachable air near spawn");
        if(floor)check(ground,"No reachable support near ground spawn");
    };
    for(V p:spots)verify(p,true);
    for(int i=0;i<speciesCount;i++)verify(wildlife[i].home,!airborne(i));
    printf("PASS %zu air cells in main component, %d exposed supports, 9 spawns and 40 nests\n",
           queue.size(),exposed);
}
}
int main(int argc,char** argv)try{
    const bool verify=argc>1&&std::string(argv[1])=="--check";
    const int arg=verify?2:1;
    check(argc<=arg+1,"Usage: nav_bake [--check] [path]");
    const char* path=argc>arg?argv[arg]:"assets/apartment.nav";
    const auto room=loadRoom();
    Bake bake;bake.build(room);
    if(!verify)save(room,bake.records,path);
    auto records=navgrid::load(room,path);
    check(records.size()==bake.records.size()&&
          checksum(records)==checksum(bake.records),"Grid does not match full resolution mesh");
    verifyGeometry();
    verifyConnectivity(records);
    int voxels=0,last=-1,interiors=0,walkable=0,multi=0;
    for(auto& r:records){
        if(int(r.cell)!=last)++voxels;
        else ++multi;
        last=r.cell;interiors+=r.flags==interior;walkable+=r.flags==walk;
    }
    printf("records=%zu occupied=%d walk=%d interior=%d extra=%d hash=%08x\n",records.size(),voxels,walkable,interiors,multi,checksum(records));
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
