#include "motion.hpp"
#include "../RunnerWorld.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <type_traits>
#include <vector>

namespace {
constexpr V Z{0,0,1};
constexpr float defaultRadius=.00345f;
struct Spot {float x,y,z,yaw,pitch;};
static constexpr Spot locations[]={
    {1.605f,.344f,.00004f,-2.44f,.207f},
    {.346f,-.184f,.480f,-1.245f,.14f},
    {.674f,-.353f,.00004f,-1.436f,.102f},
    {1.482f,-.305f,.00004f,-2.46f,.139f},
    {2.039f,-.772f,.755f,1.09f,.165f},
    {-.092f,.671f,.00004f,.075f,.215f},
    {2.53f,.541f,.00004f,.04f,.202f},
    {4.645f,.094f,.03956f,.066f,.2f},
    {4.544f,-.492f,.03956f,1.714f,.167f}
};
V flat(V v, V n){return v-n*dot(v,n);}
// Supplement source clearance with the current UE surface (including shape
// edits and damage). Headless runs still use the complete source solver.
float nativeClearance(V a,V b,float radius){
    return Runner::Collision ? Runner::Collision->Clearance({a.x,a.y,a.z},{b.x,b.y,b.z},radius) : 1.f;
}
float size2(V v){return dot(v,v);}
// Minimal rotation of a tangent vector from one contact plane to the next.
V carry(V v,V n,V m){
    float d=dot(n,m);
    if(d<-.99999f)return unit(flat(v,m),v);
    V axis=cross(n,m);
    return unit(flat(v*d+cross(axis,v)+axis*(dot(axis,v)/(1+d)),m),v);
}
V vmin(V a,V b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
V vmax(V a,V b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
struct Bounds {
    V lo{100,100,100},hi{-100,-100,-100};
    void add(Bounds b){lo=vmin(lo,b.lo);hi=vmax(hi,b.hi);}
    bool overlaps(Bounds b)const{
        return hi.x>=b.lo.x&&hi.y>=b.lo.y&&hi.z>=b.lo.z&&lo.x<=b.hi.x&&lo.y<=b.hi.y&&lo.z<=b.hi.z;
    }
    float center2(int axis)const{return lo[axis]+hi[axis];}
};
struct Ray {
    V p,d;
    float limit;
    bool overlaps(Bounds b)const{
        float near=0,far=limit;
        for(int i=0;i<3;++i){
            float dir=d[i],a=b.lo[i]-p[i],z=b.hi[i]-p[i];
            if(std::abs(dir)<1e-10f){
                if(a>0||z<0)return false;
            }else{
                a/=dir;z/=dir;
                if(a>z)std::swap(a,z);
                near=std::max(near,a);far=std::min(far,z);
                if(near>far)return false;
            }
        }
        return true;
    }
};
// Expand the full swept path by the collider radius during BVH traversal.
// A clear centre ray alone would accept a gap too small for the ghost.
struct Corridor {
    Ray line;
    V pad;
    bool overlaps(Bounds b)const{
        return line.limit>0&&line.overlaps({b.lo-pad,b.hi+pad});
    }
};
struct Tree {
    struct Node {Bounds box;int begin,end,next;};
    std::vector<int> order;
    std::vector<Node> nodes;
    void split(const std::vector<Bounds>& boxes,int begin,int end){
        Bounds box;
        for(int n=begin;n<end;++n)box.add(boxes[order[n]]);
        int id=int(nodes.size());
        nodes.push_back({box,begin,end,id+1});
        if(end-begin<=10){
            // nth_element leaves the order inside each half to the library.
            // Restore it, or equal contacts resolve differently per platform.
            std::sort(order.begin()+begin,order.begin()+end);
            return;
        }
        V extent=box.hi-box.lo;
        int axis=extent.x>=extent.y?0:1;
        if(extent.z>extent[axis])axis=2;
        int mid=(begin+end)/2;
        std::nth_element(order.begin()+begin,order.begin()+mid,order.begin()+end,
            [&](int a,int b){
                const float ca=boxes[a].center2(axis),cb=boxes[b].center2(axis);
                return ca!=cb?ca<cb:a<b;
            });
        split(boxes,begin,mid);split(boxes,mid,end);
        nodes[id].next=int(nodes.size());
        nodes[id].end=begin;
    }
    void init(const std::vector<Bounds>& boxes){
        order.resize(boxes.size());std::iota(order.begin(),order.end(),0);
        nodes.clear();nodes.reserve(boxes.size()/3+2);
        split(boxes,0,int(boxes.size()));
    }
    template <typename Probe, typename F> void visit(const Probe& probe,F f)const{
        // Depth-first contiguous layout. A failed test skips the entire subtree.
        for(int i=0;i<int(nodes.size());){
            const auto& node=nodes[i];
            if(!probe.overlaps(node.box)){i=node.next;continue;}
            for(int j=node.begin;j<node.end;++j)f(order[j]);
            ++i;
        }
    }
};
struct Contact {V normal;float dist;};
V onEdge(V p,V a,V b){
    V ab=b-a;
    return a+ab*std::clamp(dot(p-a,ab)/std::max(size2(ab),1e-24f),0.f,1.f);
}
// Signed edge tests are more stable on the apartment's very thin trim triangles
// than barycentric coordinates obtained from nearly identical dot products.
V separation(V p,V a,V b,V c,V n){
    if(dot(cross(b-a,p-a),n)>=0 && dot(cross(c-b,p-b),n)>=0 && dot(cross(a-c,p-c),n)>=0)
        return n*dot(p-a,n);
    V x=p-onEdge(p,a,b),y=p-onEdge(p,b,c),z=p-onEdge(p,c,a);
    if(size2(y)<size2(x))x=y;
    return size2(z)<size2(x)?z:x;
}
}

struct Motion::Collision {
    Room& room;
    const std::vector<Runner::BedSection> bed;
    Bounds bedBounds;
    static V point(const std::array<float,3>& p){return {p[0],p[1],p[2]};}
    bool insideBed(V p)const{
        if(!bedBounds.overlaps({p,p}))return false;
        for(const auto& section:bed)
            if(room.pieces[section.id].present()&&section.contains(p.x,p.y,p.z))return true;
        return false;
    }
    V phaseEntry{};
    Tree top;
    std::vector<Tree> detail;
    std::vector<Contact> hits;
    // Permanent slabs define the lower boundary. The apartment has one
    // living-room floor and a second, raised floor in the kitchen.
    std::vector<Bounds> floors;
    float floorAt(V p)const{
        float z=-100.f;
        for(const auto& b:floors)
            if(p.x>=b.lo.x&&p.x<=b.hi.x&&p.y>=b.lo.y&&p.y<=b.hi.y)
                z=std::max(z,b.hi.z);
        return z;
    }
    // Repeated short rays and contact probes visit a small set of nearby
    // pieces. Keep those IDs in tree order for stable ties. This cache stores
    // only static bounds. Always recheck gone, current probe and triangles.
    static constexpr float width=1.f/16;
    struct Cell {int x=-1,y=-1,z=-1;std::vector<int> ids;};
    Cell cells[1024];
    template<class F> void nearby(V p,F f){
        const int x=int((p.x+16)/width),y=int((p.y+16)/width),z=int((p.z+16)/width);
        auto& cell=cells[(x*911+y*257+z*31)&1023];
        if(x!=cell.x||y!=cell.y||z!=cell.z){
            cell.x=x;cell.y=y;cell.z=z;cell.ids.clear();
            // One extra cell on each side accommodates the probe radius,
            // with 0.1 mm for float round-off near a cell boundary.
            constexpr float guard=width+.0001f;
            constexpr V margin{guard,guard,guard};
            const V lo=V{float(x),float(y),float(z)}*width-V{16,16,16};
            Bounds tile{lo-margin,lo+V{width,width,width}+margin};
            top.visit(tile,[&](int id){
                const auto& piece=room.pieces[id];
                if(tile.overlaps({piece.lo,piece.hi}))cell.ids.push_back(id);
            });
        }
        for(int id:cell.ids)f(id);
    }
    static bool local(V p){return std::abs(p.x)<=10&&std::abs(p.y)<=10&&std::abs(p.z)<=10;}
    template<class F> void pieces(Bounds b,F f){
        V p=(b.lo+b.hi)*.5f;
        if(local(p)&&size2(b.hi-b.lo)<=width*width)nearby(p,f);
        else top.visit(b,f);
    }
    template<class F> void pieces(const Ray& ray,F f){
        if(ray.limit>=0&&ray.limit<=width&&local(ray.p))nearby(ray.p,f);
        else top.visit(ray,f);
    }
    template<class F> void pieces(const Corridor& c,F f){top.visit(c,f);}
    explicit Collision(Room& data):room(data),bed(Runner::BuildBedSections(data)),detail(data.pieces.size()){
        for(const auto& s:bed)bedBounds.add({point(s.lo),point(s.hi)});
        std::vector<Bounds> bounds;
        for(const auto& piece:room.pieces)bounds.push_back({piece.lo,piece.hi});
        for(const auto& part:room.pieces){
            V span=part.hi-part.lo;
            if((part.flags&1)&&span.z<.10f&&span.x>1.f&&span.y>1.f)
                floors.push_back({part.lo,part.hi});
        }
        top.init(bounds);
    }
    V vertex(int i)const{return room.pos[room.idx[i]];}
    template <typename Probe, typename F> void query(const Probe& probe,F f){
        // The padded underside sits above the floor, outside the source BVH.
        // Only body contacts and exit corridors see the closure. Point rays
        // (wildlife sight, weapon targeting) still see the actual fabric.
        if(!std::is_same_v<Probe,Ray> && !bed.empty() && probe.overlaps(bedBounds)){
            for(const auto& s:bed){
                if(!room.pieces[s.id].present()||!probe.overlaps(Bounds{point(s.lo),point(s.hi)}))continue;
                auto corner=[&](size_t k){return point(s.vertices[s.indices[k]]);};
                for(size_t i=0;i<s.indices.size();i+=3)f(corner(i),corner(i+1),corner(i+2),s.id);
            }
        }
        pieces(probe,[&](int id){
            const auto& part=room.pieces[id];
            if(!part.present() || !probe.overlaps(Bounds{part.lo,part.hi}))return;
            auto& tree=detail[id];
            // Build detailed acceleration structures only for pieces reached
            // by actual probes. The immutable triangles survive repair.
            if(tree.nodes.empty()){
                std::vector<Bounds> boxes;
                boxes.reserve(part.count/3);
                for(int i=part.first;i<part.first+part.count;i+=3){
                    V a=vertex(i),b=vertex(i+1),c=vertex(i+2);
                    boxes.push_back({vmin(vmin(a,b),c),vmax(vmax(a,b),c)});
                }
                tree.init(boxes);
            }
            tree.visit(probe,[&](int t){
                int i=part.first+3*t;
                f(vertex(i),vertex(i+1),vertex(i+2),id);
            });
        });
    }
    // A candidate connected to the entry or a known travel point cannot
    // be inside a sealed pocket. Verify a swept sphere at trait expiry,
    // using the same live pieces and tolerances as ordinary movement.
    bool corridor(V p,V q,float r){
        const float length=len(q-p);
        if(nativeClearance(p,q,r)<1.f)return false;
        if(length<1.e-7f)return true;
        V d=(q-p)/length;
        Corridor path{{p,d,length},{r,r,r}};
        query(path,[&](V a,V b,V c,int){
            if(path.line.limit<=0)return;
            V n=cross(b-a,c-a);
            if(size2(n)<1.e-25f)return;
            n=n/std::sqrt(size2(n));
            const float here=dot(p-a,n),there=dot(q-a,n);
            if(std::min(here,there)>=r||std::max(here,there)<=-r)return;
            // The closest pair is at an endpoint, a face crossing, or
            // an edge. Project edges onto a plane normal to the path to
            // locate the minimum distance to the infinite line, then
            // test that edge point against the finite segment.
            auto edge=[&](V u,V v){
                V e=v-u,k=flat(e,d);
                float t=clamp(dot(flat(p-u,d),k)/std::max(1.e-24f,size2(k)),0,1);
                V w=(u-p)+e*t;
                return size2(w-d*clamp(dot(w,d),0,length))<r*r;
            };
            if(size2(separation(p,a,b,c,n))<r*r||size2(separation(q,a,b,c,n))<r*r||
               (here*there<0&&size2(separation(mix(p,q,here/(here-there)),a,b,c,n))<r*r)||
               edge(a,b)||edge(b,c)||edge(c,a))
                path.line.limit=-1;
        });
        return path.line.limit>0;
    }
    bool phaseExit(V p,float bodyRadius){
        const float r=bodyRadius-.000012f;
        if(corridor(p,phaseEntry,r))return true;
        // Validate the actual travel pads. Try a direct path and
        // then a climb over counters using the room's open air band.
        constexpr float high=1.6f;
        const V aboveStart{p.x,p.y,high};
        const bool canRise=corridor(p,aboveStart,r);
        for(const auto& spot:locations){
            V q{spot.x,spot.y,spot.z+bodyRadius+.00012f},above{q.x,q.y,high};
            if(corridor(p,q,r))return true;
            if((corridor(p,above,r)||(canRise&&corridor(aboveStart,above,r)))&&
               corridor(above,q,r))return true;
        }
        return false;
    }
    void contacts(V p,float reach,bool phase=false){
        hits.clear();
        V pad{reach,reach,reach};
        query(Bounds{p-pad,p+pad},[&](V a,V b,V c,int id){
            if(phase && !(room.pieces[id].flags&1))return;
            // Treat submillimetre bevels between coplanar vinyl planks as
            // one surface. A stationary pawn must not roll into a seam.
            const auto& part=room.pieces[id];
            if((part.flags&1)&&part.hi.z-part.lo.z<.10f&&p.z>=part.hi.z&&
               p.z-part.hi.z<reach&&p.x>=part.lo.x&&p.x<=part.hi.x&&p.y>=part.lo.y&&p.y<=part.hi.y){
                if(hits.empty()||hits.back().dist!=p.z-part.hi.z||hits.back().normal.z!=1.f)
                    hits.push_back({Z,p.z-part.hi.z});
                return;
            }
            V n=cross(b-a,c-a);
            float d=size2(n);
            if(d<1.e-25f)return;
            n=n*(1.f/std::sqrt(d));
            if(std::abs(dot(p-a,n))>=reach)return;
            V diff=separation(p,a,b,c,n);
            if(size2(diff)<reach*reach)hits.push_back({unit(diff,n),len(diff)});
        });
        std::sort(hits.begin(),hits.end(),[](const Contact& a,const Contact& b){
            if(a.dist!=b.dist)return a.dist<b.dist;
            for(int k=0;k<3;++k)if(a.normal[k]!=b.normal[k])return a.normal[k]<b.normal[k];
            return false;
        });
    }
};

Hit Motion::ray(V origin,V dir,float maxDistance){
    Hit hit{};
    Ray probe{origin,unit(dir),maxDistance};
    // The pawn owns the live scene query. Preserve the triangle path for
    // standalone rules tests, scenes without a map, and stale component IDs.
    if(Runner::Collision && maxDistance>0){
        const float start[]={origin.x,origin.y,origin.z};
        const float axis[]={probe.d.x,probe.d.y,probe.d.z};
        float contact[3]{},normal[3]{};
        if(Runner::Collision->Ray(start,axis,maxDistance,hit.piece,contact,normal,hit.distance)){
            if(hit.piece<0)return {-1,origin+probe.d*maxDistance,{},maxDistance};
            if(size_t(hit.piece)<geometry.pieces.size()&&geometry.pieces[hit.piece].present()){
                hit.point={contact[0],contact[1],contact[2]};
                hit.normal={normal[0],normal[1],normal[2]};
                return hit;
            }
        }
        hit={};
    }
    world->query(probe,[&](V a,V b,V c,int id){
        V ab=b-a,ac=c-a,t=origin-a;
        V h=cross(probe.d,ac);
        float det=dot(ab,h);
        if(std::abs(det)<1.e-15f)return;
        float u=dot(t,h)/det;
        if(u<-.000001f||u>1.000001f)return;
        V q=cross(t,ab);
        float v=dot(probe.d,q)/det;
        if(v<-.000001f||u+v>1.000001f)return;
        float distance=dot(ac,q)/det;
        if(distance>=0&&distance<probe.limit){
            hit.piece=id;probe.limit=distance;
            hit.normal=unit(cross(ab,ac))*(det<0?-1.f:1.f);
        }
    });
    hit.distance=probe.limit;
    hit.point=origin+probe.d*probe.limit;
    return hit;
}

Motion::Motion(Room& r):geometry(r),world(new Collision(r)){ travel(1); }
Motion::~Motion()=default;
const std::vector<Runner::BedSection>& Motion::bedSections()const{return world->bed;}
bool Motion::fits(float newSize,float newRadius,V center){
    const float natural=defaultRadius*newSize;
    if(!std::isfinite(newSize)||!std::isfinite(newRadius)||
       newSize<.5f||newSize>2.f||newRadius<natural*.75f-1.e-8f||
       newRadius>natural*1.25f+1.e-8f)return false;
    if(newSize==size&&newRadius==radius)return true;
    // All intermediate spheres are nested when their foot point is shared,
    // so a single fit probe also covers the entire growth path. Leave a
    // 12-micrometre allowance for coplanar seams and solver roundoff.
    const V proposed=center+pose.up*(newRadius-radius);
    world->contacts(proposed,newRadius-.000012f);
    return world->hits.empty()&&!world->insideBed(proposed)&&nativeClearance(proposed,proposed,newRadius)==1.f;
}
bool Motion::resize(float newSize,float newRadius){
    if(!fits(newSize,newRadius,pose.center))return false;
    if(newSize==size&&newRadius==radius)return true;
    const V delta=pose.up*(newRadius-radius);
    if(ballistic)velocity.z*=newSize/size;
    pose.center+=delta;
    pivot+=delta.z;
    takeoff+=delta.z;
    radius=newRadius;
    size=newSize;
    boom=1;
    aim(0);
    return true;
}
void Motion::travel(int index){
    if(index<0||index>=9)return;
    location=index;
    auto s=locations[index];
    horizontal={steady::sin(s.yaw),steady::cos(s.yaw),0};
    pitch=s.pitch;
    teleport({s.x,s.y,s.z+radius+.00012f});
}
void Motion::teleport(V p){
    pose={};pose.center=p;pose.up=Z;pose.grounded=true;
    heading=horizontal;pose.facing=rotate(heading,Z,-.705f);
    grip=ballistic=airJumpAvailable=flying=hovering=false;
    velocity={};pivot=p.z;lift=cooldown=0;boom=1;
    aim(0);
}
void Motion::look(float rightRad,float upRad){
    horizontal=unit(rotate(horizontal,Z,-rightRad));
    heading=unit(flat(rotate(heading,pose.up,-rightRad),pose.up),heading);
    pitch=std::clamp(pitch+upRad,-1.36f,1.35f);
}
void Motion::orient(V n){
    if(dot(pose.up,n)>.999999f)return;
    heading=carry(heading,pose.up,n);
    pose.facing=carry(pose.facing,pose.up,n);
    pose.up=n;
}
void Motion::detach(bool jump){
    if(jump){
        if(pose.up.z>.7f){ballistic=true;takeoff=pose.center.z;velocity.z=(zoomies?.26f:.17f)*size;}
        else velocity+=pose.up*(.31f*size);
        cooldown=.105f;
    }else if(pose.up.z<.7f)velocity+=pose.up*(.055f*size);
    pose.grounded=false;
    orient(Z);heading=horizontal;
}
void Motion::toggleGrip(){
    if(flying||phasing)return;
    grip=!grip;
    if(!grip){
        if(pose.up.z<.7f)detach(false);
        heading=carry(horizontal,Z,pose.up);
    }
}
void Motion::advance(float dt){
    bool was=pose.grounded,cling=grip&&cooldown<=0;
    V p=pose.center+velocity*dt;
    const float ratio=radius/defaultRadius;
    if(was&&!phasing)p-=pose.up*(.00009f*ratio);
    V predicted=p,direction=unit(velocity,heading);
    world->contacts(p,radius+(was?.00064f*ratio:.00004f),phasing);
    Contact* best=nullptr;
    float score=-5;
    for(auto& h:world->hits){
        // At a thin lip the back-facing surface may be closer than the
        // available clearance. Redirect the normal along the wall.
        if(was&&cling&&std::abs(pose.up.z)<.12f&&h.dist<=radius+.00002f&&
           dot(h.normal,pose.up)<-.24f&&dot(h.normal,direction)<-.49f){
            V lip=flat(h.normal,pose.up);
            if(size2(lip)>1.e-8f){h.dist*=len(lip);h.normal=unit(lip);}
        }
        float alignment=dot(h.normal,pose.up),approach=-dot(h.normal,direction);
        bool near=h.dist<=radius+.00002f;
        if(near){
            float fix=radius-h.dist-dot(p-predicted,h.normal);
            if(fix>0)p+=h.normal*fix;
        }
        // Powered flight resolves and slides along surfaces without latching.
        if(flying)continue;
        bool support=cling?(alignment>-.2f||(alignment>-.8f&&approach>.70f)||(!was&&approach>.44f)):h.normal.z>.56f;
        if(cooldown>0&&dot(h.normal,velocity)>0)support=false;
        if(!support||(!near&&!was))continue;
        float weight=(near?1.f:0.f)+alignment*.86f;
        if(cling&&near&&size2(velocity)>.0001f)weight+=approach*1.77f;
        if(!cling)weight+=h.normal.z*.9f;
        if(weight>score){score=weight;best=&h;}
    }
    if(was&&best&&best->normal.z>.995f&&dot(best->normal,pose.up)>.995f){
        // A low bevel can undo a previous floor correction and squeeze the
        // player through the support. Preserve contact with the support,
        // then project the obstructing plane onto it so the pawn can slide
        // along the gap or back away from it. Leave grip transitions alone.
        V n=best->normal;
        float lost=radius-best->dist-dot(p-predicted,n);
        if(lost>.000012f*ratio){
            p+=n*lost;
            for(const auto& h:world->hits){
                float depth=radius-h.dist-dot(p-predicted,h.normal);
                if(depth<.000002f*ratio||dot(h.normal,n)>=0)continue;
                V wall=flat(h.normal,n);
                float norm2=size2(wall);
                if(norm2<1.e-6f||depth>radius*std::sqrt(norm2)){
                    velocity={};
                    return;
                }
                p+=wall*(depth/norm2);
                velocity-=wall*(std::min(0.f,dot(velocity,wall))/norm2);
            }
        }
    }
    // The last projection at a tight corner can undo the first one.
    // Thrust must never ratchet through a shell. On foot, allow shallow
    // bevels but resolve major conflicts along the remaining free axis.
    if(!cling&&!phasing&&world->hits.size()>1){
        const float skin=.000012f*ratio;
        for(const auto& h:world->hits){
            if(radius-h.dist-dot(p-predicted,h.normal)<=(flying?skin:.20f*radius))continue;
            if(flying){velocity={};return;}
            // Slide along both walls of a narrow slot. Only lose progress
            // into the wall, so backing out and landing are still possible.
            V slide=p-pose.center;
            for(int pass=0;pass<4;++pass)for(const auto& wall:world->hits){
                float room=wall.dist+dot(pose.center-predicted,wall.normal)-radius;
                float into=-dot(slide,wall.normal)-std::max(0.f,room);
                if(into>0)slide+=wall.normal*into;
            }
            p=pose.center+slide;
            break;
        }
    }
    // A later prop correction can push a hovering or falling sphere
    // through the floor. Never commit that substep. Reverting horizontal
    // progress keeps the body outside the wedge and lets it back out.
    const float limit=world->floorAt(p)+radius;
    if(p.z<limit-.000012f*ratio){
        velocity={};
        const float ground=world->floorAt(pose.center)+radius;
        // At a bevel the downward correction can be rejected before
        // grounding. Snap within the normal support tolerance so the
        // next step can walk or launch rather than retrying forever.
        const float settle=(!flying&&!cling&&!phasing&&!was)?.00064f:.000012f;
        if(pose.center.z<=ground+settle*ratio){
            pose.center.z=ground;
            if(!flying&&!cling&&!phasing){orient(Z);pose.grounded=true;}
        }
        return;
    }
    // Across a thin curved lip two normals can also reinforce one
    // another and push a falling pawn through a hollow object. A free
    // substep is <= .38 radii, so only check unusually large corrections.
    const V shift=p-pose.center;
    if(!cling&&!phasing&&size2(shift)>.25f*radius*radius&&
       ray(pose.center,shift,len(shift)).piece>=0){
        velocity={};
        return;
    }
    if(best){
        V surface=best->normal;
        if(!cling&&surface.z>.995f)surface=Z;
        if(best->dist>radius&&was&&world->hits.front().dist>=radius-.00002f&&best->dist<=world->hits.front().dist+.00002f)
            p+=surface*(radius-best->dist);
        if(was&&size2(velocity)>1.e-10f&&dot(pose.up,surface)<.999999f)
            velocity=carry(unit(velocity),pose.up,surface)*len(velocity);
        else velocity=flat(velocity,surface);
        orient(surface);pose.grounded=true;
    }else if(was)detach(false);
    for(const auto& h:world->hits){
        float d=dot(h.normal,velocity);
        if(d<0&&h.dist<radius&&(!best||dot(h.normal,pose.up)<.88f))velocity-=h.normal*d;
    }
    // Interior safety envelope behind the scanned perimeter.
    const float margin=std::min(radius*.8f,.002f);
    p.x=std::clamp(p.x,apartmentBounds::west+margin,apartmentBounds::east-margin);
    // The apartment outline has three steps. Crossing a step must
    // never project Y through the end of a wall. Keep X on the old
    // side and slide along that edge until the narrower region fits.
    auto alongEdge=[&](float x,float y){
        return std::clamp(y,apartmentBounds::south(x)+margin,apartmentBounds::north(x)-margin);
    };
    if(alongEdge(p.x,pose.center.y)!=pose.center.y&&
       alongEdge(pose.center.x,pose.center.y)==pose.center.y&&alongEdge(p.x,p.y)!=p.y){
        p.x=pose.center.x;velocity.x=0;
    }
    p.y=alongEdge(p.x,p.y);
    // The contact solver supplies the local grip frame and submillimetre
    // seam corrections. Commit each displacement through Unreal's swept
    // sphere, including flights and falls. Slide results feed the next
    // substep and therefore the aiming, navigation and combat positions.
    if(!phasing&&Runner::Collision){
        const float from[]={pose.center.x,pose.center.y,pose.center.z};
        const float to[]={p.x,p.y,p.z};
        float result[3]{};
        if(Runner::Collision->Move(from,to,radius,result)){
            V resolved{result[0],result[1],result[2]};
            // Native slide correction at a beveled plank edge must respect
            // the permanent slab bound just like the earlier contact pass.
            resolved.z=std::max(resolved.z,world->floorAt(resolved)+radius);
            V blocked=p-resolved;
            if(size2(blocked)>1.e-12f){
                V n=unit(blocked);
                velocity-=n*std::max(0.f,dot(velocity,n));
            }
            p=resolved;
        }
    }
    pose.center=p;
}

void Motion::step(float dt,float forward,float strafe,bool sprint,bool jump,bool boost,bool hover){
    if(!(dt>0))return;
    if(phasing){jump=false;grip=false;}
    if(boost&&!flying){
        // Thrust always follows world up, including launches from wall grip.
        grip=pose.grounded=ballistic=airJumpAvailable=false;
        orient(Z);heading=horizontal;
        velocity.z=std::max(0.f,velocity.z);
    }else if(flying&&!boost){
        // Brake at the release point instead of coasting past the landing.
        velocity={};
    }
    flying=boost;
    hovering=boost&&hover;
    if(jump&&!flying){
        if(pose.grounded){
            detach(true);
            airJumpAvailable=true;
        }else if(airJumpAvailable){
            // Reset the upward impulse once. Keep the original camera anchor
            // throughout a double jump, even when the second pulse is late.
            if(!ballistic)takeoff=pose.center.z;
            velocity.z=(zoomies?.26f:.17f)*size;
            ballistic=true;airJumpAvailable=false;cooldown=.105f;
        }
    }
    cooldown=std::max(0.f,cooldown-dt);
    V delta=heading*forward+cross(heading,pose.up)*strafe;
    float strength=len(delta);
    bool moving=strength>.01f;
    if(!moving&&pose.grounded&&pose.up.z>.99999f)heading=horizontal;
    if(moving||pose.charge>0){
        V target=pose.charge>0?flat(camera.forward,pose.up):delta;
        float angle=steady::atan2(dot(pose.up,cross(pose.facing,target)),dot(pose.facing,target));
        pose.facing=unit(rotate(pose.facing,pose.up,angle*(1.f-steady::exp(-22.f*dt))));
    }
    const float speed=flying?(sprint?1.22f:.58f):(sprint?.345f:.127f)*(zoomies?2.f:1.f);
    V desired=delta*(speed/std::max(1.f,strength));
    if(flying){
        // Room-scale travel time is independent of the selected character size.
        float up=hovering?0.f:std::min(sprint?.98f:.56f,std::max(0.f,velocity.z)+5.6f*dt);
        // The contact sphere is centred low in the rig. Ease out the last
        // few millimetres of climb below a real overhead surface, keeping
        // crowns and the eye clear. A destroyed ceiling no longer brakes us.
        if(up>0&&!phasing){
            const float headroom=.015f*size-radius;
            const float brake=std::max(dt,1.f/32.f);
            Hit roof=ray(pose.center,Z,headroom+up*brake);
            if(roof.piece>=0)up=std::min(up,std::max(0.f,(roof.distance-headroom)/brake));
        }
        velocity=mix(velocity,desired,1.f-steady::exp(-(moving?15.f:31.f)*dt));
        velocity.z=up;
    }else if(phasing){
        velocity=mix(velocity,desired,1.f-steady::exp(-26.f*dt));
        velocity.z=0;
    }else if(pose.grounded)velocity=mix(flat(velocity,pose.up),desired,1.f-steady::exp(-(moving?24.f:38.f)*dt));
    else{
        float down=std::max(-1.35f,velocity.z-(ballistic?1.08f*size:6.35f)*dt);
        velocity=mix(velocity,desired,1.f-steady::exp(-4.f*dt));velocity.z=down;
    }
    // Limit displacement to 38% of body radius, even during a long fall.
    const int parts=std::max(1,int(std::ceil(len(velocity)*dt/(.38f*radius))));
    V previous=pose.center;
    for(int j=0;j<parts;++j)advance(dt/parts);
    float z=pose.center.z;
    // The actual mesh is the only ceiling. A breach is a valid flight path.
    if(!std::isfinite(pose.center.x+pose.center.y+z)||z<-.07f){travel(location);return;}
    if(phasing){
        // Keep the ghost level until it flies. Remember the last clear
        // position, including the far side of any completely crossed wall.
        if(canMaterialize())safePhase=pose.center;
    }
    if(pose.grounded)airJumpAvailable=false;
    pose.speed+=(std::min(.43f,len(pose.center-previous)/dt)-pose.speed)*(1.f-steady::exp(-22.f*dt));
    if(ballistic&&!pose.grounded&&z>=takeoff){
        // A normal jump holds the camera's vertical anchor at takeoff height.
        lift=0;
    }else{
        ballistic=false;
        float gap=pivot-z,w=lift+38.f*gap,decay=steady::exp(-38.f*dt);
        float offset=(gap+w*dt)*decay;
        lift=(lift-38.f*w*dt)*decay;
        float bounded=std::clamp(offset,-arm*.31f*size,arm*.125f*size);
        if(offset!=bounded||offset*gap<0)lift=0;
        pivot=z+(offset*gap<0?0:bounded);
    }
    aim(dt);
}
void Motion::aim(float dt){
    // The view basis is completely independent from the surface normal.
    V p=pose.center;
    camera.right=unit(cross(horizontal,Z));
    camera.forward=horizontal*steady::cos(pitch)+Z*steady::sin(pitch);
    camera.up=cross(camera.right,camera.forward);
    V target=V{p.x,p.y,pivot}+(camera.up*.262f-camera.forward)*(arm*size);
    float dz=target.z-p.z,sign=dz<0?-1.f:1.f;
    const float pad=.00215f*size;
    Hit vertical=ray(p,Z*sign,std::abs(dz)+pad);
    if(vertical.piece>=0){
        target.z=p.z+sign*std::max(0.f,vertical.distance-pad);
        if(sign<0)target-=horizontal*std::max(0.f,.0195f*size-dot(p-target,horizontal));
    }
    V path=target-p,dir=unit(path);
    float length=std::max(1e-8f,len(path)),allowed=1;
    for(V shift:{V{},camera.right*(.0016f*size),camera.right*(-.0016f*size),camera.up*(.0013f*size),camera.up*(-.0013f*size)}){
        Hit obstruction=ray(p+shift,dir,length);
        if(obstruction.piece>=0)
            allowed=std::min(allowed,std::max(.001f*size,obstruction.distance-.0016f*size)/length);
    }
    // A narrow edge between any two boom rays can still enter the lens.
    // Limit the boom to the continuous sweep while preserving source ease.
    const float sweep=nativeClearance(p,target,.0016f*size);
    allowed=std::min(allowed,std::max(.001f*size/length,sweep));
    boom=std::min(allowed,1.f-(1.f-boom)*steady::exp(-11.f*dt));
    camera.eye=p+path*boom;
    camera.show=length*boom>(camera.show?.009f:.011f)*size;
}

void Motion::beginPhase(){
    if(!phasing)world->phaseEntry=safePhase=pose.center;
    phasing=true;grip=false;ballistic=false;
    orient(Z);heading=horizontal;velocity={};
}

bool Motion::canMaterialize(){
    const V p=pose.center;
    if(world->insideBed(p))return false;
    world->contacts(p,radius-.000012f);
    if(!world->hits.empty()||nativeClearance(p,p,radius)<1.f)return false;
    // A sphere can be entirely inside a thick solid without touching a
    // triangle. Count ray exits per piece whose bounding box contains it.
    // Avoid cardinal directions to miss shared face diagonals.
    bool safe=true;
    Bounds point{p,p};
    world->top.visit(point,[&](int id){
        const auto& part=world->room.pieces[id];
        if(!safe||!part.present()||!point.overlaps({part.lo,part.hi}))return;
        const auto& tree=world->detail[id]; // contacts prepared this piece
        Ray ray{p,unit({.3511f,.7787f,.5193f}),20};
        unsigned exits=0;
        tree.visit(ray,[&](int t){
            int i=part.first+3*t;
            V a=world->vertex(i),ab=world->vertex(i+1)-a,ac=world->vertex(i+2)-a;
            V h=cross(ray.d,ac),v=p-a,q=cross(v,ab);
            float det=dot(ab,h);
            if(std::abs(det)<1.e-15f)return;
            float b=dot(v,h)/det,c=dot(ray.d,q)/det;
            if(b>=0&&c>=0&&b+c<=1&&dot(ac,q)/det>0)++exits;
        });
        if(exits%2)safe=false;
    });
    return safe;
}
V Motion::phaseReturn(){
    // The hollow interior of a cabinet can fit the entire collider yet
    // leave no way out. Keep the pre-cast position even across recasts.
    const V candidate=canMaterialize()?pose.center:safePhase;
    return world->phaseExit(candidate,radius)?candidate:world->phaseEntry;
}
bool Motion::endPhase(){
    if(!phasing)return false;
    const V candidate=phaseReturn();
    safePhase=candidate;
    const bool back=size2(candidate-pose.center)>0;
    if(back){pose.center=candidate;pivot=candidate.z;velocity={};boom=1;}
    phasing=false;pose.grounded=false;airJumpAvailable=false;
    aim(0);
    return back;
}
