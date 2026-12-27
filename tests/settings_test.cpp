// Run from the repository root, no window or graphics device required.
// g++ -std=c++17 tests/settings_test.cpp src/settings.cpp -l:libSDL2-2.0.so.0 -o /tmp/d3-settings && /tmp/d3-settings
#include "../src/settings.hpp"
#include "../src/roster.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>

static void check(bool ok,const char* message){
 if(!ok)throw std::runtime_error(message);
}
static std::string replaceLine(std::string data,const std::string& line){
 auto key=line.substr(0,line.find('=')+1);
 auto start=data.find("\n"+key);
 check(start!=std::string::npos,"Test field missing");
 ++start;
 return data.replace(start,data.find('\n',start)-start,line);
}

int main(){
 Settings original,s;
 check(s.keys[Repair]==23&&s.keys[Characters]==6&&s.keys[QuitGame]==14,"T, C, K shortcuts");
 for(int i=0;i<ActionCount;++i){
  check(s.action(s.keys[i])==i,"Duplicate default");
  check(keyName(s.keys[i])!="?"&&*actionName(i),"Missing label");
  check(s.keys[i]!=74&&s.keys[i]!=77,"Requires Home or End");
 }
 for(int k=0;k<=517;++k)check(keyName(k).size()<=8,"Long control label");
 for(int k:{-1,0,41,53,68,79,80,81,82,89,97,512,513,515,518,9999}){
  check(s.assign(Forward,k)==-2&&s.action(k)==-1,"Reserved binding");
 }
 check(s.action(514)==ClassTrait&&keyName(514)=="MMB","Default middle button");
 check(s.assign(Jump,514)==ClassTrait&&s.action(44)==ClassTrait&&s.action(514)==Jump,
       "Middle button cannot be swapped");
 check(s.assign(ClassTrait,514)==Jump&&s.action(44)==Jump,"Restoring middle button");
 check(s.assign(ClassTrait,24)==-1&&s.action(514)==-1,"Trait remap kept a fixed mouse alias");
 check(s.assign(-1,25)==-2&&s.assign(ActionCount,25)==-2,"Invalid action");
 check(s.assign(Forward,7)==Right&&s.action(26)==Right&&s.action(7)==Forward,"Swap");
 check(s.assign(Forward,7)==-1,"Assign current key");
 check(s.assign(Primary,516)==-1&&s.assign(Secondary,517)==-1,"Mouse bindings");
 check(s.slider(0)==50&&s.slider(1)==40&&s.slider(2)==100&&s.slider(3)==100,"Slider defaults");
 s.sensitivity=31;s.music=67;s.sfx=85;s.scares=0;
 check(s.cycle.standard()&&s.cycle.total()==600,"Default clock");
 s.cycle.seconds={1200,30,210};
 check(s.cycle.valid()&&!s.cycle.standard(),"Valid slider limits");
 s.greenNVG=true;s.records[1]=674;s.gpu=1;s.model=9;s.size=150;s.hitbox=90;
 s.width=1920;s.height=1080;s.quality=2;
 s.fullscreen=s.mute=s.stats=true;s.vsync=s.blur=false;

 char temp[]="/tmp/houserunner-test-XXXXXX";
 check(mkdtemp(temp)!=nullptr,"Test directory");
 check(setenv("XDG_CONFIG_HOME",temp,1)==0,"Set test config home");
 check(!s.load()&&s.model==9,"Missing file changed settings");
 check(s.save(),"Initial save");
 Settings t;
 check(t.load(),"Restore saved settings");
 for(int i=0;i<ActionCount;++i)check(t.keys[i]==s.keys[i],"Binding persistence");
 check(t.cycle.seconds==s.cycle.seconds&&t.cycle.total()==1440,"Survival timing persistence");
 check(t.greenNVG&&t.records[1]==674&&t.keys[Ultimate]==27,"NVG, records and ultimate persistence");
 check(t.sensitivity==31&&t.music==67&&t.sfx==85&&t.scares==0,"Slider persistence");
 check(t.action(24)==ClassTrait&&t.action(514)==-1,"Saved trait binding");
 check(t.gpu==1&&t.keys[Hover]==224,"GPU and hover persistence");
 check(t.model==9&&t.size==150&&t.hitbox==90,"Character persistence");
 check(t.width==1920&&t.height==1080&&t.quality==2,"Graphics persistence");
 check(t.fullscreen&&t.mute&&t.stats&&!t.vsync&&!t.blur,"Toggle persistence");
 t.defaults();
 check(t.cycle.seconds==s.cycle.seconds&&t.model==9&&t.width==1920&&t.fullscreen&&t.sfx==85&&!t.scares,"Bindings reset changed settings");
 for(int i=0;i<ActionCount;++i)check(t.keys[i]==original.keys[i],"Reset binding");
 t.keys[Jump]=t.keys[Grip];
 check(!t.save()&&t.load()&&t.keys[Jump]==44,"Rejected save overwrote config");

 std::string file=std::string(temp)+"/houserunner/demo3.conf";
 std::ifstream input(file);
 const std::string valid((std::istreambuf_iterator<char>(input)),{});
 check(valid.find("HouseRunner demo3 v6\n")==0,"Wrong settings version");
 // Slot 7 belongs to Axle in v5. Verify the full roster, swapped middle
 // button and opposite endpoints for both independent effect channels.
 t.sfx=0;t.scares=100;
 check(t.assign(Jump,514)==-1,"Middle button unavailable after a remap");
 for(int id=0;id<heroCount;id++){
  t.model=id;
  check(t.save(),"Could not save new hero");
  t.model=-1;
  check(t.load()&&t.model==id&&t.sfx==0&&t.scares==100&&t.action(514)==Jump&&t.action(24)==ClassTrait,
        "v6 hero, volume or mouse binding did not round trip");
 }
 // A v5 profile has no phase lengths, even when it contains an Axle selection.
 std::string v5=valid.substr(0,valid.find("daySeconds="));
 v5.replace(v5.find("v6"),2,"v5");
 std::ofstream(file)<<replaceLine(v5,"model=7");
 check(t.load()&&t.model==7&&t.cycle.standard()&&t.sfx==85&&t.scares==0&&
       t.records[1]==674&&t.action(24)==ClassTrait&&t.greenNVG,"v5 migration");
 t.cycle.seconds={30,1200,1200};
 check(t.save()&&t.load()&&t.cycle.total()==2430&&t.model==7,"v5 to v6");
 t.cycle.seconds[1]=0;
 check(!t.save()&&t.load()&&t.cycle.seconds[1]==1200,"Invalid schedule overwrote config");
 // Reconstruct the exact v4 field order. It had music, but no independent
 // effect gains or class binding. Existing controls and records must survive.
 std::string v4=v5.substr(0,v5.find("sfx="));
 v4.replace(v4.find("v5"),2,"v4");
 v4.erase(v4.find("Class trait="),std::string("Class trait=24\n").size());
 std::ofstream(file)<<v4;
 check(t.load()&&t.model==9&&t.music==67&&t.sensitivity==31&&t.greenNVG&&t.records[1]==674&&
       t.sfx==100&&t.scares==100&&t.action(514)==ClassTrait,"v4 migration");
 for(int i=0;i<ClassTrait;i++)check(t.keys[i]==s.keys[i],"v4 lost a saved binding");
 check(t.save()&&t.load()&&t.action(514)==ClassTrait&&t.sfx==100&&t.scares==100,"v4 to v6 resave");
 std::string v3=v4.substr(0,v4.find("sensitivity="));
 v3.replace(v3.find("v4"),2,"v3");
 std::ofstream(file)<<v3;
 check(t.load()&&t.music==40&&t.sensitivity==50&&t.greenNVG&&t.records[1]==674&&t.keys[Primary]==516,"v3 migration");
 std::string v2=v4.substr(0,v4.find("Ultimate="))+"gpu=1\n";
 v2.replace(v2.find("v4"),2,"v2");
 v2=replaceLine(v2,"Secondary attack=27");
 std::ofstream(file)<<v2;
 check(t.load()&&t.keys[Secondary]==29&&t.keys[Ultimate]==27&&t.gpu==1,"Upgrade default X binding");
 std::string old=v4.substr(0,v4.find("Hover="));
 old.replace(old.find("v4"),2,"v1");
 old=replaceLine(old,"Jump=224");
 std::ofstream(file)<<old;
 check(t.load()&&t.gpu==0&&t.keys[Jump]==224&&t.keys[Hover]!=224&&t.size==150&&t.keys[Primary]==516,"Legacy upgrade");
 for(const auto& legacy:{old,v2,v3,v4}){
  std::ofstream(file)<<replaceLine(legacy,"model=7");
  check(t.load()&&t.cycle.standard()&&t.model==0&&t.size==150&&t.action(514)==ClassTrait&&t.sfx==100&&t.scares==100,
        "Retired hero slot or new defaults migrated incorrectly");
  check(t.save()&&t.load()&&t.model==0,"Retired hero reappeared after resave");
 }
 auto reject=[&](std::string data){
  std::ofstream(file)<<data;
  t.model=4;t.sfx=7;t.scares=66;t.cycle.seconds={30,360,900};
  check(!t.load()&&t.model==4&&t.sfx==7&&t.scares==66&&t.cycle.total()==1290,"Bad config was accepted or partly applied");
 };
 reject(valid.substr(0,valid.size()/2));
 reject(valid+"trailing bytes");
 reject(valid.substr(0,valid.find("nightSeconds=")));
 reject(std::string(valid).replace(valid.find("v6"),2,"v7"));
 reject(std::string(valid).replace(valid.find("v6"),2,"v06"));
 reject("HouseRunner demo3 v");
 reject(replaceLine(v4,"model=10"));
 reject(replaceLine(valid,"model="+std::to_string(heroCount)));
 for(auto field:{"sensitivity=9","sensitivity=401","music=-1","music=101","sfx=-1","sfx=101","scares=-1","scares=101",
                 "daySeconds=0","daySeconds=31","afternoonSeconds=-30","afternoonSeconds=1201",
                 "nightSeconds=0","nightSeconds=1230","nightSeconds=999999999999999","gpu=4","model=-1","size=0","hitbox=-1","width=9999999999999999","height=0","quality=3","fullscreen=2",
                 "Jump=41","Jump=8","Jump=512","Class trait=44","Class trait=515"})reject(replaceLine(valid,field));
 check(s.save()&&t.load(),"Recover malformed config");
 std::ofstream(file)<<replaceLine(old,"Wall grip=228");
 check(t.load()&&t.keys[Jump]==224&&t.keys[Grip]==228&&t.keys[Hover]!=224&&t.keys[Hover]!=228,"Both Ctrl keys already bound");

 // A profile that cannot be used keeps its personal bests, and the next save
 // moves it to demo3.conf.bak instead of destroying it. This includes a
 // profile written by a newer version after a downgrade.
 const std::string backup=file+".bak";
 auto contents=[](const std::string& name){
  std::ifstream in(name,std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)),{});
 };
 check(s.save()&&t.load()&&!t.preserve&&!std::filesystem::exists(backup),"Valid profile flagged for backup");
 std::string newer=std::string(valid).replace(valid.find("v6"),2,"v7");
 newer=replaceLine(replaceLine(newer,"easyBest=31"),"hardBest=2")+"futureField=1\n";
 std::ofstream(file)<<newer;
 Settings u;u.model=4;u.records[2]=45;
 check(!u.load()&&u.preserve&&u.model==4&&u.keys[Jump]==44,"Newer profile was applied");
 check(u.records[0]==31&&u.records[1]==674&&u.records[2]==45,"Records not recovered from a newer profile");
 check(contents(file)==newer&&!std::filesystem::exists(backup),"Loading changed the rejected profile");
 check(u.save()&&!u.preserve&&contents(backup)==newer,"Rejected profile was not kept");
 Settings w;
 check(w.load()&&w.model==4&&w.records[0]==31&&w.records[1]==674&&w.records[2]==45,"Recovered records were not saved");
 w.model=5;
 check(w.save()&&contents(backup)==newer,"A later save replaced the backup");
 // Complete but invalid, then cut off mid-line: only whole lines count.
 const std::string damaged=replaceLine(replaceLine(valid,"Jump=41"),"mediumBest=900");
 std::ofstream(file)<<damaged;
 Settings v;
 check(!v.load()&&v.preserve&&v.records[1]==900&&v.keys[Jump]==44&&v.model==0,"Damaged profile salvage");
 v.keys[Jump]=v.keys[Grip];
 check(!v.save()&&v.preserve&&contents(file)==damaged&&contents(backup)==newer,"Rejected save moved the profile");
 v.defaults();
 check(v.save()&&!v.preserve&&contents(backup)==damaged,"Second rejected profile was not kept");
 const std::string cut=valid.substr(0,valid.find("hardBest="))+"hardBest=9999";
 std::ofstream(file)<<cut;
 Settings c;
 check(!c.load()&&c.preserve&&c.records[1]==674&&c.records[2]==0,"Truncated record line was trusted");
 std::ofstream(file).close();
 check(!c.load()&&c.preserve,"Empty profile was not kept");
 std::filesystem::remove(file);
 Settings x;
 check(!x.load()&&!x.preserve&&x.save()&&contents(backup)==damaged,"Missing profile replaced the backup");
 // Launch options last for one session. Saving another edit must not store
 // them, whether the profile is present, lost mid-session or not yet written.
 int prior[3]{};
 Settings base;base.model=9;base.quality=2;base.sensitivity=31;
 check(base.save(),"Profile for launch options");
 auto launch=[&](Settings& o){
  const bool found=o.load();
  o.mute=true;o.vsync=false;o.quality=0;o.width=960;o.height=540;o.model=4;o.sessionOnly();
  return found;
 };
 auto untouched=[](const Settings& p,int model,int quality){
  return !p.mute&&p.vsync&&p.quality==quality&&p.width==1280&&p.height==720&&p.model==model;
 };
 Settings live,saved;
 check(launch(live),"Load before launch options");
 live.stats=true;
 check(live.saveChanges(prior)&&saved.load()&&saved.stats&&untouched(saved,9,2),"Launch options were saved with an edit");
 live.music=12;
 check(live.saveChanges(prior)&&saved.load()&&saved.music==12&&untouched(saved,9,2),"Launch options were saved by a later edit");
 check(live.mute&&live.quality==0&&live.model==4,"Saving changed the running game");
 live.quality=1;
 check(live.saveChanges(prior)&&saved.load()&&untouched(saved,9,1),"Editing a launch option was not saved");
 std::filesystem::remove(file);
 live.assign(Jump,live.keys[Grip]);
 check(live.saveChanges(prior)&&saved.load()&&untouched(saved,9,1)&&saved.sensitivity==31&&saved.music==12&&saved.stats&&
       saved.keys[Jump]==live.keys[Jump]&&saved.keys[Grip]==live.keys[Grip],"Lost profile was not rebuilt");
 std::filesystem::remove(file);
 Settings first;
 check(!launch(first),"Expected no profile");
 first.stats=true;first.records[1]=77;
 check(first.saveChanges(prior)&&saved.load()&&saved.stats&&saved.records[1]==77&&untouched(saved,0,1),
       "First save stored launch options");
 check(t.load(),"Profile after backup tests");
 check(setenv("HOME",temp,1)==0&&setenv("XDG_CONFIG_HOME","relative",1)==0,"Set test home");
 check(!t.load()&&t.save()&&t.load(),"XDG fallback");
 check(std::filesystem::exists(std::string(temp)+"/.config/houserunner/demo3.conf"),"Bad fallback path");
 std::filesystem::remove_all(temp);
 puts("PASS v1-v6 profile migration, retired slot, entire roster, MMB and key swaps, four control sliders, three independent Survival timings, corrupt files, rejected-profile backup with record recovery and XDG fallback");
}
