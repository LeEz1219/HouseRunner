#pragma once
#include "motion.hpp"
#include "pacing.hpp"
#include "navigation.hpp"
#include "climb.hpp"
#include "creature_sounds.hpp"
#include <array>

// The array index is the persistent asset ID, shared by the mesh bank and WAV files.
// Times and world measurements use seconds and metres.
struct Species {
    const char *name, *strike, *tactic, *counter;
    int location, damage;
    float length, sight, hearing, speed, windup, recovery, memory;
    V home;
};
inline constexpr Species wildlife[]={
 {"Carpenter ant","Mandible bite","Follows a winding food trail. A loud shot draws it straight to the source.",
  "Cross its trail quietly or get above the tabletop.",1,9,.015f,.132f,.19f,.119f,.26f,.75f,2.4f,{.272f,-.128f,.480f}},
 {"German cockroach","Rush bite","Scatters from bright light before darting in from one side.",
  "In bright light, aim for the turn after its first dash.",7,11,.022f,.145f,.24f,.24f,.21f,.82f,2.2f,{4.551f,.241f,.03956f}},
 {"Silverfish","Tail lash","Weaves left and right in the shadows. Avoids long chases in bright light.",
  "Back away from its sideways rush in daylight.",5,8,.017f,.14f,.155f,.16f,.28f,.85f,1.7f,{-.028f,.854f,0}},
 {"Earwig","Forceps pinch","Circles behind its target, then turns its tail toward the strike.",
  "Step away as the pincers turn toward you.",3,14,.021f,.143f,.15f,.142f,.34f,1.15f,2.3f,{1.315f,-.355f,0}},
 {"House centipede","Venom bite","Accelerates along the last direction of travel and cuts across your path.",
  "Change direction after it builds speed. Its bite slows you briefly.",2,16,.043f,.231f,.25f,.322f,.27f,1.35f,3.2f,{.434f,-.381f,0}},
 {"Pill bug","Armored ram","Stops to brace, then rolls straight ahead. Its shell rocks before the charge.",
  "Dodge sideways and strike while it recovers.",3,13,.019f,.105f,.21f,.112f,.48f,1.28f,1.9f,{1.608f,-.399f,0}},
 {"Carpet beetle","Shell bash","Pauses between short, quick bursts. Turns slowly once a burst starts.",
  "Keep moving across its path. Aim for the pause.",2,10,.012f,.107f,.142f,.14f,.31f,.96f,2.1f,{.583f,-.307f,0}},
 {"House cricket","Spring kick","Closes the gap in a series of hops, then springs at the last position.",
  "Move off its line during the crouch before a kick.",0,13,.028f,.195f,.29f,.192f,.36f,1.02f,2.6f,{1.443f,.23f,0}},
 {"Jumping spider","Pounce","Watches from cover, freezes to aim and leaps at a moving target.",
  "Break line of sight or sidestep once the leap starts.",4,17,.015f,.18f,.089f,.169f,.4f,1.24f,2.4f,{2.104f,-.753f,.755f}},
 {"Cellar spider","Silk cast","Waits on silk for vibrations and casts a slowing thread from a distance.",
  "Stop moving near its web and dodge the cast sideways.",5,10,.015f,.093f,.238f,.114f,.55f,1.6f,1.8f,{-.072f,.463f,0}},
 {"Cobweb spider","Snare bite","Guards a small web and charges intruders. A bite tangles your feet.",
  "Bait it to the edge of its web, then retreat beyond its tether.",8,15,.017f,.146f,.19f,.144f,.37f,1.23f,2.6f,{4.567f,-.254f,.03956f}},
 {"Housefly","Dive strike","Flies a looping patrol, then banks high and dives at the target.",
  "Strafe during the dive and fire as it pulls away.",1,8,.013f,.193f,.175f,.204f,.27f,.98f,1.9f,{.136f,-.067f,.523f}},
 {"Mosquito","Blood drain","Tracks from above. A successful strike restores some of its health.",
  "Listen for the whine and climb or drop before it reaches you.",3,9,.012f,.179f,.12f,.167f,.26f,.92f,3.4f,{1.511f,-.505f,.073f}},
 {"Yellowjacket","Sting","Lines up a fast sting, overshoots, then returns for another pass.",
  "Change altitude during the windup and fire as it passes.",6,19,.024f,.225f,.25f,.327f,.34f,1.48f,3.3f,{2.418f,.768f,.114f}},
 {"Clothes moth","Wing buffet","Drifts toward a charging weapon and sweeps through a wide arc.",
  "Release your charge early and stay outside its wingspan.",4,11,.015f,.137f,.108f,.139f,.4f,1.1f,2.3f,{2.162f,-.624f,.853f}},
 {"Fruit fly","Needle jab","Darts in a tight orbit, rushes the center and immediately backs out.",
  "Wait for its orbit to narrow before using an area attack.",7,6,.009f,.136f,.094f,.17f,.19f,.7f,1.5f,{4.79f,.206f,.081f}},
 {"House mouse","Snap bite","Follows footsteps, flanks to one side and flees briefly when wounded.",
  "Walk instead of sprinting. Use the retreat to charge a shot.",0,19,.089f,.253f,.395f,.255f,.43f,1.22f,3.9f,{1.84f,.116f,0}},
 {"Brown rat","Heavy lunge","Sniffs out noise, commits to a long straight lunge and needs time to turn.",
  "Step across its charge. Keep distance while it turns around.",8,29,.155f,.287f,.462f,.296f,.61f,1.66f,4.6f,{4.877f,-.505f,.03956f}},
 {"House gecko","Tongue strike","Waits for movement and flicks its tongue along a narrow line.",
  "Freeze outside close range or dodge sideways as it aims.",6,17,.066f,.276f,.093f,.23f,.48f,1.29f,2.85f,{2.784f,.532f,0}},
 {"Common house shrew","Double snap","Sweeps the floor for sounds and makes two quick bites before backing off.",
  "Fly out of reach or stay clear until both bites finish.",7,13,.075f,.178f,.333f,.278f,.24f,1.35f,3.6f,{4.714f,-.216f,.03956f}},
 {"Fire ant","Burning sting","Tracks a fresh trail, then races down the inside of your last turn.",
  "Reverse course suddenly to throw off the intercept.",7,10,.008f,.125f,.204f,.176f,.22f,.74f,2.7f,{4.5064f,.0366f,.0395f}},
 {"Bed bug","Piercing bite","Waits in the sofa passage. Stalks slowly until the last short sprint.",
  "Break sight before it closes the final gap.",2,8,.008f,.145f,.18f,.13f,.29f,.98f,3.4f,{.674f,-.203f,0}},
 {"Cat flea","Vault bite","Crouches between bounding leaps and launches at your old position.",
  "Change direction as it leaves the floor.",2,11,.006f,.17f,.21f,.218f,.31f,1.04f,2.3f,{.8578f,-.1692f,0}},
 {"Termite soldier","Mandible lock","Guards wood in a short loop, then closes in a series of angled runs.",
  "Wait for the change of direction and slip away.",1,13,.013f,.122f,.252f,.135f,.32f,1.25f,2.2f,{.2074f,-.2414f,.48f}},
 {"Stink bug","Acrid spray","Shuffles sideways and sprays down a narrow lane. The cloud slows movement.",
  "Move across the spray line during the windup.",4,9,.017f,.159f,.152f,.109f,.55f,1.5f,2.4f,{2.039f,-1.032f,.7577f}},
 {"Scorpion","Venom barb","Waits for movement. Turns in an arc to strike with a slowing barb.",
  "Use the long tail curl to leave striking distance.",5,22,.059f,.174f,.246f,.176f,.52f,1.76f,3.4f,{-.3322f,.7705f,0}},
 {"Wolf spider","Running leap","Sprints to cut off fast prey and jumps across the remaining gap.",
  "Walk quietly, then sidestep when it crouches.",0,16,.024f,.221f,.167f,.313f,.31f,1.29f,2.85f,{1.3363f,.0753f,0}},
 {"Black widow","Venom bite","Lies still on silk. Vibrations draw it out in a spiraling rush.",
  "Approach in the air or retreat past the web.",8,18,.016f,.116f,.242f,.137f,.42f,1.52f,2.35f,{4.394f,-.492f,.0395f}},
 {"Green mantis","Scythe clasp","Freezes to aim, then sweeps its forelegs across a narrow lane.",
  "Slip sideways at the start of the sweep.",3,20,.062f,.278f,.137f,.204f,.48f,1.46f,3.1f,{1.6658f,-.4888f,0}},
 {"Millipede","Coil slam","Walks a rolling curve, curls tight, then uncoils in a short ram.",
  "Circle it when the coil tightens.",5,12,.048f,.14f,.218f,.124f,.44f,1.22f,2.4f,{.0918f,.4872f,0}},
 {"House slug","Slime jet","Glides toward movement in steady waves and fires a slowing jet.",
  "Strafe across its aim before the slime lands.",6,9,.044f,.164f,.21f,.078f,.57f,1.43f,2.95f,{2.6295f,.3008f,0}},
 {"Garden snail","Shell shove","Peeks out between slow glides and surges with its shell lowered.",
  "Back away during its pause.",3,11,.038f,.127f,.146f,.082f,.47f,1.4f,2.6f,{1.2418f,-.2055f,0}},
 {"Ladybird","Wingcase ram","Climbs in a corkscrew, then folds its wings into a diving ram.",
  "Wait for the wings to close before dodging.",0,10,.01f,.18f,.131f,.198f,.35f,1.03f,2.f,{1.605f,.494f,.062f}},
 {"Lacewing","Scissor bite","Banks from side to side in a figure eight before nipping at close range.",
  "Aim at the crossing of the loops.",3,9,.018f,.207f,.168f,.19f,.26f,.97f,2.4f,{1.4246f,-.1664f,.066f}},
 {"Honey bee","Hook sting","Checks your flank in a wide hook, dives and climbs back out.",
  "Dodge toward the center of its turn.",6,14,.016f,.18f,.224f,.259f,.33f,1.31f,2.7f,{2.38f,.541f,.072f}},
 {"Drain fly","Gnat nip","Skims low over the floor and rises in short vertical bursts.",
  "Hold aim low for the final approach.",7,7,.007f,.129f,.156f,.163f,.22f,.82f,2.1f,{4.645f,.244f,.078f}},
 {"Pantry moth","Dust veil","Drawn to charged weapons, it drifts overhead and sheds slowing dust.",
  "Release the charge and move away from its shadow.",8,10,.014f,.165f,.136f,.16f,.41f,1.24f,2.8f,{4.694f,-.492f,.105f}},
 {"Paper wasp","Spear sting","Predicts your path, accelerates and follows through beyond its strike.",
  "Reverse direction after it commits.",0,18,.026f,.248f,.246f,.364f,.32f,1.54f,3.65f,{1.985f,.344f,.106f}},
 {"Field mouse","Ambush bite","Traces wide paths across the floor and doubles back after taking a hit.",
  "Listen for its retreat and wait for the return run.",2,17,.085f,.225f,.392f,.277f,.38f,1.25f,4.1f,{1.054f,-.353f,0}},
 {"Dwarf hamster","Cheek rush","Sniffs from cover, builds speed in stages and rushes straight ahead.",
  "Move sideways as it commits to the last dash.",8,21,.093f,.22f,.354f,.25f,.47f,1.43f,3.7f,{4.7278f,-.3082f,.0395f}}
};
inline constexpr int speciesCount=sizeof(wildlife)/sizeof(wildlife[0]);
static_assert(speciesCount==40);
inline bool airborne(int i){return (i>=11&&i<=15)||(i>=32&&i<=37);}
inline constexpr const char* behaviorNames[]={"Resting","Patrolling","Alert","Hunting","Attacking","Hurt","Searching","Returning","Recovering","Down"};
struct Critter {
    enum State { Rest, Patrol, Alert, Chase, Attack, Hurt, Search, Return, Recover, Down };
    State state=Rest;
    V feet{},home{},last{},goal{},aim{},course{},track{},clue{},origin{},forward{};
    float yaw=0,phase=0,age=0,delay=0,seen=0,sense=0,voice=0,guard=0,bank=0;
    float turn=0,drop=0,hop=0,blocked=0,retreat=0;
    int hp=0,hits=0,clip=0,legs=0;
    float dread=0;
    bool visible=false,heard=false,spawned=false;
    // Restored at dawn, waiting for its nest to leave the player's view.
    bool returning=false;
    // Independent of the current state so hit-stun cannot cancel recovery.
    float cooldown=0, poise=0, sweep=0, report=0, scentTime=-1;
    int role=0;
    Climb climb;
    PathPlan path;
    float excluded=0,withdraw=0;
    // Chase progress towards striking range of a target near quarry. While
    // foiled, an animal ignores a player who is still out of its reach there.
    float closest=100,lull=0,foiled=0;
    bool routing=false;
    V quarry{};
    bool assigned=false;
    unsigned revision=0;
    V sector{};
    int waypoint=0,visits=0;
    float nextFlight=0;
    std::array<V,3> route{};
    struct Contact {uint64_t volley=0; int applied=0;};
    std::array<Contact,16> contacts{};
    unsigned nextContact=0;
};
struct Fauna {
    Motion& m;
    std::array<Critter,speciesCount> actors{};
    CreatureSounds* audio=nullptr;
    int health=100,slayer=-1,focus=-1,kills=0,hitId=-1;
    float time=0,nextReturn=0,grace=0,stun=0,flash=0,lastHit=0,noise=0,hitMarker=0;
    V previous{},velocity{},noiseAt{};
    uint32_t rng=1833,seed=1833;
    static constexpr int tierHP(int tier){return 120+40*tier;}
    static constexpr int tierCount(int tier){return 10+15*tier;}
    int difficulty=2,maxHP=tierHP(2),population=tierCount(2),day=1;
    float daylightBlend=-1;
    balance::Pacing pace;
    Navigation navigation;
    bool beginClimb(int i,V dest);
    void advanceClimb(int i,float dt);
    void morning(int daySeconds);
    void heal(int points,bool trait=false);
    void updatePacing(int phase,float seconds);
    int biteDamage(int i) const;
    void pressureWave(float dt,int engaged,bool contact);
    struct Director {
        struct Trail {V area{}; float time=-100;};
        std::array<Trail,28> trail{};
        int next=0, pulses=0, alerts=0;
        float pulse=7,radio=0,pressure=0,still=0,tread=0,habit=0;
        V anchor{},previousStep{},heading{};
        bool moving=false,backstage=false,hasSector=false;
        int stage=0,navBudget=0,withdrawals=0;
        bool needsScout=false;
        float nextRetry=0,menace=0,reportAge=-1,hold=0,assess=0,relax=0;
        unsigned revision=0;
        V sector{};
    } director;
    void start(int tier,uint32_t randomSeed);
    void dawn();
    bool enabled=true,cloaked=false,guarded=false;
    explicit Fauna(Motion& motion):m(motion){reset();}
    void reset();
    void onTravel();
    void step(float dt,int light);
    float sightFactor(int light)const;
    float hearingFactor(int light)const;
    void alarm(V source);
    void blast(V point,float radius,int direct=-1,int power=20,uint64_t volley=0);
    Hit trace(V origin,V dir,float limit);
    V center(int i)const;
    float size(int i)const;
    float reach(int i)const;
    void emit(int i,int kind,float gain=1.f);
    bool blocked(V a,V b);
    void enter(int i,Critter::State state);
    bool follows(V at){
        V approach;
        return navigation.follows(m.geometry,at,&approach)&&!blocked(approach,at);
    }
private:
    friend struct DirectorFixture;
    float random();
    // A nest falls to the next intact surface when its support is gone.
    V nest(int i);
    bool secluded(int i,V at);
    void spawn(int i,V at);
    void spawn(int i){spawn(i,nest(i));}
    // The one way a fallen animal comes back, for dawn and scheduled sweeps:
    // its death clip has ended and the player cannot see it appear.
    bool refill(int i);
    void returnFallen();
    void direct(float dt);
    void assess(float dt,int engaged,bool contact);
    void broadcast(V area,int count,bool sweep);
    void release(int i,bool failed);
    void investigate(int i,float dt);
    bool pursue(int i,float gap,float dt);
    void stalled(int i);
    bool crossRoom(int i,float dt);
    void dispatch(V hint,int sender,int count,float radius=100);
    void followScent(int i);
    void think(int i,float dt,int light);
    void steer(int i,V target,float speed,float dt,bool commit=false);
    void sense(int i,int light);
    void strike(int i);
};
