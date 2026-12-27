// Input timing, window keys and preference writes, driven through the same
// event handler as the game. No window, GPU or audio device is needed.
#include "../src/game.hpp"
#include "combat_fixture.hpp"
#include <cstdlib>
#include <filesystem>
#include <memory>

namespace {
using combat::dt;
using combat::require;
constexpr float roof=.012f;
// An open floor with a low slab over one side. The default body fits below
// it and a 200% body does not.
Room arena(){
    Room r=combat::floorArena();
    V a{.05f,-.1f,roof},b{.25f,.1f,roof+.02f};
    r.pieces.push_back({a,b,{},1,0,int(r.idx.size()),36});
    auto base=unsigned(r.pos.size());
    for(int n=0;n<8;n++)r.pos.push_back({n&1?b.x:a.x,n&2?b.y:a.y,n&4?b.z:a.z});
    for(int n:{0,2,3,0,3,1, 4,5,7,4,7,6, 0,4,6,0,6,2,
               1,3,7,1,7,5, 0,1,5,0,5,4, 2,6,7,2,7,3})r.idx.push_back(base+n);
    return r;
}
void ticks(Game& g,int n){for(int i=0;i<n;i++)g.tick(dt,0,0,false);}
void button(Game& g,int id,bool down){
    Event e{};e.type=down?0x401:0x402;e.button.id=B(id);g.input(nullptr,e);
}
void key(Game& g,int scan){
    Event e{};e.type=0x300;e.key.scan=scan;g.input(nullptr,e);
}
void begin(Game& g,int hero=0){
    g.beginRun(true,1,311);
    require(g.equip(hero,100,100,true),"Could not equip hero");
    g.captured=true;
    g.m.teleport({0,0,g.m.radius});
    for(auto& a:g.fauna.actors){a={};a.state=Critter::Down;}
}
void heldPrimary(Game& g){
    auto& s=g.run.skills;
    for(int early=1;early<=primaryTicks;early++){
        begin(g);button(g,1,true);button(g,1,false);
        require(s.primary==primaryTicks,"Shot did not arm its recovery");
        ticks(g,primaryTicks-early);
        button(g,1,true);
        require(!g.charging&&s.primary==early,"Charge began during recovery");
        ticks(g,early);
        require(!g.charging&&!s.primary,"Charge gained a tick");
        ticks(g,1);
        require(g.charging&&g.windTicks==1,"Held press was lost");
        ticks(g,4);button(g,1,false);
        require(!g.charging&&s.primary==primaryTicks,"Held press did not fire on release");
    }
    // A press released before the recovery ends must not fire on its own.
    begin(g);button(g,1,true);button(g,1,false);ticks(g,2);
    button(g,1,true);ticks(g,2);button(g,1,false);
    ticks(g,40);require(!g.charging&&!s.primary,"Released press fired by itself");
    // Opening a menu or firing the ultimate drops the hold, like a charge.
    for(bool menu:{true,false}){
        begin(g);button(g,1,true);button(g,1,false);button(g,1,true);
        if(menu){g.change(Pause);g.change(Play);}else g.ultimate();
        ticks(g,40);require(!g.charging,"Stale press survived");
        button(g,1,false);
    }
}
void bufferedSecondary(Game& g){
    auto& s=g.run.skills;
    for(int left:{1,secondaryBuffer,secondaryBuffer+1}){
        begin(g);button(g,3,true);button(g,3,false);
        ticks(g,secondaryTicks-left);
        button(g,3,true);button(g,3,false);
        require(s.secondary==left,"Secondary skipped its recovery");
        ticks(g,left);require(!s.secondary,"Secondary fired too early");
        ticks(g,1);
        const bool fired=s.secondary==secondaryTicks-1;
        require(fired==(left<=secondaryBuffer),"Wrong secondary buffer");
        ticks(g,secondaryTicks+secondaryBuffer);
        require(!s.secondary,"One press fired twice");
    }
    begin(g);button(g,3,true);ticks(g,secondaryTicks-2);button(g,3,true);
    g.change(Pause);g.change(Play);ticks(g,20);
    require(!s.secondary,"Buffered secondary survived a menu");
}
// Game::screens is indexed by Page, so its order must follow the enumeration.
void screenOrder(Game& g){
    const std::pair<Page,Screen*> pages[]={{Play,&g.play},{Pause,&g.pause},{Map,&g.map},{Console,&g.console},
        {Cast,&g.cast},{Bindings,&g.bindings},{Graphics,&g.graphics},{Title,&g.title},{Guide,&g.guide},
        {SurvivalSetup,&g.setup},{GameOver,&g.results},{ScareGuide,&g.scareGuide}};
    static_assert(std::size(pages)==PageCount);
    for(auto [page,screen]:pages)require(g.screens[page]==screen,"A page opens the wrong screen");
}
void fullscreenKey(Game& g){
    for(Page p:{Play,Pause,Map,Cast,Bindings,Graphics,Title,Guide,SurvivalSetup,GameOver,ScareGuide,Console}){
        g.page=p;
        const bool before=g.fullscreen;
        key(g,68);
        require(g.fullscreen!=before&&g.page==p,"F11 ignored on a page");
    }
    g.fullscreen=false;g.front=false;
}
void refusedGrowth(Game& g){
    const int ghost=classMember(GhostClass,0);
    begin(g,ghost);
    auto& m=g.m;
    m.teleport({.15f,0,m.radius});
    g.useTrait();ticks(g,10);
    const int left=g.traitLeft,recovery=g.traitCooldown;
    const V place=m.pose.center;
    require(m.phasing&&left>0,"Phase walk did not start");
    for(int hero:{ghost,0}){
        g.change(Cast);
        require(!g.equip(hero,200,125),"Grew into the slab");
        require(g.page==Cast&&m.phasing&&g.fauna.guarded&&g.traitLeft==left&&g.traitCooldown==recovery&&
              g.prefs.model==ghost&&g.prefs.size==100&&!len(m.pose.center-place),
              "Refused size cancelled Phase walk");
        g.change(Play);
    }
    // An accepted change still ends the trait, as before.
    g.change(Cast);
    require(g.equip(ghost,50,75)&&!m.phasing&&!g.traitLeft&&g.traitCooldown==recovery,"Accepted size kept Phase walk");
    // Inside the slab, judge the open spot the player returns to.
    begin(g,ghost);
    g.useTrait();ticks(g,2);
    const V open=m.pose.center;
    m.pose.center={.15f,0,roof+.01f};
    g.change(Cast);
    require(g.equip(ghost,200,125)&&!m.phasing&&len(m.pose.center-open)<.012f,"Return spot was not used");
    require(g.equip(ghost,100,100),"Could not restore the default body");
}
// Space is both Jump and confirm, so a press meant for the fight must not
// skip the results card.
void resultsCard(Game& g){
    auto defeat=[&]{
        begin(g);g.fauna.health=0;ticks(g,1);
        require(g.page==GameOver&&!g.results.ready(),"Results card opened ready to confirm");
    };
    defeat();
    for(int scan:{44,40}){key(g,scan);require(g.page==GameOver,"Stray key skipped the results card");}
    for(float x:{-140.f,140.f}){g.click(nullptr,x,130);require(g.page==GameOver,"Stray click skipped the results card");}
    g.results.age=ResultsScreen::guard;
    key(g,44);require(g.page==Play&&g.run.ticks==0,"Space no longer retries");
    defeat();g.results.age=ResultsScreen::guard;
    g.click(nullptr,140,130);require(g.page==Title,"Main menu button no longer works");
    defeat();key(g,41);require(g.page==Title,"Esc must leave at once");
    g.front=false;
}
// The left button always fires. A bound key works beside it, not against it.
void sharedPrimary(Game& g){
    auto bound=[&](bool down){
        Event e{};e.type=down?0x300:0x301;e.key.scan=g.prefs.keys[Primary];g.input(nullptr,e);
    };
    auto& s=g.run.skills;
    for(bool keyFirst:{true,false}){
        auto first=[&](bool down){keyFirst?bound(down):button(g,1,down);};
        auto second=[&](bool down){keyFirst?button(g,1,down):bound(down);};
        begin(g);first(true);ticks(g,5);
        second(true);second(false);
        require(g.charging&&!s.primary,"Tapping one trigger fired the other's charge");
        ticks(g,5);require(g.windTicks==10,"Charge restarted");
        second(true);first(false);require(g.charging,"Handing over the charge fired it");
        second(false);require(!g.charging&&s.primary==primaryTicks,"Last release did not fire");
        // The same holds for a press waiting out the recovery.
        first(true);second(true);second(false);
        ticks(g,primaryTicks+1);require(g.charging,"Held press was dropped with the other trigger");
        first(false);
    }
    begin(g);bound(true);g.change(Pause);g.change(Play);
    button(g,1,true);ticks(g,2);button(g,1,false);
    require(!g.charging&&s.primary>0,"A trigger held across a menu blocked the next shot");
}
void blastUnits(Game& g){
    g.beginRun(false,1,311);
    for(auto [command,radius]:{std::pair<const char*,float>{"hrblast 180",.18f},{"  HRBlast 180",.18f},
                               {"blast 0.18",.18f},{" blast 0.18",.18f}}){
        g.d.repair();
        g.m.camera.eye={.15f,0,.1f};g.m.camera.forward={0,0,-1};
        g.command(command);
        require(std::abs(g.d.impactRadius-radius)<.0001f,"Console blast used the wrong unit");
    }
    g.d.repair();
}
void preferenceWrites(Game& g){
    namespace fs=std::filesystem;
    std::string folder=(fs::temp_directory_path()/"houserunner-controls-XXXXXX").string();
    require(mkdtemp(folder.data())!=nullptr,"Could not create a test folder");
    require(setenv("XDG_CONFIG_HOME",folder.c_str(),1)==0,"Could not redirect the profile");
    const fs::path file=fs::path(folder)/"houserunner"/"demo3.conf";
    auto stored=[&]{Settings s;return s.load()?s.music:-1;};
    begin(g);g.persist=true;
    g.change(Bindings);g.row=-3;g.prefs.music=50;
    for(int i=0;i<20;i++){key(g,79);g.settleSettings(.05f);}
    require(g.prefs.music==70&&!fs::exists(file),"Each slider step wrote the profile");
    g.settleSettings(Game::saveQuiet);
    require(!g.unsaved&&stored()==70,"Settled slider was not saved");
    // Nothing touches the disk during play until a menu opens.
    g.change(Play);g.prefs.music=31;g.saveSettings();
    for(int i=0;i<100;i++)g.settleSettings(.05f);
    require(g.unsaved&&stored()==70,"Preferences were written during play");
    g.change(Pause);g.settleSettings(Game::saveQuiet);
    require(stored()==31,"Menu did not save the pending preference");
    // A new record cannot be recreated, so it never waits.
    begin(g);g.run.ticks=95*tickRate;g.fauna.health=0;ticks(g,1);
    Settings s;
    require(g.page==GameOver&&g.newRecord&&!g.unsaved&&s.load()&&s.records[1]==95,"Record was not saved at once");
    g.persist=false;g.saveSettings();
    require(!g.unsaved,"Captures and benchmarks must not write a profile");
    fs::remove_all(folder);
}
void menuPace(){
    for(double hz:{60.,75.,120.,144.,165.,240.})
        require(menuDelay(true,1/hz)==0,"Menu sleeps on top of vsync");
    require(menuDelay(true,.0002)==3,"Menu spins if the driver never waits");
    require(menuDelay(false,.002)==14&&menuDelay(false,.02)==0,"Wrong menu limit without vsync");
}
}
int main()try{
    menuPace();
    Renderer r;r.room=arena();
    auto state=std::make_unique<Game>(r);
    auto& g=*state;
    screenOrder(g);heldPrimary(g);bufferedSecondary(g);fullscreenKey(g);refusedGrowth(g);
    resultsCard(g);sharedPrimary(g);blastUnits(g);preferenceWrites(g);
    puts("PASS: held and buffered attacks, F11 on 12 pages, refused growth during Phase walk, results card, shared primary, blast units, grouped saves and menu pacing");
}catch(const std::exception& e){
    fprintf(stderr,"FAIL: %s\n",e.what());return 1;
}
