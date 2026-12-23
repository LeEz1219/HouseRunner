// Run from the game directory. Add --room to test the installed apartment.
// g++ -std=c++17 -O2 tests/durability_test.cpp src/{motion,fauna,damage}.cpp -o /tmp/hr-durability
#include "room_fixture.hpp"
#include "../src/damage.hpp"
#include "../src/fauna.hpp"
#include "../src/roster.hpp"
#include <string>

namespace {
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr float step=1.f/120;
void panel(Room& room,int group,int flags,V origin,V u,V v){
    Piece p{};
    p.lo=origin;p.hi=origin+u+v;p.group=group;p.flags=flags;
    p.first=int(room.idx.size());p.count=6;
    const uint32_t start=uint32_t(room.pos.size());
    room.pos.insert(room.pos.end(),{origin,origin+u,origin+u+v,origin+v});
    for(unsigned i:{0,1,2,0,2,3})room.idx.push_back(start+i);
    room.pieces.push_back(p);
}
void advance(Damage& d,int steps=140){
    for(int j=0;j<steps;++j)d.step(step);
}
void checkWeapons(){
    Room r;
    panel(r,0,0,{-1,-1,0},X*2,Y*2);
    panel(r,1,1,{-1,-1,-.1f},X*2,Y*2);
    Motion m(r);m.teleport(Z*m.radius);
    Damage d(r);d.motion=&m;
    V eye={-.035f,0,.015f},dir=unit(.06f*X-eye);
    Camera c{eye,-Y,cross(-Y,dir),dir};
    m.pose.facing=X;
    constexpr int power[]={20,60,30,120};
    for(int hero=0;hero<int(std::size(roster));++hero)for(int skill=0;skill<4;++skill){
        d.repair();
        d.empowered=roster[hero].classId==0; // includes the wildlife-only surge bonus
        const int before=d.serial;
        const int casts=240/power[skill];
        for(int shot=1;shot<=casts;++shot){
            m.pose.charge=skill==1?1.f:0.f;
            if(skill==3)d.ultimate(hero,c,m.pose,1,m.radius);
            else d.attack(hero,skill==2,c,m.pose,1,m.radius);
            advance(d);
            if(d.durability(0)!=240-shot*power[skill]){
                std::cerr<<roster[hero].name<<", skill "<<skill<<", cast "<<shot
                         <<", remaining HP "<<d.durability(0)<<'\n';
                throw std::runtime_error("Incorrect structural cast damage");
            }
            check(!r.pieces[1].gone&&d.durability(1)==-1,"Protected floor lost");
            check(d.structure.piece==0&&d.structure.hp==d.durability(0),"HUD hit data");
            check(d.removed==(shot==casts)&&d.serial==before+(shot==casts),"Premature fracture");
        }
    }
    d.repair();
    m.pose.charge=0;
    // The drill's delayed impacts overlap the next 100 ms cast.
    for(int j=1;j<=11;++j){
        d.attack(5,false,c,m.pose,1,m.radius);
        advance(d,12);
        check(d.durability(0)==240-j*20,"Delayed pulses counted as extra casts");
    }
    d.repair();advance(d);
    check(d.durability(0)==240&&!d.removed&&!d.broken&&d.parts.empty(),
          "Reset leaked delayed damage or retained debris");
    check(d.structure.piece<0&&d.structure.time==0,"Reset retained HUD hit");
    d.fire(m.ray(eye,dir,1),.2f,false);
    check(d.removed==1&&d.durability(0)==0&&!r.pieces[1].gone,"Developer blast failed");
}
void checkFragmentation(){
    Room r;
    // A split prop, three independent wall sections and permanent backing.
    for(float x:{.005f,.25f})panel(r,0,0,{x,-.02f,0},Y*.04f,Z*.04f);
    for(float y:{.6f,1.f,1.4f})panel(r,1,0,{.09f,y-.05f,0},Y*.1f,Z*.35f);
    panel(r,2,1,{.17f,.4f,0},Y*1.3f,Z*.4f);
    Motion m(r);Damage d(r);d.motion=&m;
    auto pulse=[&](V p){
        m.teleport(p);
        d.ultimate(0,m.camera,m.pose,1,m.radius);
    };
    pulse({-.005f,0,.02f});
    check(!d.removed&&d.durability(0)==120&&d.durability(1)==120,"Split pool on compact prop");
    check(d.structure.time>0&&d.structure.hp==120&&!d.parts.empty(),"Missing first-hit feedback");
    advance(d,2400);
    check(d.structure.time==0&&d.durability(0)==120,"Damage did not persist through cooldown");
    pulse({.26f,0,.02f});
    check(d.removed==2&&d.broken==1&&d.structure.hp==0,"Split prop did not break together");
    pulse({0,.6f,.1f});
    pulse({0,1.f,.1f});
    check(d.durability(2)==120&&d.durability(3)==120&&d.durability(4)==240,
          "Hits at different wall sections combined");
    check(m.ray({0,.6f,.1f},X,.3f).piece==2,"Damaged wall lost collision");
    pulse({0,.6f,.1f});
    check(d.durability(2)==0&&d.durability(3)==120&&d.durability(4)==240,
          "Local breach removed neighboring sections");
    check(m.ray({0,.6f,.1f},X,.3f).piece==5,"Breach failed to expose standing perimeter");
    d.repair();
    check(m.ray({0,.6f,.1f},X,.3f).piece==2&&d.durability(2)==240,"Wall repair failed");
}
void checkSupport(){
    Room r;
    // The bottom and top plates form one table. Both stacked objects are
    // outside the blast, so they can only disappear from loss of support.
    auto plate=[&](int group,int flags,float z){
        panel(r,group,flags,{-.05f,-.05f,z},X*.1f,Y*.1f);
    };
    plate(0,1,0);
    plate(1,2,.03f);plate(1,2,.31f);
    plate(2,2,.32f);plate(3,2,.33f);
    Motion m(r);m.teleport({0,0,.024f});
    Damage d(r);d.motion=&m;
    d.ultimate(0,m.camera,m.pose,1,m.radius);
    check(d.durability(2)==120&&d.durability(3)==240&&!d.removed,"First pulse collapsed stack");
    d.ultimate(0,m.camera,m.pose,1,m.radius);
    check(d.broken==3&&d.removed==4&&!r.pieces[0].gone,"Unsupported stack did not collapse");
}
void checkApartment(){
    Room room=loadRoom();
    Motion m(room);
    Fauna f(m);
    Damage d(room);d.motion=&m;d.fauna=&f;
    for(bool survival:{false,true}){
        d.repair();
        m.travel(1);
        f.start(1,311);f.enabled=survival;
        const int table=m.ray(m.pose.center,-Z,.02f).piece;
        check(table>=0&&d.durability(table)==240,"Missing coffee-table support");
        d.ultimate(0,m.camera,m.pose,1,m.radius);
        check(!d.removed&&d.durability(table)==120&&d.structure.hp==120,"First X broke furniture");
        d.ultimate(0,m.camera,m.pose,1,m.radius);
        check(d.durability(table)==0&&d.structure.hp==0,"Second X failed to open tabletop");
        d.repair();
        m.teleport({3.51f,-.82f,1.04f});
        const int near=m.ray(m.pose.center,X,.10f).piece;
        const int far=m.ray(m.pose.center-Z*.57f,X,.10f).piece;
        check(near>=0&&far>=0&&near!=far&&room.pieces[near].group==room.pieces[far].group,
              "Missing partition sections");
        d.ultimate(0,m.camera,m.pose,1,m.radius);
        check(!d.removed&&d.durability(near)==120,"First X broke partition");
        d.ultimate(0,m.camera,m.pose,1,m.radius);
        check(d.durability(near)==0&&d.durability(far)==240,"Partition breach was not localized");
        for(auto& p:room.pieces)check(!(p.gone&&(p.flags&1)),"Lost protected geometry");
    }
    std::cout<<"PASS: two X hits on real tabletop and partition in Exploration and Survival\n";
}
}
int main(int argc,char** argv){
    checkWeapons();checkFragmentation();checkSupport();
    std::cout<<"PASS: "<<4*heroCount<<" weapon profiles, delayed hits, debris, repair, support loss, protected surfaces and console blast\n";
    if(argc>1&&std::string(argv[1])=="--room")checkApartment();
}
