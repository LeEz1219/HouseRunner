#pragma once
#include <array>

// Durations are stored as whole seconds, independent of the simulation rate.
// Only the editable pre-run profile is persisted. Each run snapshots a copy.
struct CycleSettings {
 static constexpr int minSeconds=30,maxSeconds=1200,stepSeconds=30;
 static constexpr std::array<int,3> defaults{300,180,120};
 std::array<int,3> seconds=defaults;
 constexpr int total() const{return seconds[0]+seconds[1]+seconds[2];}
 constexpr bool standard() const{
  return seconds[0]==defaults[0]&&seconds[1]==defaults[1]&&seconds[2]==defaults[2];
 }
 constexpr bool valid() const{
  for(int s:seconds)
   if(s<minSeconds||s>maxSeconds||(s-minSeconds)%stepSeconds!=0)return false;
  return true;
 }
};
static_assert(CycleSettings{}.valid());
