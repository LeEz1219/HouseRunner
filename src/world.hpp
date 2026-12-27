#pragma once
// The playable simulation: the player, the wildlife, the room's damage and the
// rules of a run. It draws nothing, plays nothing and reads no settings.
// CMake builds these files as their own library, where including the headers
// of the other parts is an error, and tests/world_test.cpp links to it alone.
#include "damage.hpp"
#include "fauna.hpp"
#include "motion.hpp"
#include "roster.hpp"
#include "session.hpp"

// Something that happened, for whoever presents it. World sends each one at
// the moment it happens, so its state is current when the call arrives.
struct Signal {
 enum Kind {
  Step,          // a step begins, after any queued attack. seconds is its length
  Light,         // the clock set the light. value is 1 when the phase changed
  Day,           // dawn, with its recovery
  Scare,         // value is the jump scare
  Jump,          // value is 1 in the air
  Recharged,     // an empty flight tank is full again
  Grip,          // the wall grip was switched
  Attack,        // value is 1 for the secondary. The charge is still in the pose
  Ultimate,
  Trait,         // value is the class
  PhaseWalkEnd,  // the player is back in clear space
  Impact,        // see Damage::impactPoint. value is 1 when something broke
  Kill,          // in Survival, after its recovery
  Critical,      // health fell to 30 or less
  Travel,        // value is the destination
  NoRoom,        // the new body does not fit here
  Stranded,      // no hunter can follow. Time here counts against the ranking
  Unranked,      // that time ran out
  Downed,        // defeat in Exploration, after the return. value is the species or -1
  Defeat         // the end of a Survival run
 } kind;
 int value=0;
 float seconds=0;
};

struct World {
 explicit World(Room& room):m(room),fauna(m),d(room){d.motion=&m;d.fauna=&fauna;fauna.enabled=false;}
 World(const World&)=delete;
 World& operator=(const World&)=delete;
 virtual ~World()=default;

 Motion m;
 Fauna fauna;
 Damage d;
 Session run;
 bool over=false; // a Survival run has ended in defeat

 // The player's hero, and body size and hitbox in percent.
 int hero=0,bodySize=100,hitbox=100;
 // Change them together. False when they do not fit where the player stands.
 // `start` marks the first fitting of a run or a menu, not a change in play.
 bool equip(int who,int scale,int box,bool start=false);
 // Personal bests compare the default 100% body and hitbox only.
 bool standardBody()const{return bodySize==100&&hitbox==100;}

 int initialLocation=1;
 int mode=0,explorationLight=0; // indices of `lights`. The clock sets mode in Survival
 float rate=1;                  // simulated seconds per real second
 void start(bool live,int tier,uint32_t seed,const CycleSettings& clock);
 void stop();
 void moveTo(int spot);
 // Advance by one tick of 1/tickRate seconds. False when the player fell.
 bool step(float dt,float walk,float strafe,bool sprint);
 // Set the light and the pace of the hunt from the clock.
 void survivalLight();

 // Controls. They act between steps. Times are in milliseconds.
 void jumpKey(bool down,unsigned now);
 bool hoverDown=false;
 void toggleGrip();
 // Two buttons can hold the primary: bit 0 is the fixed left button, bit 1
 // the bound key. The shot fires when the last one is released.
 void primary(int button,bool down);
 void secondary();
 void ultimate();
 void useTrait();
 void attack(bool secondary);
 void releaseControls();

 bool charging=false,jump=false;
 bool jumpDown=false,allowThrust=false,queuedJump=false,tapPrimed=false;
 unsigned lastTap=0;
 float pressedFor=0;
 int windTicks=0,primaryHeld=0;
 // Survival presses made during recovery. Primary waits for as long as it is
 // held, secondary for the last secondaryBuffer ticks.
 bool primaryQueued=false,secondaryQueued=false;

 // Class traits.
 int traitLeft=0,traitCooldown=0,traitTotal=0;
 bool activeTrait(int cls)const{return traitLeft>0&&roster[hero].classId==cls;}
 void endTrait();

 // What the hero's pose needs.
 int ultimatePose=0;
 bool heavy=false; // the last attack was a secondary or an ultimate
 float flightBlend=0,vertical=0;

protected:
 virtual void on(const Signal&){}

private:
 // Clear eligibility for a record at another speed, body or hitbox size.
 void qualify();
 // Warn about, then stop ranking, time on the roof without a way to follow.
 void checkReach();
 void queuedAttacks();
 void impacts(int count,int serial);
 void refreshOnKill(int before);
 void tickTrait();
};
