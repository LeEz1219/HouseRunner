#pragma once
#include "common.hpp"
#include <cstdint>
#include <vector>

struct Motion;
struct Fauna;

// Indices always refer to the original Room mesh. Body motion, visibility and
// the targeting ray consequently share a single authoritative break mask.
struct Damage {
    explicit Damage(Room& room);
    Motion* motion=nullptr;                  // optional landing probes for fragments
    Fauna* fauna=nullptr;
    Hit targetRay(V origin,V direction,float range);
    bool empowered=false;                 // active Kaiju trait at cast time
    void traitEffect(int classIndex,V center,float scale,V color);
    V muzzle{};                             // world-space emitter at trigger time
    int broken=0, removed=0, serial=0;
    std::vector<Instance> parts;
    void fire(Hit hit,float radius,bool stomp);
    void attack(int model,bool secondary,const Camera&,const Pose&,float size,float radius);
    void ultimate(int model,const Camera&,const Pose&,float size,float radius);
    int impactCount=0;                      // monotonic, includes delayed impacts
    V impactPoint{};
    float impactRadius=0;
    static constexpr int structureHP=240;
    struct StructureHit {
        int piece=-1, hp=0;
        float time=0;                       // HUD lifetime, in simulation seconds
    } structure;
    int durability(int piece)const;         // -1 protected/invalid, 0 destroyed
    void step(float dt);
    void repair();

private:
    struct Assembly {
        V lo{100,100,100}, hi{-100,-100,-100};
        std::vector<int> pieces, supports;
        int left=0;
        bool whole=false;
    };
    struct Integrity {
        int hp=structureHP;
        // At most twelve distinct damaging casts before a section breaks.
        // Retain all of them so a late pulse cannot hit twice between casts.
        std::vector<uint64_t> casts;
    };
    struct Body {
        V p, half, color, v, spin;
        float age=0, angle=0, speed=0, floor=0, probe=0;
        int bounces=0;
    };
    struct Particle {
        V origin, v, color;
        float age, duration, width, trail, coat;
    };
    enum Shape { Ray, Arc, Wave, Volley, Glob, Coil, Shard, Spiral, Sigil, Bloom, Helix, Wake, Comet, Paw, Hex, Pulse, Wisp };
    struct Effect {
        Shape shape;
        V a,b,axis,tint;
        float radius,age,life;
    };
    struct Strike {
        Hit hit;
        V tint;
        float delay,radius;
        bool area;
        // Only repeating shots are retraced at impact time.
        V origin{},forward{},emitter{};
        Shape trace=Volley;
        float range=0;
        // Snapshot the originating click, including charge, even if the
        // player changes form before the projectile lands.
        uint64_t volley=0;
        int damage=0;                     // base cost against one world section
        bool overdrive=false;             // wildlife bonus captured at release
        // A generated center is traced from origin when the impact lands, so
        // it stops at a solid unless an earlier layer has already broken.
        bool sheltered=false;
        // Volta resolves one hop at a time against the current break mask.
        int visited[7]{},links=0,limit=0;
        float linkRange=0;
    };
    struct Cast;
    uint64_t lastVolley=0;
    uint64_t structureVolley=0;
    std::vector<Strike> pending;
    std::vector<Effect> fx;
    void simulateAttacks(float dt);
    void drawAttacks();
    void strike(const Strike& s);
    bool nextLink(Strike& s);
    Room& room;
    std::vector<Assembly> groups;
    std::vector<Integrity> integrity;
    std::vector<int> baseOrder;
    std::vector<Body> bodies;
    std::vector<Particle> particles;
    uint32_t seed=4179;
    float flashAge=1, flashRadius=0;
    V point{}, normal{}, source{};
    bool beam=false, contact=false;

    float random();
    V direction();
    void indexRoom();
    void fracture(float radius,int directPiece,uint64_t volley,int power);
    void spray(float radius,V tint,V energy={.14f,.96f,.88f},int count=58);
    void drawParts();
    void landing(Body& body);
};
