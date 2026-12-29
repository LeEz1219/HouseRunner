#pragma once
#ifdef HR_SIMULATION
#error "The simulation must not depend on the settings"
#endif
#include "clock.hpp"
#include <string>

enum Action {
 Forward, Left, Back, Right, Sprint, Jump, Grip, Primary, Secondary, Respawn, Repair,
 TravelMap, Characters, Light1, Light2, Light3, ToggleHUD, Fullscreen, ToggleFPS,
 CycleQuality, ToggleSound, ToggleVSync, ToggleBlur, OpenConsole, PauseMenu, QuitGame, Hover, Ultimate, ClassTrait,
 ActionCount
};

const char* actionName(int action);
std::string keyName(int code);

struct ProfileValues {
 // SDL keyboard scancodes or 512 + SDL mouse button ID.
 int keys[ActionCount];
 static constexpr int baseSensitivity=50, baseMusic=40;
 int sensitivity=baseSensitivity, music=baseMusic;  // hundredths of the original speed, percent
 int sfx=100,scares=100;
 int& slider(int i){return i==0?sensitivity:i==1?music:i==2?sfx:scares;}
 int slider(int i)const{return i==0?sensitivity:i==1?music:i==2?sfx:scares;}
 int gpu=3;
 bool greenNVG=false;
 CycleSettings cycle;
 int records[3]{}; // best whole seconds by Survival difficulty on the standard cycle
 int model=0,size=100,hitbox=100,width=1280,height=720,quality=1;
 bool fullscreen=false,vsync=true,mute=false,blur=true,stats=false;
 ProfileValues();
 void defaults();  // Reset bindings only.
 int assign(int action,int code); // -2 reserved/invalid, -1 success, otherwise swapped action
 int action(int code) const;      // -1 for unassigned codes and fixed aliases
};

struct Settings : ProfileValues {
 // Absolute UTF-8 filename inside this Unreal project's Saved directory.
 // An empty name deliberately opts out of loading and saving.
 std::string profileFile;
 // Set when load() found a profile it could not use: damaged, hand-edited
 // or written by a newer version. The next save() moves that file to
 // demo3.conf.bak instead of destroying it. Never written to the profile.
 bool preserve=false;
 // Applies a profile only if every field is valid. On rejection the
 // personal bests found in the file are still merged into records.
 bool load();
 bool save();
 // Merge changes made in this session with a profile that may have
 // reappeared since launch. Report its old records to the results card.
 bool saveChanges(int (&priorRecords)[3]);
 // Launch options change the running game only. Call after applying them, so
 // later saves write what the player edits and leave the rest of the profile.
 void sessionOnly(){baseline=*this;}
 bool pendingRecord(int tier)const{return records[tier]>baseline.records[tier];}
private:
 ProfileValues baseline; // active values at the last successful load or write
 ProfileValues stored;   // the profile at that time, without launch options
};
