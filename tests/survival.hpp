#pragma once
template<typename Key,typename Draw>
static void exerciseSurvival(Game& g,Key key,Draw draw){
 auto press=[&](int scan){key(scan,true);};
 auto ticks=[&](int count){while(count-->0)g.tick(1.f/tickRate,0,0,false);};
 auto button=[&](int id,bool down){
  Event e{};e.type=down?0x401:0x402;e.button.id=id;g.input(nullptr,e);
 };
 // A confirm in the first moments belongs to the fight, not the results card.
 auto retry=[&](){
  press(44);press(40);g.click(nullptr,-140,130);
  require(g.page==GameOver,"Results card took a stray confirm");
  for(int i=0;i<40;++i)draw();
  press(40);
 };
 g.returnToTitle();press(81);press(40);
 require(g.page==SurvivalSetup&&g.row==1,"Default Medium");
 // Use the controls players see, including the shared release path for drags.
 g.click(nullptr,cycleUI::track,cycleUI::knobY(0));
 require(g.sliderDrag==0&&g.prefs.cycle.seconds[0]==CycleSettings::minSeconds,"Day slider minimum");
 g.slide(g.sliderDrag,999);button(1,false);
 require(g.sliderDrag<0&&g.prefs.cycle.seconds[0]==CycleSettings::maxSeconds,"Day slider release and maximum");
 g.click(nullptr,430,-58);require(g.prefs.cycle.standard(),"Cycle reset button");
 g.click(nullptr,cycleUI::track-29,cycleUI::knobY(2));
 require(g.prefs.cycle.seconds[2]==90,"Night decrement");
 press(58);press(43);require(g.row==1&&g.prefs.cycle.standard(),"Reset and return to selected tier");
 press(43);press(80);press(81);press(79);press(81);
 Event wheel{};wheel.type=0x403;wheel.wheel.y=1;g.input(nullptr,wheel);
 const std::array<int,3> custom{270,210,150};
 require(g.prefs.cycle.seconds==custom&&g.prefs.cycle.total()==630,"Independent durations");
 draw();press(40);require(g.row==1,"Enter returns to difficulty");
 const int best=g.prefs.records[1];
 press(40);
 require(g.run.survival&&g.run.clock.seconds==custom,"Run ignored custom schedule");
 g.change(Bindings);press(63);g.click(nullptr,300,235);
 require(g.page==Bindings&&g.run.clock.seconds==custom,"Survival cycle was editable mid-run");
 press(41);
 g.run.ticks=g.run.afternoonAt()/2-1;ticks(1);
 require(g.mode==0&&g.r.daylightBlend==.5f,"Custom sunrise to theater interpolation");
 g.run.ticks=g.run.afternoonAt()-1;ticks(1);require(g.mode==1&&g.r.daylightBlend==1,"Custom theater time");
 g.run.ticks=g.run.nightAt()-1;ticks(1);require(g.mode==2,"Custom night time");
 const bool green=g.prefs.greenNVG;
 press(32);require(g.r.greenNVG!=green&&g.mode==2,"Custom night phosphor");press(32);
 g.run.ticks=g.run.dayTicks()-1;ticks(1);
 require(g.mode==0&&g.run.days()==1&&g.r.daylightBlend==0,"Custom dawn");
 g.fauna.health=0;g.fauna.slayer=0;ticks(1);
 require(g.page==GameOver&&!g.newRecord&&g.prefs.records[1]==best,"Custom run changed standard record");
 retry();require(g.page==Play&&g.run.clock.seconds==custom&&g.run.ticks==0,"Custom retry");
 press(41);press(42);g.title.select(g,4);press(63);
 require(g.page==SurvivalSetup&&g.row==cycleUI::firstRow&&g.prefs.cycle.seconds==custom,"Controls shortcut");
 press(58);press(43);require(g.row==1&&g.prefs.cycle.standard(),"Restore standard schedule");
 puts("PASS: duration sliders, steppers, wheel, keyboard, reset, custom phase changes, NVG, retry and records");
 draw();press(40);draw();
 require(g.run.survival&&g.fauna.population==25&&g.r.fauna.size()==25,"Medium population");
 auto& s=g.run;
 auto trait=[&](){button(2,true);button(2,false);};
 const auto& klass=heroClasses[roster[g.prefs.model].classId];
 trait();require(g.traitLeft==klass.duration*tickRate&&g.traitCooldown==klass.cooldown*tickRate,
                 "Survival trait did not arm");
 draw();
 press(41);auto n=s.ticks;auto next=s.scares.until;ticks(360);
 require(s.ticks==n&&s.scares.until==next&&g.traitLeft==klass.duration*tickRate&&
         g.traitCooldown==klass.cooldown*tickRate,"Menu advanced simulation");press(41);
 ticks(1);trait();
 require(g.traitLeft==klass.duration*tickRate-1&&g.traitCooldown==klass.cooldown*tickRate-1,
         "Survival trait bypassed recovery");
 press(31);require(g.mode==0,"Manual override of clock");
 int loc=g.m.location;press(89);press(21);press(23);
 require(g.m.location==loc&&s.survival,"Travel or repair reset Survival");
 s.ticks=s.afternoonAt()-2;ticks(1);require(g.mode==0&&g.r.daylightBlend>.999f,"Late day");
 ticks(1);require(g.mode==1&&g.r.daylightBlend==1,"Theater");
 s.ticks=s.nightAt()-1;ticks(1);require(g.mode==2,"Night");
 auto night=draw();press(32);require(draw()!=night&&g.mode==2,"Phosphor toggle");
 int index=0;while(!g.fauna.actors[index].spawned||len(wildlife[index].home-g.m.pose.center)<.6f)index++;
 auto& a=g.fauna.actors[index];a.hp=0;g.fauna.enter(index,Critter::Down);a.age=a.delay;
 g.fauna.health=75;g.fauna.lastHit=4;
 s.ticks=s.dayTicks()-1;ticks(1);
 // Look around until the nest is out of view.
 for(int turn=0;turn<8&&!a.hp;++turn){g.m.look(.7854f,0);ticks(13);}
 require(g.mode==0&&s.days()==1&&a.hp==160&&g.fauna.health==90&&g.fauna.day==2,"Dawn state");
 g.fauna.health=0;g.fauna.slayer=index;ticks(1);draw();
 require(g.page==GameOver&&g.prefs.records[1]>=s.clock.total(),"Death or high score");
 retry();require(g.page==Play&&s.ticks==0&&g.fauna.health==100&&g.fauna.kills==0&&!g.traitLeft&&!g.traitCooldown,"Retry");
 press(41);press(42);
 require(g.page==Title&&!g.run.survival,"Leave run");
 // A record needs real-time speed and the default body and hitbox on every
 // step. Each run outlasts the current best, then dies after one more step.
 // The final control changes speed while paused and restores it first.
 for(int variant=0;variant<4;++variant){
  const int record=g.prefs.records[1],hero=g.prefs.model;
  g.beginRun(true,1);
  require(g.run.ranked,"Standard run started unranked");
  if(variant==0)g.command("timescale 0.5");
  if(variant==1||variant==2)
   require(g.equip(hero,variant==1?90:100,variant==2?95:100,true),"Smaller hero for record test");
  if(variant==3){g.command("timescale 0.5");g.command("timescale 1");}
  ticks(1);
  require(g.run.ranked==(variant==3),"Unranked step not detected");
  s.ticks=std::int64_t(record+2)*tickRate+7;g.fauna.health=0;g.fauna.slayer=0;ticks(1);
  require(g.page==GameOver,"Record test run did not end");
  if(variant<3)draw();
  if(variant==3)require(g.newRecord&&g.prefs.records[1]==record+2,"Standard run lost its record");
  else require(!g.newRecord&&g.prefs.records[1]==record,"Timescale or custom size set a record");
  require(g.equip(hero,100,100,true),"Restore default size");
  press(41);require(g.page==Title&&!g.run.survival,"Leave record test");
 }
 for(int level:{0,2}){
  g.click(nullptr,-400,menuTop+menuPitch+10);g.click(nullptr,-400,-52+level*62);
  draw();
  require(s.survival&&g.r.fauna.size()==size_t(Fauna::tierCount(level)),"Difficulty click");
  g.returnToTitle();
 }
 press(40);draw();require(!s.survival&&!g.fauna.enabled&&g.r.fauna.empty(),"Exploration hostile spawn");
 // Scares share a visual/audio clock and have no combat owner or damage.
 s.scares.until=1;ticks(1);
 require(s.scares.id>=0&&s.scares.remaining==174,"Scare trigger");
 std::set<uint64_t> appearances;
 for(int i=0;i<30;i++){
  s.scares.id=i;s.scares.remaining=120;
  g.audio.scare(i);appearances.insert(draw());
 }
 ticks(120);
 require(appearances.size()==30&&s.scares.id<0&&g.fauna.health==100&&g.d.removed==0,"Scare isolation");
 // Two immediate releases, secondaries and ultimates between ticks. Retain
 // full charge, but never gate a subsequent input on an Exploration timer.
 for(int hero=0;hero<heroCount;++hero){
  g.repair();g.equip(hero,100,100,true);
  for(int attempt=0;attempt<2;++attempt){
   button(1,true);require(g.charging,"Primary input blocked in Exploration");
   button(1,false);require(!g.beast.secondary,"Primary skipped");
   button(3,true);button(3,false);require(g.beast.secondary,"Secondary skipped");
   int impacts=g.d.impactCount;
   press(27);require(g.d.impactCount>impacts,"Ultimate skipped");
   trait();
   int cls=roster[hero].classId;
   require(g.activeTrait(cls)&&g.traitLeft==heroClasses[cls].duration*tickRate&&!g.traitCooldown,
           std::string(roster[hero].name)+" Exploration trait failed");
   require(!s.skills.primary&&!s.skills.secondary&&!s.skills.ultimate,"Exploration cooldown");
  }
 }
 g.equip(0,100,100,true);g.repair();g.travel(0);
 g.jumpDown=g.allowThrust=true;g.pressedFor=.2f;
 ticks(74);g.hoverDown=true;ticks(3600);
 require(g.m.flying&&g.m.hovering&&s.skills.fuel==Abilities::capacity&&!s.skills.depleted,"Unlimited hover");
 g.hoverDown=false;ticks(700);
 require(g.m.flying&&g.m.pose.center.z>2.096f&&s.skills.fuel==Abilities::capacity,"Unlimited ascent");
 g.jumpDown=false;ticks(1);require(!g.m.flying,"Exploration release");
 printf("PASS: consecutive primary, secondary, ultimate and class trait inputs on %d heroes, 30 s hover and unlimited ascent\n",heroCount);
 g.beginRun(true,1,311);
 button(1,true);button(1,false);button(3,true);press(27);
 require(s.skills.primary==12&&s.skills.secondary==120&&s.skills.ultimate==2400,"Independent inputs");
 ticks(11);button(1,true);require(!g.charging,"Primary retriggered too early");
 ticks(1);button(1,true);require(g.charging,"Primary remained blocked");
 button(1,false);ticks(108);require(!s.skills.secondary&&s.skills.ultimate==2280,"Tick offsets");
 g.beginRun(true,0,403);g.fauna.health=83;g.fauna.lastHit=6;
 for(int i=0;i<speciesCount;i++)if(g.fauna.actors[i].spawned){
  g.fauna.actors[i].feet=g.m.pose.center+V{.015f,0,0};break;
 }
 trait();require(g.traitCooldown>0,"Trait cooldown before kill");
 s.skills.primary=5;s.skills.secondary=8;s.skills.fuel=0;s.skills.depleted=true;
 press(27);
 require(g.fauna.kills>=1&&!s.skills.primary&&!s.skills.secondary&&!s.skills.ultimate&&
         s.skills.fuel==Abilities::capacity&&!s.skills.depleted&&!g.traitCooldown&&g.fauna.health==std::min(100,83+g.fauna.kills),"Kill refresh");
 g.returnToTitle();
 for(bool sprint:{false,true}){
  g.beginRun(true,1,311);g.m.travel(0);g.jumpDown=g.allowThrust=true;g.pressedFor=.2f;
  int budget=0;
  while(!s.skills.depleted&&budget<500){g.tick(1.f/tickRate,0,0,sprint);++budget;}
  require(g.m.pose.center.z>2.096f&&g.m.pose.center.z<2.12f&&s.skills.depleted,"Floor to ceiling");
  ticks(599);require(!g.m.flying&&s.skills.depleted,"Empty flight lockout");
  ticks(1);require(s.skills.fuel==Abilities::capacity&&!g.m.flying,"Flight recovery");
 }
 g.returnToTitle();press(40);g.travel(1);
 puts("PASS: survival menus, populations, pause, phases, phosphor, dawn, records, retry, 30 jump scares, cooldowns, kill refresh and floor-to-ceiling fuel");
}
