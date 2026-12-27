#pragma once
#include <set>
#include <array>

// Uses the same SDL event dispatcher, full-size collision mesh, shader programs
// and render targets as normal play. No saved settings are read or overwritten.
template<class Key,class Draw> static void exerciseMenus(Game& g,Key key,Draw draw){
 auto press=[&](int k){key(k,true);};
 auto button=[&](int id,bool down){
  Event ev{};ev.type=down?0x401:0x402;ev.button.id=id;g.input(nullptr,ev);
 };
 press(41);press(81);press(81);press(40);
 require(g.page==Bindings,"Cannot enter controls");
 draw();
 require(g.row==-4&&g.prefs.sensitivity==50,"Default sensitivity slider");
 press(80);require(g.prefs.sensitivity==49,"Keyboard sensitivity");
 press(40);require(g.prefs.sensitivity==50,"Reset aiming");
 press(43);press(79);require(g.row==-3&&g.prefs.music==41,"Keyboard music level");
 press(40);require(g.prefs.music==40,"Reset music");
 press(43);press(80);
 require(g.row==-2&&g.prefs.sfx==99&&g.prefs.scares==100&&g.prefs.music==40,"Keyboard effects isolation");
 press(43);press(80);press(80);
 require(g.row==-1&&g.prefs.scares==98&&g.prefs.sfx==99&&g.prefs.music==40,"Keyboard jump scare isolation");
 press(40);require(g.prefs.scares==100&&g.prefs.sfx==99,"Reset jump scares only");
 g.click(nullptr,sliderStart(0),rowTop+44);
 require(g.sliderDrag==0&&g.prefs.sensitivity==10,"Drag start");
 g.slide(0,600);button(1,false);
 require(g.sliderDrag<0&&g.prefs.sensitivity==400,"Drag clamp and release");
 g.click(nullptr,sliderStart(1)+sliderWidth*.25f,rowTop+44);button(1,false);
 require(g.prefs.music==25,"Music slider");
 g.click(nullptr,sliderStart(2)+sliderWidth*.63f,rowTop+44);button(1,false);
 g.click(nullptr,sliderStart(3),rowTop+44);button(1,false);
 require(g.prefs.music==25&&g.prefs.sfx==63&&!g.prefs.scares&&g.prefs.sensitivity==400,
         "Independent audio sliders or jump scare mute failed");
 g.command("sensitivity 0.5");g.command("music 40");g.command("sfx 87");g.command("scares 32");
 require(g.prefs.sensitivity==50&&g.prefs.music==40&&g.prefs.sfx==87&&g.prefs.scares==32,
         "Console must update all four settings");
 g.command("sfx 100");g.command("scares 100");
 // The final entry in the shorter column must be reachable with the mouse.
 require(g.prefs.keys[ClassTrait]==514,"Middle mouse default");
 g.click(nullptr,294,bindTop+(ActionCount-1-bindRows)*bindPitch+13);
 require(g.bindings.binding==ClassTrait,"Trait capture missing");
 press(9);require(g.prefs.action(9)==ClassTrait,"Trait binding failed");
 press(40);button(2,true);button(2,false);
 require(g.prefs.action(514)==ClassTrait&&g.bindings.binding<0,"Restore middle mouse by click");
 g.click(nullptr,-366,bindTop+(Repair+1)*bindPitch+13);
 require(g.bindings.binding==Repair,"Repair capture missing");
 press(79);require(g.bindings.binding==Repair,"Aim key was consumed");
 press(41);require(g.bindings.binding<0&&g.page==Bindings,"Escape did not cancel capture");
 press(40);press(21);require(g.prefs.keys[Repair]==21&&g.prefs.keys[Respawn]==23,"Key conflict swap failed");
 g.click(nullptr,-400,bindTop+13);button(4,true);button(4,false);
 B keys[512]{};keys[26]=1;
 require(!g.held(Forward,keys,0)&&g.held(Forward,keys,8),"Mouse movement binding failed");
 g.click(nullptr,-390,bindTop+Jump*bindPitch+13);press(29);press(41);
 press(44);require(!g.jump,"Old jump key still fires");
 press(29);require(g.jump,"Reassigned jump key failed");
 press(41);g.click(nullptr,160,-205+74*2+30);press(58);
 require(g.prefs.keys[Forward]==26&&g.prefs.keys[Repair]==23&&g.prefs.keys[Jump]==44,"Default restore failed");
 g.click(nullptr,105,-274);require(g.page==Graphics,"Graphics tab failed");
 int width=g.prefs.width,height=g.prefs.height;
 press(81);g.prefs.width=640;g.prefs.height=360;
 press(79);draw();require(g.r.main.w==800&&g.r.main.h==600,"Resolution was not applied");
 g.click(nullptr,-496,rowTop+videoPitch+15);draw();require(g.r.main.w==640&&g.r.main.h==360,"Resolution decrement failed");
 g.prefs.width=width;g.prefs.height=height;g.resizeDisplay(nullptr);
 press(41);press(6);require(g.page==Cast,"Character shortcut failed");
 g.click(nullptr,351,-135);g.click(nullptr,392,-135);press(40);
 require(g.page==Play&&g.prefs.size==110&&g.prefs.hitbox==95&&
         std::abs(g.m.radius-.00345f*1.1f*.95f)<.0000001f,"Resize did not reach physics");
 press(6);g.click(nullptr,380,288);press(40);
 require(g.prefs.size==100&&g.prefs.hitbox==100,"Size reset failed");
 // Validate the same raw mouse delta at the legacy and new scale.
 auto turn=[&](int gain){
  g.prefs.sensitivity=gain;
  auto old=g.m.camera.forward;
  Event mouse{};mouse.type=0x400;mouse.motion.buttons=2;mouse.motion.dx=64;
  g.input(nullptr,mouse);
  auto now=g.m.camera.forward;
  return std::abs(std::atan2(old.x*now.y-old.y*now.x,old.x*now.x+old.y*now.y));
 };
 float full=turn(100),half=turn(50);
 require(full>.14f&&std::abs(full-2*half)<.0002f,"Aim gain not applied");
 puts("PASS: bindings, middle mouse, four isolated sliders, aim gain, console, render resolution and hitbox");

 std::set<uint64_t> portraits;
 std::set<std::string> themes;
 constexpr int sounds=int(std::size(heroSounds));
 for(int id=0;id<heroCount;++id){
  int cls=roster[id].classId;
  press(23);press(6);press(30+cls);
  require(g.page==Cast&&roster[g.candidate].classId==cls,"Number key selected wrong class");
  g.click(nullptr,-430,79+34*classRow(id)+12);
  require(g.candidate==id,"Member selection failed");
  press(81);
  require(g.candidate==classMember(cls,(classRow(id)+1)%classSize(cls)),"Roster navigation crossed classes");
  press(82);require(g.candidate==id,"Member wrap failed");
  require(g.musicScene(0)==Score::firstTheme+id,"Wrong hero theme");
  themes.insert(Score::themeTitle(id));
  g.click(nullptr,316,-66);require(!g.preview.secondary&&g.soundChoice==0&&g.previewAttack>0,"Primary pose missing");
  g.click(nullptr,316,-18);require(g.preview.secondary&&g.soundChoice==1&&g.previewAttack>0,"Secondary pose missing");
  g.click(nullptr,316,30);require(g.soundChoice==2&&g.previewAttack>0,"Ultimate preview");
  g.click(nullptr,316,94);require(g.soundChoice==HeroAudio::Trait&&g.previewTrait>0,"Trait card preview");
  press(27);require(g.soundChoice==2&&g.previewAttack>0,"Hero ultimate shortcut");
  button(2,true);button(2,false);
  require(g.soundChoice==HeroAudio::Trait&&g.previewTrait>0&&!g.traitLeft,"Middle mouse preview leaked into play");
  for(int i=0;i<sounds;i++){press(78);require(g.soundChoice==i,"Sound browser");}
  g.click(nullptr,515,154);require(g.soundChoice==0,"Click next sound");
  g.click(nullptr,223,154);require(g.soundChoice==sounds-1,"Click previous sound");
  if(id==2||id==4)press(11);
  portraits.insert(draw());
  require(g.preview.parts.size()>80,"Missing character preview");
  press(40);require(g.page==Play&&g.beast.model==id,"Character switch failed");
  g.animate(1.f/60);require(g.beast.parts.size()>80,"Missing model");
  auto snapshot=[&](float attack,bool alt){
   g.m.pose.attack=attack;g.beast.secondary=alt;g.animate(0);
   return g.beast.parts;
  };
  auto differs=[](const std::vector<Instance>& a,const std::vector<Instance>& b){
   if(a.size()!=b.size())return true;
   for(size_t j=0;j<a.size();++j)if(len(a[j].center-b[j].center)+len(a[j].ax-b[j].ax)+
      len(a[j].ay-b[j].ay)+len(a[j].az-b[j].az)>.000001f)return true;
   return false;
  };
  auto idle=snapshot(0,false),primary=snapshot(.72f,false),secondary=snapshot(.72f,true);
  require(differs(primary,idle)&&differs(secondary,idle)&&differs(primary,secondary),
          std::string(roster[id].name)+" lacks distinct attack poses");
  g.ultimate();require(g.ultimatePose==tickRate,"Ultimate missed its animation cue");
  for(int j=0;j<44;j++)g.tick(1.f/tickRate,0,0,false);
  const auto special=snapshot(.72f,true);
  const int remaining=g.ultimatePose;
  g.ultimatePose=0;
  const auto base=snapshot(.72f,true);
  require(differs(special,base),std::string(roster[id].name)+" missing Blender ultimate motion");
  g.ultimatePose=remaining;
  for(int j=0;j<remaining;j++)g.tick(1.f/tickRate,0,0,false);
  require(!g.ultimatePose,"Ultimate animation failed to stop");
  for(int alt=0;alt<2;alt++){
   press(23);
   int count=g.d.impactCount;
   if(!alt){
    button(1,true);
    for(int j=0;j<90;++j)g.tick(1.f/120,0,0,false);
    require(g.m.pose.charge>.4f,"Charge failed");
    button(1,false);
   }else{button(3,true);button(3,false);}
   require(g.m.pose.attack>0&&g.beast.secondary==bool(alt)&&!g.charging,"Wrong attack animation");
   for(int j=0;j<145;j++){
    g.tick(1.f/120,0,0,false);
    if(j==7)draw();
    for(auto& p:g.d.parts)require(std::isfinite(dot(p.center,p.center)),"Nonfinite attack");
   }
   require(g.d.impactCount>count&&g.d.structure.piece>=0&&!g.d.removed,std::string(roster[id].name)+(alt?" secondary":" primary")+" did not strike a target");
   for(auto& p:g.r.room.pieces)require(!(p.gone&&(p.flags&1)),"Boundary lost");
   press(23);require(g.d.parts.empty()&&!g.d.removed,"Repair incomplete");
  }
 }
 require(portraits.size()==heroCount&&themes.size()==heroCount,"Duplicate roster view or theme");
 press(6);
 for(int i=0;i<classCount;++i){
  g.click(nullptr,-430,-199+30*i+11);
  require(roster[g.candidate].classId==i&&classSize(i)>=4,"Class row click failed or class undersized");
 }
 press(41);require(g.page==Play,"Roster exit failed");
 press(41);press(14);require(!g.playing,"Pause quit shortcut missing");
 printf("PASS: %d classes, %d hero sound selections, %d playable rigs and themes, %d attack animations and strikes, trait previews, protected geometry, repair and exit\n",
        classCount,heroCount*sounds,heroCount,heroCount*3);
}

// Exercise the gate between SDL key events and fixed-step physics, including
// key auto-repeat, lost focus, rebound controls, and multiple events per frame.
template<class Draw> static void exerciseFlight(Game& g,Draw draw){
 auto key=[&](int scan,U time,bool down=true,bool repeat=false){
  Event ev{};ev.type=down?0x300:0x301;ev.time=time;ev.key.scan=scan;ev.key.repeat=repeat;g.input(nullptr,ev);
 };
 auto ticks=[&](int n){for(int i=0;i<n;i++)g.tick(1.f/120,0,0,false);};
 g.change(Title);draw();
 require(g.front&&!g.captured&&g.preview.flight==1&&g.r.backdrop.fbo,"Title was not ready");
 key(79,1);require(g.prefs.model==1&&g.page==Title,"Hero carousel");
 key(80,2);g.click(nullptr,-452,menuTop+menuPitch*2+10);
 require(g.page==Cast&&g.front,"Character menu");
 key(44,3);require(g.previewFlight,"Flight preview toggle");
 key(40,4);require(g.page==Title,"Character menu entered play");
 g.click(nullptr,-419,menuTop+menuPitch*3+12);require(g.page==Graphics,"Cannot enter graphics");
#ifdef __linux__
 key(79,12);require(g.pendingGpu(),"GPU choice did not change");draw();
 key(62,14);require(g.restart&&!g.playing,"Restart request failed");
 g.restart=false;g.playing=true;key(80,16);require(!g.pendingGpu(),"GPU restore failed");
#else
 key(79,12);draw();key(62,14);
 require(!g.pendingGpu()&&!g.restart&&g.playing,"Unexpected driver switch on system graphics");
#endif
 key(41,18);require(g.page==Title,"Wrong return page from Graphics");
 key(40,20);require(g.page==Play&&!g.front,"Failed to enter play");
 g.travel(1);ticks(4);
 float start=g.m.pose.center.z;
 key(44,100);ticks(8);key(44,165,true,true);ticks(38);
 require(!g.m.flying&&g.m.pose.grounded,"Single hold or repeat triggered flight");key(44,490,false);
 key(44,600);ticks(11);key(44,690,false);key(44,698);ticks(4);key(44,723,false);ticks(14);
 require(!g.m.flying&&g.m.pose.center.z-start>.019f,"Quick double-tap did not double jump");ticks(50);
 key(44,1450);key(44,1479,false);key(44,1877);ticks(28);
 require(!g.m.flying,"Slow double tap incorrectly flew");key(44,2101,false);
 g.travel(1);
 g.prefs.assign(Jump,29);g.prefs.assign(Hover,516);
 for(int i=0;i<heroCount;++i){
  g.travel(1);ticks(3);g.equip(i,100,100,true);
  key(29,3100);key(29,3140,false);key(29,3200);ticks(12);
  require(!g.m.flying,"Hold threshold missing");
  ticks(60);draw();
  require(g.m.flying&&!g.m.pose.grounded&&g.m.pose.center.z>start+.16f&&g.beast.flight==1,"Powered ascent missing");
  Event ev{};ev.type=0x401;ev.button.id=4;g.input(nullptr,ev);ticks(1);
  float z=g.m.pose.center.z;ticks(39);g.animate(.04f);
  require(g.m.hovering&&g.beast.hover&&std::abs(g.m.pose.center.z-z)<.0001f,"Remapped hover drift");
  ev.type=0x402;g.input(nullptr,ev);ticks(12);
  require(g.m.pose.center.z>z+.01f&&!g.m.hovering,"Resume climb failed");
  z=g.m.pose.center.z;key(29,4280,false);ticks(1);
  require(!g.m.flying&&g.m.pose.center.z<z,"Release did not force drop");ticks(120);
  require(g.m.pose.grounded,"Landing after flight");
 }
 g.prefs.defaults();g.travel(1);ticks(3);
 key(44,5000);key(44,5030,false);key(44,5100);ticks(35);
 Event focus{};focus.type=0x200;focus.win.id=13;g.input(nullptr,focus);
 require(g.page==Pause&&!g.jumpDown&&!g.allowThrust,"Focus loss left thrusters active");
 key(41,6100);ticks(3);require(!g.m.flying,"Pause latched flight");
 g.travel(1);g.equip(0,100,100,true);ticks(3);
 printf("PASS: title navigation, GPU policy, double tap, hold, remapped hover, release and landing on %d characters\n",heroCount);
}
