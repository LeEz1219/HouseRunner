#pragma once
#include "common.hpp"

struct CharacterInfo {
 const char *name, *type, *primary, *secondary;
 V accent;
 float wind;
 int classId;
 const char *ultimate;
};

// The class index drives the browser, simulation and audio/animation banks.
enum ClassIndex {KaijuClass, CthulhuClass, RobotClass, FantasyClass,
                 MarineClass, AlienClass, GhostClass, PetClass, ClassLimit};
struct HeroClass {const char *name,*trait,*description;int duration,cooldown;};
inline constexpr HeroClass heroClasses[]={
 {"Kaiju","Titan surge","Widen attacks and extend range by 45%. Deal 50% more damage to monsters.",6,18},
 {"Cthulhu Creature","Dread call","Stun nearby monsters in sight. Gain 10 HP per target.",4,21},
 {"Robot","Overclock","Charge twice as fast. Recharge weapons and flight at triple speed.",7,20},
 {"Fantasy Creature","Second sun","Restore 35 HP and fly without spending fuel.",8,24},
 {"War Marine","Bulwark","Raise a shield that absorbs every incoming hit.",5,20},
 {"Aliens","Veil","Vanish from sight, mask your scent and move silently. Attacks break stealth.",7,19},
 {"Ghost","Phase walk","Pass through monsters and obstacles. Return to safe ground if still inside.",4,16},
 {"House Pet","Zoomies","Sprint at double speed, shake off slows and jump higher.",8,18}
};
inline constexpr int classCount=int(std::size(heroClasses));
static_assert(classCount==ClassLimit);
inline constexpr CharacterInfo roster[]={
 {"Cindercrest","Crested titan","Plasma breath","Seismic stomp",{.20f,.99f,.88f},1.05f,KaijuClass,"Shockwave"},
 {"Relay","Cybernetic marksman","Pulse burst","Scatter fan",{.32f,.66f,1},.72f,RobotClass,"Ion barrage"},
 {"Mireglass","Venom mantis","Acid spit","Scythe cross",{.72f,1,.23f},.85f,KaijuClass,"Venom bloom"},
 {"Kestrel","Masked hunter","Ricochet","Blade orbit",{1,.53f,.17f},.65f,KaijuClass,"Razor tempest"},
 {"Solwing","Sunfire drake","Flame cone","Wing gust",{1,.33f,.05f},1.16f,FantasyClass,"Solar flare"},
 {"Quarry","Excavation mech","Core drill","Pile driver",{1,.81f,.14f},1.2f,MarineClass,"Fault line"},
 {"Vesper","Spectral warden","Hex seal","Soul spiral",{.81f,.40f,1},.97f,CthulhuClass,"Eclipse"},
 {"Axle","Wheel sentinel","Hub cannon","Wheel rush",{0.961f,0.675f,0.196f},.8f,RobotClass,"Roadbreaker"},
 {"Tidelock","Reef guardian","Sonic ripple","Pincer slam",{1,.38f,.32f},.86f,KaijuClass,"Tidal crash"},
 {"Volta","Storm moth","Chain bolt","Tesla cage",{.85f,1,.24f},.73f,KaijuClass,"Storm front"},
 {"Flux","Magnetic drone","Rail needle","Polarity net",{0.384f,0.929f,1.0f},.74f,RobotClass,"Magnetic storm"},
 {"Suture","Surgical automaton","Laser scalpel","Suture fan",{1.0f,0.388f,0.486f},.9f,RobotClass,"Redline"},
 {"Ashplume","Phoenix","Ember quill","Ash spiral",{1.0f,0.51f,0.275f},.82f,FantasyClass,"Rebirth"},
 {"Trice","Three-headed hound","Triple bite","Howl cone",{0.996f,0.31f,0.396f},1.08f,FantasyClass,"Hellgate"},
 {"Zephyr","Winged horse","Star lance","Hoof gust",{0.584f,0.753f,1.0f},.86f,FantasyClass,"Skyfall"},
 {"Bastion","Tracked tank","Siege shell","Canister",{0.71f,0.863f,0.318f},1.22f,MarineClass,"Rolling thunder"},
 {"Skimmer","Missile hovercraft","Wake torpedo","Missile rack",{0.282f,0.925f,0.745f},.88f,MarineClass,"Depth charges"},
 {"Osprey","Tiltrotor gunship","Tracer burst","Rocket pods",{1.0f,0.596f,0.302f},.68f,MarineClass,"Air strike"},
 {"Orryx","Abyssal squid","Ink bolt","Tentacle lash",{0.678f,0.4f,1.0f},1.06f,CthulhuClass,"Black tide"},
 {"Helix","Ancient nautilus","Pearl drill","Shell spiral",{0.302f,0.867f,0.824f},1.16f,CthulhuClass,"Maelstrom"},
 {"Argus","Many-eyed oracle","Eye ray","Gaze web",{1.0f,0.4f,0.663f},.93f,CthulhuClass,"Thousand eyes"},
 {"Spindle","Quilled stalker","Spine volley","Barb spray",{0.651f,0.961f,0.286f},.7f,AlienClass,"Briar field"},
 {"Auralis","Void manta","Comet tail","Plasma wings",{0.263f,0.808f,0.969f},.82f,AlienClass,"Aurora"},
 {"Prism","Crystal tripod","Split beam","Refraction",{0.929f,0.467f,1.0f},1.02f,AlienClass,"Supernova"},
 {"Riftjaw","Burrowing wyrm","Fang shot","Jaw crush",{1.0f,0.471f,0.314f},1.15f,AlienClass,"Rift cascade"},
 {"Pall","Hooded reaper","Soul hook","Scythe sweep",{0.439f,0.929f,0.737f},.95f,GhostClass,"Last harvest"},
 {"Lucerna","Lantern spirit","Wisp light","Lantern orbit",{0.502f,0.761f,1.0f},.84f,GhostClass,"Blue vigil"},
 {"Hollow","Headless knight","Spectral lance","Shield bash",{1.0f,0.647f,0.329f},1.06f,GhostClass,"Phantom charge"},
 {"Jinx","Haunted jester","Razor cards","Jack cascade",{1.0f,0.408f,0.675f},.76f,GhostClass,"Final encore"},
 {"Biscuit","Welsh corgi","Bark burst","Fetch toss",{1.0f,0.706f,0.325f},.68f,PetClass,"Big yap"},
 {"Domino","Tuxedo cat","Paw flick","Claw rake",{0.463f,0.906f,0.796f},.74f,PetClass,"Nine lives"},
 {"Taiga","Siberian husky","Frost bark","Snow kick",{0.408f,0.792f,1.0f},.97f,PetClass,"Polar howl"},
 {"Mochi","Calico cat","Yarn shot","Tail whip",{0.969f,0.627f,0.855f},.79f,PetClass,"Yarn storm"},
};
inline constexpr int heroCount=int(std::size(roster));
inline constexpr int classSize(int cls){
 int n=0; for(auto& hero:roster)n+=hero.classId==cls;return n;
}
inline constexpr int classMember(int cls,int at){
 for(int i=0;i<heroCount;++i)if(roster[i].classId==cls&&at--==0)return i;
 return 0;
}
inline constexpr int classRow(int id){
 int n=0;for(int i=0;i<id;++i)n+=roster[i].classId==roster[id].classId;return n;
}
static_assert([]{
 for(auto& hero:roster)if(hero.classId<0||hero.classId>=classCount)return false;
 for(int c=0;c<classCount;c++)if(classSize(c)<4)return false;
 return true;
}(),"Each hero needs a valid class, and each class needs at least four heroes");
