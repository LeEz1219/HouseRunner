#include "../src/session.hpp"
#include <cstdio>
#include <stdexcept>
#include <set>

void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void checkClock(){
 Session s;
 // Visit every selectable schedule. The boundary tick belongs to the new
 // phase, and a fractional second on the old clock must still display 00:01.
 int schedules=0;
 for(int day=30;day<=1200;day+=30)
 for(int afternoon=30;afternoon<=1200;afternoon+=30)
 for(int night=30;night<=1200;night+=30){
  CycleSettings clock{{day,afternoon,night}};
  require(clock.valid(),"Valid schedule rejected");
  require(clock.standard()==(day==300&&afternoon==180&&night==120),"Record eligibility");
  s.clock=clock;
  const int end=(day+afternoon+night)*tickRate;
  require(s.dayTicks()==end&&s.afternoonAt()==day*tickRate&&
          s.nightAt()==(day+afternoon)*tickRate,"Phase boundaries");
  // Exercise integer tick math beyond the signed 32-bit range.
  constexpr int n=210000;
  s.ticks=std::int64_t(n)*end;
  for(int phase=0;phase<3;phase++){
   int seconds=clock.seconds[phase];
   require(s.days()==n&&s.phase()==phase&&s.remaining()==seconds&&
           s.remainingFraction()==1.f,"First phase tick");
   require(s.dusk()==(phase?1.f:0.f),"Phase lighting start");
   s.ticks+=seconds*tickRate/2;
   require(s.remainingFraction()==.5f&&s.dusk()==(phase?1.f:.5f),"Midpoint");
   s.ticks+=seconds*tickRate/2-1;
   require(s.phase()==phase&&s.remaining()==1&&s.phaseTicksLeft()==1,"Last phase tick");
   require(phase?s.dusk()==1.f:s.dusk()<1.f,"Transition lighting");
   ++s.ticks;
  }
  require(s.days()==n+1&&s.cycle()==0&&s.phase()==0&&s.dusk()==0.f,"Shared dawn tick");
  schedules++;
 }
 require(schedules==64000,"Unexpected schedule count");
 CycleSettings custom{{90,30,150}};
 s.start(true,1,27,custom);
 custom.seconds[1]=300;
 require(s.dayTicks()==270*tickRate&&s.remaining()==90,"Run clock changed with preferences");
 s.start(true,2,42,{{0,0,0}});
 require(s.clock.standard()&&s.phase()==0,"Invalid start failed to fall back");
 s.start(true,1,7);
 require(s.clock.standard()&&s.dayTicks()==600*tickRate&&s.remaining()==300,"Default migration");
 for(int t=0;t<600*tickRate*4;t++){
  s.ticks=t;
  int second=t/tickRate%600;
  require(s.phase()==(second<300?0:second<480?1:2),"phase duration");
  require(s.days()==t/(600*tickRate),"day rollover");
  require(s.remaining()==(second<300?300:second<480?480:600)-second,"time to next phase");
  require(s.dusk()>=0&&s.dusk()<=1,"dimming range");
 }
}
// Seeds must replay on every platform, whichever standard library built it.
static void checkScareSeeds(){
 constexpr int expected[][2]={{26,10448},{3,15745},{1,19930},{24,24288},{15,31697}};
 ScareTrack s;s.reset(12345);
 int n=0;
 for(int t=0;n<5&&t<40000;t++)if(s.tick()){
  require(s.id==expected[n][0]&&t==expected[n][1],"Scare schedule changed for a known seed");
  n++;
 }
 require(n==5,"Missing scares");
#ifdef __GLIBCXX__
 // Earlier Linux results came from the library's own distribution.
 std::mt19937 same(77);s.engine.seed(77);
 for(int i=0;i<2000000;i++){
  const int lo=i%3?2640:0,hi=i%3?lo+120+i%8281:29;
  require(s.draw(lo,hi)==std::uniform_int_distribution<int>(lo,hi)(same),"Draws differ from libstdc++");
 }
#endif
}
int main(){
 checkClock();
 checkScareSeeds();
 int longest=0,events=0;
 std::set<int> kinds;
 for(int seed=1;seed<=512;seed++){
  ScareTrack a,b;
  a.reset(seed);b.reset(seed);
  int prev[4]{};
  // Every interval ending at an event contains that event and three
  // preceding ones. In the worst case the window opens just after a scare.
  for(int t=1;t<=30*60*tickRate;t++){
   bool active=a.tick();
   require(active==b.tick()&&a.id==b.id,"Replay diverged");
   if(!active)continue;
   ++events;kinds.insert(a.id);
   require(a.id>=0&&a.id<30,"Invalid scare ID");
   longest=std::max(longest,t-prev[0]);
   require(t-prev[0]<300*tickRate,"Rolling five-minute guarantee");
   require(t-prev[3]>=22*tickRate,"Overlapping events");
   for(int j=0;j<3;j++)prev[j]=prev[j+1];
   prev[3]=t;
  }
 }
 require(kinds.size()==30,"Missing scare");
 Abilities x;
 x.primary=primaryTicks;x.secondary=secondaryTicks;x.ultimate=ultimateTicks;
 for(int j=1;j<=2400;++j){
  x.tick();
  require(x.primary==std::max(0,12-j)&&x.secondary==std::max(0,120-j)&&x.ultimate==2400-j,"Independent cooldowns");
 }
 for(int flight=0;flight<3;++flight){
  int t=0;
  while(!x.depleted){require(x.power(true,flight==1,flight==2),"Power lost");t++;}
  require(t==(flight==1?275:480),"Fuel budget");
  for(int j=1;j<=600;j++){
   require(!x.power(true,false,false),"Restarted without a full charge");
   require(x.depleted==(j<600),"Recharge duration");
  }
 }
 printf("PASS: 120 Hz clock, all 64000 cycles, snapshot and extended ticks, exact cooldowns and flight. %d scares over 512 half-hour runs, all 30 IDs, max four-gap span %.3f s.\n",events,double(longest)/tickRate);
}
