#pragma once
#include "clock.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <random>

// All timers count 120 Hz simulation steps. Menu frames never advance them.
inline constexpr int tickRate=120, primaryTicks=12, secondaryTicks=120, ultimateTicks=2400;
inline constexpr const char* difficultyNames[]={"Easy","Medium","Hard"};
inline constexpr const char* phaseNames[]={"DAY","AFTERNOON","NIGHT"};

struct Abilities {
 int primary=0,secondary=0,ultimate=0;
 // A normal climb costs 1 unit per tick. Sprint spends 0.98/0.56 as much.
 // The integer scale represents a 4 s tank and exactly 600 recharge ticks.
 static constexpr int capacity=9600, recharge=16;
 int fuel=capacity;
 bool depleted=false;
 void refresh(){*this=Abilities{};}
 void tick(){
  if(primary)--primary;
  if(secondary)--secondary;
  if(ultimate)--ultimate;
 }
 bool power(bool request,bool sprint,bool hover){
  if(request&&!depleted){
   fuel=std::max(0,fuel-((sprint&&!hover)?35:20));
   if(fuel==0)depleted=true;
   return true;
  }
  fuel=std::min(capacity,fuel+recharge);
  if(fuel==capacity)depleted=false;
  return false;
 }
};

struct ScareTrack {
 static constexpr int duration=174; // 1.45 seconds
 std::mt19937 engine{};
 int id=-1,remaining=0,until=0;
 std::array<int,3> gaps{};
 int draw(int lo,int hi){return std::uniform_int_distribution<int>(lo,hi)(engine);}
 void schedule(){
  // Any four consecutive intervals span at most 299 s, including the
  // initial delay. A 92 s ceiling leaves at least 23 s for a fourth draw.
  const int limit=std::min(92*tickRate,299*tickRate-gaps[0]-gaps[1]-gaps[2]);
  until=draw(22*tickRate,limit);
  gaps={gaps[1],gaps[2],until};
 }
 void reset(uint32_t seed){
  engine.seed(seed);id=-1;remaining=0;gaps={};schedule();
 }
 float phase()const{return 1.f-float(remaining)/duration;}
 bool tick(){
  if(remaining&&!--remaining)id=-1;
  if(--until>0)return false;
  id=draw(0,29);remaining=duration;schedule();
  return true;
 }
};

struct Session {
 bool survival=false;
 // Eligible for a personal best. Requires the standard clock at start;
 // Game::tick clears it for good on any step at another speed or body size.
 bool ranked=false;
 int difficulty=1;
 std::int64_t ticks=0;
 Abilities skills;
 ScareTrack scares;
 CycleSettings clock;
 int afternoonAt()const{return clock.seconds[0]*tickRate;}
 int nightAt()const{return (clock.seconds[0]+clock.seconds[1])*tickRate;}
 int dayTicks()const{return clock.total()*tickRate;}
 int cycle()const{return int(ticks%dayTicks());}
 int phase()const{
  int t=cycle();
  return t<afternoonAt()?0:t<nightAt()?1:2;
 }
 int days()const{return int(ticks/dayTicks());}
 float dusk()const{return std::min(1.f,float(cycle())/afternoonAt());}
 int phaseTicksLeft()const{
  int t=cycle();
  return (t<afternoonAt()?afternoonAt():t<nightAt()?nightAt():dayTicks())-t;
 }
 int remaining()const{return (phaseTicksLeft()+tickRate-1)/tickRate;}
 float remainingFraction()const{return float(phaseTicksLeft())/(clock.seconds[phase()]*tickRate);}
 void start(bool live,int tier,uint32_t seed,CycleSettings schedule={}){
  clock=schedule.valid()?schedule:CycleSettings{};
  survival=live;ranked=live&&clock.standard();difficulty=tier;ticks=0;skills.refresh();scares.reset(seed);
 }
};
