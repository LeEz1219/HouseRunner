#pragma once

#include "common.hpp"
#include "../RunnerBed.h"
#include <memory>

// One footprint for player collision, creature steering and route planning.
// In particular the kitchen extends beyond both edges of the living room.
namespace apartmentBounds {
inline constexpr float west=-1.35f,east=6.08f;
inline constexpr float south(float x){return x>3.62f?-1.46f:-1.40f;}
inline constexpr float north(float x){return x>3.62f?2.71f:x>1.47f?2.41f:x<-.805f?2.186f:1.92f;}
inline constexpr bool contains(V p){
    return p.x>=west&&p.x<=east&&p.y>=south(p.x)&&p.y<=north(p.x);
}
}

// Distances are in metres. Arm is the requested distance at default size.
// Nearby obstructions shorten the scaled boom without changing that setting.
struct Motion {
    explicit Motion(Room& room);
    ~Motion();
    const Room& geometry;
    const std::vector<Runner::BedSection>& bedSections() const;
    Pose pose{};
    Camera camera{};
    bool grip=false, flying=false, hovering=false;
    bool phasing=false,zoomies=false;
    V safePhase{};
    void beginPhase();
    bool endPhase();
    bool canMaterialize();
    // Where ending Phase walk now would leave the player.
    V phaseReturn();
    int location=1;
    float arm=.036f;
    float size=1.f, radius=.00345f;
    // The spherical collider's centre is one radius above the feet. Returns
    // false without changing pose if the requested radius would clip geometry.
    bool resize(float newSize,float newRadius);
    // The same test for a player centred elsewhere, without resizing.
    bool fits(float newSize,float newRadius,V center);
    void travel(int zeroBased);
    void teleport(V playerCenter);
    void look(float rightRad,float upRad);
    // Jump is a one-tick impulse. Boost and hover are continuous inputs.
    // Hover suppresses thrust along world Z while keeping horizontal steering.
    void step(float dt,float forward,float strafe,bool sprint,bool jump,
              bool boost=false,bool hover=false);
    bool canJump()const{return pose.grounded||airJumpAvailable;}
    void toggleGrip();
    void aim(float dt);
    Hit ray(V origin,V dir,float maxDistance);
private:
    struct Collision;
    std::unique_ptr<Collision> world;
    V heading{},horizontal{},velocity{};
    float pitch=0, pivot=0, lift=0, takeoff=0, cooldown=0, boom=1;
    bool ballistic=false,airJumpAvailable=false;
    void orient(V n);
    void detach(bool jump);
    void advance(float dt);
};
