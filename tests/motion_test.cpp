// Run from the project root.
// g++ -O2 -std=c++17 tests/motion_test.cpp src/motion.cpp -o /tmp/d3-motion && /tmp/d3-motion
#include "room_fixture.hpp"

static void clearanceTest(){
    // A thin shelf allows a 6.9 mm collider to fit but blocks expansion.
    Room slot;
    slot.pos={{-1,-1,0},{1,-1,0},{0,1,0},{-1,-1,.008f},{1,-1,.008f},{0,1,.008f}};
    slot.idx={0,1,2,3,4,5};
    slot.pieces.push_back({{-1,-1,0},{1,1,0},{},1,1,0,3});
    slot.pieces.push_back({{-1,-1,.008f},{1,1,.008f},{},2,0,3,3});
    Motion m(slot);
    m.teleport({0,0,m.radius});
    const V original=m.pose.center,eye=m.camera.eye;
    check(!m.resize(2,.0069f)&&!m.resize(1,.0043f),"Expanded through the shelf");
    check(!m.resize(0,.00345f)&&!m.resize(1,0)&&!m.resize(1.f,NAN),"Invalid scales accepted");
    check(m.size==1&&m.radius==.00345f&&len(m.pose.center-original)==0&&len(m.camera.eye-eye)==0,"Failed resize changed state");
    check(m.resize(.5f,.001725f),"Failed to shrink in place");
    check(m.resize(1,.00345f),"Failed to grow back");
    check(len(m.pose.center-original)<1e-6f,"Foot moved during resize");
    slot.pieces[1].gone=true;
    check(m.resize(2,.0069f),"Destroyed shelf blocked resize");
}

static void wedgeTest(Motion& m){
    // The slanted prop near the center of the coffee table narrows to less
    // than a 6.9 mm sphere. The original sequential solver pushed the player
    // through the 480 mm tabletop onto its interior face at 456 mm.
    m.travel(1);
    m.look(1.57079633f+1.245f,0);
    m.teleport({-.016f,.098f,.480f+m.radius});
    for(int tick=0;tick<200;++tick){
        m.step(1.f/120,tick<100?1.f:-1.f,0,false,false);
        check(m.pose.grounded&&std::abs(m.pose.center.z-m.radius-.48f)<.00002f,
              "Low clearance forced the player into the coffee table");
    }
    check(m.pose.center.x<-.06f,"Could not back out of the narrow gap");
}

static void floorTest(Motion& m){
    // Sprint-hover under the low lip of piece 2423. While flying the
    // ordinary ground-support correction is inactive. A second projection
    // used to drive the centre through the vinyl and into the slab.
    for(bool phase:{false,true}){
        m.travel(0);
        m.look(2.44f-22*.08f,0);
        m.teleport({3.44973445f,-.38574532f-.0001f,m.radius});
        if(phase)m.beginPhase();
        for(int j=0;j<30;j++){
            m.step(1.f/65,1,0,true,false,true,true);
            check(m.pose.center.z>=m.radius-.000012f,"Hover penetrated the living-room floor");
        }
        if(phase)m.endPhase();
        for(int j=0;j<60;j++)m.step(1.f/120,-1,0,false,false);
        check(m.pose.center.z>=m.radius-.000012f,"Dropped below the floor after hover");
    }
    // Releasing hover while pressed against the lip of piece 2016 must
    // restore grounded movement. Otherwise gravity repeatedly rejects
    // the next step before the player can back away.
    m.travel(0);
    m.look(2.44f+3.f,0);
    m.teleport({2.50122976f,1.40937781f,m.radius});
    m.step(1.f/120,0,0,false,false,true,true);
    for(int i=0;i<60;i++)m.step(1.f/120,0,0,false,false);
    check(m.pose.grounded,"Hover release against a floor wedge left the player airborne");
    for(int i=0;i<60;i++)m.step(1.f/120,1,0,false,false);
    check(m.pose.center.y<1.39f,"Cannot walk away from floor wedge");
    // A fall into the bevel at the foot of the kitchen partition used to
    // get rejected forever because the previous frame was 198 um above it.
    m.travel(1);
    m.teleport({4.051550f,1.935124f,.043148f});
    m.pose.grounded=false;
    for(int j=0;j<10;++j)m.step(1.f/120,1,0,false,false);
    check(m.pose.grounded&&m.canJump(),"Kitchen bevel suspended a falling player");
}

static void flightCornerTest(Motion& m){
    // Medium seed 249302. Thrust up where the rounded shell of piece
    // 815 meets two walls. The solver used to squeeze the player through
    // the shell and into the hollow interior, beyond the reach of pursuers.
    m.travel(1);
    m.look(5.f,0);
    m.teleport({-1.32655f,-1.37655f,m.radius});
    for(int i=0;i<130;++i){
        m.step(1.f/120,1,0,true,i==0,i>=18);
        check(m.pose.center.z<.064f,"Thrust pushed the player through a furniture corner");
    }
    for(int i=0;i<120;++i)m.step(1.f/120,-1,0,false,false);
    check(m.pose.grounded&&m.pose.center.z<.004f&&m.pose.center.y>-1.32f,
          "Could not back away after releasing thrust in a corner");
}

static void phaseExitTest(Room& room,Motion& m){
    // Hollow, Medium seed 296816, t=37.45 s. The interior of the
    // cabinet is empty air. Fitting a sphere there cannot prove an exit.
    const V entry{.948683f,1.442291f,.00345f},inside{.746239f,1.654689f,.00345f};
    auto cross=[&]{
        m.teleport(entry);
        m.beginPhase();
        m.pose.center=inside;
        m.step(1.f/120,0,0,false,false);
        m.beginPhase(); // An instant skill refresh cannot erase the safe entry.
        return m.endPhase();
    };
    check(cross()&&len(m.pose.center-entry)<1.e-6f&&m.canMaterialize(),
          "Ghost materialized in a sealed cabinet");
    for(auto& part:room.pieces)if(part.group==360)part.gone=true;
    check(!cross()&&len(m.pose.center-inside)<1.e-6f,
          "Destroyed cabinet still prevented rematerialization");
    for(auto& part:room.pieces)if(part.group==360)part.gone=false;
    check(cross(),"Repair failed to restore the sealed cabinet");

    // Closed test box with a 4 mm slot. A centre ray passes, but a
    // standard 6.9 mm collider does not. A downsized ghost must fit.
    Room box;
    auto quad=[&](V a,V b,V c){
        V d=b+c-a;
        unsigned base=unsigned(box.pos.size());
        box.pieces.push_back({a,d,{},1,0,int(box.idx.size()),6});
        box.pos.insert(box.pos.end(),{a,b,c,d});
        for(unsigned i:{0,1,2,3,2,1})box.idx.push_back(base+i);
    };
    for(float x:{-.05f,.05f}){
        quad({-.05f,x,0},{.05f,x,0},{-.05f,x,.10f});
        float z=x+.05f;
        quad({-.05f,-.05f,z},{.05f,-.05f,z},{-.05f,.05f,z});
    }
    quad({.05f,-.05f,0},{.05f,.05f,0},{.05f,-.05f,.10f});
    quad({-.05f,-.05f,0},{-.05f,-.002f,0},{-.05f,-.05f,.10f});
    quad({-.05f,.002f,0},{-.05f,.05f,0},{-.05f,.002f,.10f});
    Motion ghost(box);
    auto slot=[&]{
        ghost.teleport({-.15f,0,.03f});
        ghost.beginPhase();
        ghost.pose.center={0,0,.03f};
        ghost.step(1.f/120,0,0,false,false);
        return ghost.endPhase();
    };
    check(slot(),"Ghost fit through a narrower exit than its hitbox");
    check(ghost.resize(.5f,.001725f)&&!slot(),"Small ghost could not use a clear exit");
}

static void flightTest(Room& room,Motion& m){
    constexpr float dt=1.f/120;
    auto step=[&](bool jump=false,bool thrust=false,bool hover=false,float forward=0,bool sprint=false){
        m.step(dt,forward,0,sprint,jump,thrust,hover);
    };
    for(float size:{.5f,1.f,2.f})for(float shape:{.75f,1.25f}){
        m.travel(0);
        check(m.resize(size,.00345f*size*shape),"Could not fit flight collider");
        for(int i=0;i<80;++i)step();
        V start=m.pose.center,eye=m.camera.eye;
        float peak=0;
        // A pulse near the apex gives a second jump. A third does nothing.
        for(int i=0;i<80;++i){
            step(i==0||i==18||i==36);
            peak=std::max(peak,m.pose.center.z-start.z);
            check(!m.flying&&len(m.camera.eye-eye)<.000003f,"Double jump moved the camera");
        }
        check(peak>.024f*size&&peak<.027f*size&&m.pose.grounded,"Wrong double jump arc");

        // Follow an actual path from the floor beside the sofa to the tabletop.
        m.travel(2);
        m.look(std::atan2(.346f-.674f,-.184f+.353f)+1.436f,0.f);
        for(int i=0;i<120;++i)step(false,true);
        auto above=m.pose.center;
        check(m.flying&&!m.hovering&&!m.pose.grounded&&above.z>.5f,"Table too high for flight");
        for(int i=0;i<105;++i){
            step(false,true,true,i<80?1.f:0.f);
            check(m.flying&&m.hovering&&m.pose.center.z==above.z,"Hover changed altitude");
        }
        check(len(m.pose.center-V{.346f,-.184f,above.z})<.01f,"Failed to steer to the table");
        step();
        check(!m.flying&&!m.hovering&&m.pose.center.z<above.z,"Release did not drop immediately");
        for(int i=0;i<120;++i)step();
        check(m.pose.grounded&&std::abs(m.pose.center.z-m.radius-.48f)<.00005f,"Table landing missed");

        for(int id=0;id<9;++id){
            m.travel(id);
            for(int i=0;i<70;++i)step();
            auto ground=m.pose.center,view=m.camera.forward;
            auto ceiling=m.ray(ground,{0,0,1},4);
            check(ceiling.piece>=0,"Missing overhead surface");
            m.toggleGrip();
            for(int i=0;i<350;++i){
                step(i==0||i==16,i>=30,false,0,true);
                check(len(m.camera.forward-view)<.000001f,"Flight forced a camera rotation");
                if(i>=30){
                    V rel=m.pose.center-m.camera.eye;
                    check(!m.grip&&m.flying&&!m.pose.grounded,"Flight latched to an object");
                    check(std::abs(dot(rel,m.camera.up))<dot(rel,m.camera.forward)*.57f,"Flight lost player framing");
                }
            }
            float gap=ceiling.point.z-m.pose.center.z;
            check(gap>=m.radius&&gap<.016f*size,"Flight failed to approach the physical ceiling");
            check(m.camera.eye.z<ceiling.point.z,"Camera clipped through ceiling");
            for(int i=0;i<45;++i)step();
            float falling=m.pose.center.z;
            step(false,true,true);
            check(m.hovering&&m.pose.center.z==falling,"Midair recovery failed");
            for(int i=0;i<360;++i)step();
            check(m.pose.grounded&&len(m.pose.center-ground)<.00005f,"Drop missed the original surface");
        }
    }

    // Open a real roof panel and continue well past the previous 3.2 m reset.
    m.travel(0);check(m.resize(1,.00345f),"Default size unavailable");
    for(int i=0;i<350;++i)step(false,true,false,0,true);
    auto roof=m.ray(m.pose.center,{0,0,1},.025f);
    check(roof.piece>=0&&!(room.pieces[roof.piece].flags&1),"Expected removable roof");
    room.pieces[roof.piece].gone=true;
    for(int i=0;i<300;++i)step(false,true,false,0,true);
    check(m.pose.center.z>4.f&&m.flying,"Flight was artificially capped");
    m.travel(1);
    check(!m.flying&&!m.hovering&&m.pose.grounded,"Travel did not clear flight");
    room.pieces[roof.piece].gone=false;

    m.travel(0);m.look(3.14159265f+2.44f,0);
    m.teleport({1.425f,-1.29f,m.radius+.00005f});
    m.toggleGrip();
    for(int i=0;i<160;++i)step(false,false,false,1,true);
    check(m.pose.up.y>.98f,"Missing wall launch contact");
    float wallHeight=m.pose.center.z;
    for(int i=0;i<40;++i)step(false,true,false,0,true);
    check(m.flying&&!m.grip&&m.pose.up.z>.999f&&m.pose.center.z>wallHeight+.25f,
          "Launch from wall did not restore world-up thrust");
}

static void perimeterTest(){
    // Lucerna and Orryx reached the hollow side of partition 116 because
    // changing x from 3.621 to 3.619 clamped y by up to 30 cm in one tick.
    // Isolate the four limits with an empty floor and a hovering body.
    Room room;
    room.pos={{-2,-2,0},{7,-2,0},{7,3,0},{-2,3,0}};
    room.idx={0,1,2,0,2,3};
    room.pieces.push_back({{-2,-2,0},{7,3,0},{},1,1,0,6});
    Motion m(room);
    for(V start:{V{3.623f,2.69f,.18f},V{3.623f,-1.445f,.18f},
                 V{1.473f,2.22f,.18f},V{-.808f,2.15f,.18f}}){
        m.travel(1);m.look(1.245f+(start.x>0?-1:1)*1.57079633f,0);
        m.teleport(start);
        for(int j=0;j<50;++j){
            V previous=m.pose.center;
            m.step(1.f/120,1,0,true,false,true,true);
            check(len(m.pose.center-previous)<.011f,"Stepped outline moved the body through a wall");
        }
        check(len(start-m.pose.center)<.004f,"Left the safety envelope at a corner");
        for(int j=0;j<30;++j)m.step(1.f/120,-1,0,true,false,true,true);
        check(len(start-m.pose.center)>.08f,"Could not back away from an outline corner");
    }
    std::cout<<"Passed four stepped perimeter limits and retreat.\n";
}

int main(){
    perimeterTest();
    clearanceTest();
    Room room=loadRoom();
    Motion m(room);
    phaseExitTest(room,m);
    std::cout<<"Passed Phase exit, recast, live destruction and radius-aware escape checks.\n";
    flightCornerTest(m);
    floorTest(m);
    wedgeTest(m);
    std::cout<<"Passed flight corner, tabletop collision and retreat under a slanted obstruction.\n";
    flightTest(room,m);
    std::cout<<"Passed double jump, hover, floor to table, ceiling approach, roof breach, midair recovery and landing.\n";
    auto tick=[&](float dir=0,bool jump=false){m.step(1.f/120,dir,0,true,jump);};
    for(float scale:{.5f,.75f,1.f,1.25f,1.5f,1.75f,2.f})for(float shape:{.75f,1.f,1.25f}){
        float r=.00345f*scale*shape;
        m.travel(1);
        check(m.resize(scale,r),"Resize blocked at starting spot");
        for(int i=0;i<9;++i){
            m.travel(i);
            for(int j=0;j<70;++j)tick();
            V p=m.pose.center,eye=m.camera.eye;
            check(m.pose.grounded,"Spawn must be grounded");
            float peak=0;
            for(int j=0;j<60;++j){
                tick(0,j==0);
                peak=std::max(peak,m.pose.center.z-p.z);
                check(m.camera.show&&len(m.camera.eye-eye)<.000003f,"Jump moved camera");
            }
            check(m.pose.grounded&&peak>.011f*scale&&peak<.014f*scale,"Jump arc");
            check(len(m.pose.center-p)<.00005f,"Landing moved spawn");
            V foot=m.pose.center-m.pose.up*m.radius;
            check(m.resize(1,.00345f)&&m.resize(scale,r),"Resize blocked on clear surface");
            check(len(m.pose.center-m.pose.up*m.radius-foot)<.000001f,"Resize moved ground contact");
        }
        m.travel(0);m.look(3.14159265f+2.44f,0);
        // Larger bodies take a wider path, 25 mm to the left of the original route.
        m.teleport({r>.0055f?1.4f:1.425f,-1.29f,r+.00005f});
        for(int i=0;i<30;++i)tick();
        V forward=m.camera.forward;m.toggleGrip();
        bool wall=false;
        for(int n=0;n<960;++n){
            tick(1);
            wall|=m.pose.up.y>.98f;
            check(m.camera.up.z>0&&len(m.camera.forward-forward)<.000001f,"Climb rotated view");
        }
        check(wall&&m.pose.up.z<-.98f&&m.pose.center.z>2.f,"Failed wall and ceiling traverse");
        V foot=m.pose.center-m.pose.up*m.radius;
        check(m.resize(1,.00345f)&&m.resize(scale,r),"Resize blocked on ceiling");
        check(len(m.pose.center-m.pose.up*m.radius-foot)<.000001f,"Resize moved ceiling contact");
        Hit ceiling=m.ray(m.pose.center,{0,0,1},.02f);
        check(ceiling.piece>=0&&!(room.pieces[ceiling.piece].flags&1),"Missing ceiling");
        room.pieces[ceiling.piece].gone=true;
        check(m.ray(m.pose.center,{0,0,1},.02f).piece<0,"Destroyed surface still hit");
        for(int j=0;j<90;++j)tick();
        check(m.pose.center.z<1.9f,"Still attached after ceiling destruction");
        room.pieces[ceiling.piece].gone=false;
        m.travel(1);m.arm=.024f;
        for(int j=0;j<150;++j){
            m.look(0,.01f);tick();
            check(m.camera.eye.z>.480f+.0015f*scale&&len(m.camera.eye-m.pose.center)>.019f*scale,"Lens clipping");
        }
        m.arm=.036f;
    }
    std::cout<<"Passed collider fit, 21 size and hitbox combinations, all spawns, jump, wall, ceiling, damage and lens clearance.\n";
    return 0;
}
