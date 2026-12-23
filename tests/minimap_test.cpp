// Link against the same game objects as lighting_test, excluding main.o.
// Run from the directory containing assets and shaders.
#include "../src/game.hpp"
#include "../src/skill_icons.hpp"
#include <set>
#include <cstdlib>
#include <memory>
#include <utility>

namespace {
struct Offscreen {
    Window* window=nullptr;
    void* context=nullptr;
    void open(){
        setenv("SDL_VIDEODRIVER","offscreen",1);
        if(SDL_Init(32)!=0)throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
        SDL_GL_SetAttribute(5,1);SDL_GL_SetAttribute(6,24);
        window=SDL_CreateWindow("Minimap test",0,0,1664,768,2|8);
        if(!window)throw std::runtime_error(SDL_GetError());
        context=SDL_GL_CreateContext(window);
        if(!context)throw std::runtime_error(SDL_GetError());
    }
    ~Offscreen(){
        if(context)SDL_GL_DeleteContext(context);
        if(window)SDL_DestroyWindow(window);
        SDL_Quit();
    }
};

std::string skillName(int hero,int slot){
    const auto& h=roster[hero];
    const char* name=slot==0?h.primary:slot==1?h.secondary:slot==2?h.ultimate:heroClasses[h.classId].trait;
    return std::string(h.name)+" / "+name;
}

void checkIcons(UI& ui,float scale,float radius){
    // Compare coordinates alone. A different swatch must not qualify as a
    // different design. Each class must use one shared trait silhouette.
    ui.logicalScale=scale;
    std::set<uint64_t> paths;
    uint64_t traits[classCount]{};
    for(int hero=0;hero<heroCount;++hero)for(int slot=0;slot<4;++slot){
        if(roster[hero].classId<0||roster[hero].classId>=classCount)
            throw std::runtime_error(std::string("Unknown class for ")+roster[hero].name);
        ui.v.clear();skillIcon(ui,hero,slot,0,0,radius,0xffffffff,0xff55ccff);
        uint64_t hash=0;
        float extent=0;
        for(const auto& p:ui.v){
            if(!std::isfinite(p.x+p.y))throw std::runtime_error("Invalid point in "+skillName(hero,slot));
            extent=std::max(extent,std::hypot(p.x,p.y));
            hash=hash*131+std::lround(100*(p.x+30));
            hash=hash*131+std::lround(100*(p.y+30));
        }
        if(!hash||extent<radius*.55f||extent>radius*1.2f)
            throw std::runtime_error("Empty or mis-sized icon for "+skillName(hero,slot));
        if(slot==3){
            auto& shared=traits[roster[hero].classId];
            if(shared&&shared!=hash)throw std::runtime_error("Wrong class icon for "+skillName(hero,slot));
            if(shared)continue;
            shared=hash;
        }
        if(!paths.insert(hash).second)throw std::runtime_error("Duplicate icon for "+skillName(hero,slot));
    }
    if(paths.size()!=heroCount*3+classCount)throw std::runtime_error("Missing class or hero artwork");
}

void checkLiveKit(const UI& ui,int hero){
    // Locate each uncolored silhouette inside the submitted HUD batch.
    // Match relative coordinates so moving the dials doesn't break the test.
    UI shape;
    shape.logicalScale=ui.logicalScale;
    for(int slot=0;slot<4;++slot){
        shape.v.clear();
        skillIcon(shape,hero,slot,0,0,slot<2?21:24,0xffffffff,0xff55ccff);
        if(shape.v.empty())throw std::runtime_error("Empty HUD icon for "+skillName(hero,slot));
        bool found=false;
        for(size_t i=0;i+shape.v.size()<=ui.v.size()&&!found;i+=6){
            float dx=ui.v[i].x-shape.v.front().x,dy=ui.v[i].y-shape.v.front().y;
            found=true;
            for(size_t j=0;j<shape.v.size();j++){
                const auto& v=ui.v[i+j];
                if(std::abs(v.x-shape.v[j].x-dx)>.001f||std::abs(v.y-shape.v[j].y-dy)>.001f||
                   ((shape.v[j].c>>24)&&!(v.c>>24))||
                   v.x<0||v.x>ui.w||v.y<0||v.y>ui.h){found=false;break;}
            }
        }
        if(!found)throw std::runtime_error("Missing or clipped HUD icon for "+skillName(hero,slot));
    }
}

void checkFrame(UI& ui,Game& g,int width,int height,bool visible){
    glViewport(0,0,width,height);
    ui.draw(g,width,height);
    checkGl("Minimap frame");
    auto require=[&](bool ok,const char* problem){
        if(!ok)throw std::runtime_error(std::string(problem)+" at "+std::to_string(width)+"x"+
                         std::to_string(height)+", travel "+std::to_string(g.m.location+1));
    };
    // Negative texture U selects plan.rgba in ui.frag. Inspect the actual
    // submitted geometry without calling any map implementation functions.
    int count=0;
    float left=ui.w,top=ui.h,right=0,bottom=0;
    for(const auto& v:ui.v)if(v.u<0){
        left=std::min(left,v.x);right=std::max(right,v.x);
        top=std::min(top,v.y);bottom=std::max(bottom,v.y);
        ++count;
    }
    require(count==(visible?6:0),"Unexpected floor plan visibility");
    if(!visible)return;
    require(left>=0&&right<ui.w*.25f&&top>ui.h*.6f&&bottom<ui.h-51,
            "Minimap outside lower-left HUD region");
    require(std::abs((right-left)*9-(bottom-top)*16)<.01f,"Distorted floor plan");
    const float scale=(right-left)/8.5f;
    const V position=g.m.pose.center,view=g.m.camera.forward;
    const V pivot{(left+right)*.5f+scale*(position.x-2.335f),
                  (top+bottom)*.5f-scale*(position.y-.61f)};
    const V tip=pivot+unit({view.x,-view.y,0})*9.f;
    require(std::any_of(ui.v.begin(),ui.v.end(),[&](const auto& v){
        return v.c==ui.accent&&std::hypot(v.x-tip.x,v.y-tip.y)<.001f;
    }),"Player position or camera heading incorrect");
    // The two endpoints of the horizontal metre bar must agree with the
    // world-to-plan scale, independently of physical pixel density.
    bool oneMetre=false;
    for(size_t i=0;i+1<ui.v.size();i+=6){
        auto a=ui.v[i],b=ui.v[i+1];
        if(a.y>bottom&&a.y<bottom+22&&a.x>=left&&b.x<=right&&
           a.y==b.y&&std::abs(b.x-a.x-scale)<.001f)oneMetre=true;
    }
    require(oneMetre,"Missing or incorrect scale bar");
}
}

int main()try{
    Offscreen display;display.open();
    Renderer renderer;renderer.init();
    auto state=std::make_unique<Game>(renderer);
    Game& g=*state;
    UI ui;ui.init();
    int frames=0,combat=0;
    // Character tab, ability card, reference drawing grid and combat dials.
    for(float scale:{.5f,1.f,2.f})for(float radius:{10.8f,15.f,20.f,21.f,24.f})
        checkIcons(ui,scale,radius);
    std::printf("PASS %d unique attacks and %d shared class icons at five radii and three scales\n",
                3*heroCount,classCount);
    for(auto [w,h]:{std::pair<int,int>{1280,720},{1024,768},{1664,704},{640,360},{320,180}}){
        auto draw=[&](bool visible){checkFrame(ui,g,w,h,visible);++frames;};
        for(int i=0;i<9;++i){
            g.m.travel(i);g.mode=i%3;
            draw(true);
            g.m.look(1.570796f,1.3f);g.m.aim(.01f);draw(true);
            g.m.pose.center+=V{.02f,-.08f,.3f};draw(true);
        }
        g.hud=false;draw(false);g.hud=true;
        g.run.survival=true;draw(false);g.run.survival=false;
        g.page=Pause;draw(false);g.page=Play;
    }
    std::printf("PASS %d minimap frames, five sizes, nine spawns, motion, heading, scale, NVG, hidden HUD, Survival and pause\n",frames);
    // Focus, low health, refill and recovery use the same paths as the
    // live game. Keep this separate from the minimap visibility assertions.
    g.beginRun(true,2,311);
    g.m.flying=true;g.m.hovering=true;
    g.fauna.health=24;g.fauna.stun=1;g.fauna.flash=.25f;
    g.fauna.focus=19;
    g.fauna.actors[19].state=Critter::Attack;
    g.fauna.actors[19].age=.125f;
    g.run.skills={8,62,1320,2345,true};
    g.danger=2;
    for(auto [w,h]:{std::pair<int,int>{640,360},{1024,768},{1664,704}}){
        for(int hero=0;hero<heroCount;hero++){
            g.beast.model=g.prefs.model=hero;g.mode=hero%3;g.stats=hero%2;
            g.beast.update(g.m.pose,.016f);
            const auto& trait=heroClasses[roster[hero].classId];
            g.traitTotal=trait.cooldown*tickRate;
            g.traitCooldown=w==640?0:g.traitTotal/2;
            g.traitLeft=w==1664?trait.duration*tickRate/2:0;
            checkFrame(ui,g,w,h,false);
            if(ui.v.empty())throw std::runtime_error("Empty HUD");
            for(auto p:ui.v)if(!std::isfinite(p.x+p.y+p.u+p.v))
                throw std::runtime_error("Invalid HUD geometry");
            checkLiveKit(ui,hero);
            ++combat;
        }
    }
    std::printf("PASS %d combat frames with all four skill icons, ready, cooling and active traits, NVG, warnings and refill\n",combat);
    return 0;
}catch(const std::exception& error){
    std::fprintf(stderr,"FAIL %s\n",error.what());
    return 1;
}
