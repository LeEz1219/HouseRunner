#pragma once
// Same game event handlers and GL gallery as the interactive field guide.
template<class Key,class Draw>
static void exerciseGuide(Game& g,Key key,Draw draw){
 auto press=[&](int scan){key(scan,true);};
 g.change(Title);
 for(int n=0;n<5;++n)press(81);
 press(40);
 require(g.front&&g.page==Guide,"Guide unavailable from title");
 g.click(nullptr,175,-300);
 require(g.page==ScareGuide,"Scare gallery entry");draw();
 auto stamp=g.run.ticks;auto remaining=g.run.scares.remaining;
 g.click(nullptr,368,210);
 require(g.scareGuide.age==0&&g.scareGuide.entry==29,"Scare gallery hit");
 draw();press(41);press(81);press(40);draw();
 require(g.scareGuide.entry==0&&g.scareGuide.age>0,"Scare gallery controls");
 press(43);require(g.page==Guide&&g.scareGuide.age<0&&g.run.ticks==stamp&&
  g.run.scares.remaining==remaining,"Scare gallery changed the session");
 std::set<uint64_t> views;
 for(int i=0;i<speciesCount;i++){
  if(i==20)g.click(nullptr,0,-299);
  g.click(nullptr,-505,-230+25*(i%20));
  require(g.guide.specimen==i,"Incorrect guide list hit");
  for(int j=0;j<6;++j){
   g.click(nullptr,-253+74.6667f*j,237);
   require(g.guide.clip==j,"Incorrect animation hit");
  }
  press(31);
  require(g.guide.clip==1,"Incorrect animation shortcut");
  g.previewAge=.42f;
  views.insert(draw());
  auto& model=g.r.animalMeshes[i];
  require(model.count>1500&&model.parts>10,"Incomplete animated mesh");
 }
 require(views.size()==speciesCount,"Guide entries not distinct");
 press(81);require(g.guide.specimen==0,"Guide failed to wrap");
 press(44);require(g.guide.clip==2,"Guide clip cycle");
 float initial=g.yaw;press(79);require(g.yaw!=initial,"Rotate specimen");
 press(41);require(g.front&&g.page==Title,"Guide lost title");draw();
 press(40);press(41);g.click(nullptr,380,288);
 require(!g.front&&g.page==Guide,"Pause guide failed");
 g.click(nullptr,490,-295);require(g.page==Pause,"Guide lost pause");
 press(41);require(g.page==Play,"Cannot resume");
 // A lethal strike sends the player to the same travel point, preserving kills.
 g.fauna.start(2,1833);g.repair();g.travel(1);
 g.fauna.grace=0;g.fauna.health=1;g.fauna.lastHit=6;
 auto& ant=g.fauna.actors[0];ant.feet=g.m.pose.center+V{.009f,0,-g.m.radius};
 g.fauna.enter(0,Critter::Attack);
 for(int i=0;i<45;++i)g.tick(1.f/120,0,0,false);
 require(g.fauna.health==100&&g.fauna.grace>0&&g.m.location==1,"Lethal hit failed to respawn");
 g.command("fauna off");draw();require(!g.fauna.enabled&&g.r.fauna.empty(),"Wildlife switch");
 g.command("fauna on");g.repair();draw();
 require(g.r.fauna.size()==speciesCount&&g.r.webs.size()==3,"Incomplete reset");
 g.command("fauna off");
 puts("PASS: 40 guide entries, clip selector, live model bank, title and pause return, defeat, respawn, web and wildlife reset");
}
