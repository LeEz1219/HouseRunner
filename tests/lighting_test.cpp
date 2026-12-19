// Run in Bash from the directory containing the game's Makefile.
// g++ -std=c++17 -O2 -pthread tests/lighting_test.cpp src/{render,fauna_render,motion,beast,mechs,arcane,wilds,flight,damage,fauna}.cpp -l:libGL.so.1 -l:libSDL2-2.0.so.0 -o /tmp/hr-lighting-test
// /tmp/hr-lighting-test
// /tmp/hr-lighting-test --fauna
//
// Requires the same SDL2, desktop OpenGL and game assets as HouseRunner.
// For a CPU-only machine, set LIBGL_ALWAYS_SOFTWARE=1 with Mesa installed.
#include "../src/render.hpp"
#include <cstdlib>
#include <string>

namespace {
constexpr int width=640, height=360;
void ensure(bool condition,const std::string& reason){
    if(!condition)throw std::runtime_error(reason);
}

struct Context {
    Window* win=nullptr;
    void* gl=nullptr;
    void open(){
        setenv("SDL_VIDEODRIVER","offscreen",1);
        if(SDL_Init(32)!=0)throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
        SDL_GL_SetAttribute(5,1);SDL_GL_SetAttribute(6,24);
        win=SDL_CreateWindow("Lighting test",0,0,width,height,2|8);
        if(!win)throw std::runtime_error(SDL_GetError());
        gl=SDL_GL_CreateContext(win);
        if(!gl)throw std::runtime_error(SDL_GetError());
        std::printf("%s | OpenGL %s\n",glGetString(0x1f01),glGetString(0x1f02));
    }
    ~Context(){
        if(gl)SDL_GL_DeleteContext(gl);
        if(win)SDL_DestroyWindow(win);
        SDL_Quit();
    }
};

struct Sample {
    std::vector<B> rgba;
    double r=0,g=0,b=0;
    Sample():rgba(width*height*4){
        glReadPixels(0,0,width,height,GL::RGBA,GL::UByte,rgba.data());
        checkGl("Lighting readback");
        for(size_t p=0;p<rgba.size();p+=4){
            r+=rgba[p];g+=rgba[p+1];b+=rgba[p+2];
        }
        r/=width*height;g/=width*height;b/=width*height;
    }
    double luma()const{return .2126*r+.7152*g+.0722*b;}
    // Allow minor dithering differences between equivalent draws.
    bool matches(const Sample& other)const{
        double difference=0;
        for(size_t i=0;i<rgba.size();i++)difference+=std::abs(int(rgba[i])-int(other.rgba[i]));
        return difference/rgba.size()<.1;
    }
};

void lighting(Renderer& renderer,Motion& motion,Damage& damage){
    Beast hero;
    for(int tier:{0,1,2})for(int room:{1,4,8}){
        renderer.quality=tier;
        motion.travel(room);motion.step(1.f/120,0,0,false,false);motion.aim(.01f);
        hero.update(motion.pose,1.f/60);
        auto frame=[&](int mode,float dusk,bool green=false){
            renderer.daylightBlend=dusk;renderer.greenNVG=green;
            renderer.seq=0; // Compare the same camera, without temporal history.
            renderer.render(motion.camera,hero,damage,true,mode,0,width,height);
            return Sample{};
        };
        Sample bright=frame(0,-1),theater=frame(1,-1);
        Sample dawn=frame(0,0),morning=frame(0,.25f),noon=frame(0,.5f);
        Sample late=frame(0,.75f),afternoon=frame(1,1);
        std::printf("Quality %d | Travel %d | Luma %.1f %.1f %.1f %.1f %.1f\n",
                    tier,room+1,dawn.luma(),morning.luma(),noon.luma(),late.luma(),afternoon.luma());
        ensure(dawn.matches(bright)&&afternoon.matches(theater),"Manual and automatic endpoints differ");
        ensure(dawn.luma()>morning.luma()&&morning.luma()>noon.luma()&&
               noon.luma()>late.luma()&&late.luma()>afternoon.luma(),"Day did not dim continuously");
        // These two views face warm practical lights. A dark corner can have
        // a cooler color cast, so avoid making assumptions about the pantry.
        if(room!=8)ensure(theater.r*bright.b>1.2*theater.b*bright.r,"Warm light shift missing");
        Sample white=frame(2,0),green=frame(2,1,true);
        ensure(white.matches(frame(2,1)),"Daylight leaked into night vision");
        ensure(white.b>=white.g&&white.r>.74*white.b&&white.g>25,"Incorrect white phosphor");
        ensure(green.g>1.5*green.b&&green.g>1.8*green.r,"Incorrect green phosphor");
    }
    std::puts("PASS 90 lighting frames across three graphics presets and three viewpoints");
}

void fieldGuide(Renderer& renderer,Motion& motion,Damage& damage){
    renderer.initFauna();
    for(int species=0;species<speciesCount;species++)for(int clip=0;clip<6;clip++){
        renderer.specimen(species,clip,.407f,.95f,width,height);
        auto& target=renderer.gallery;
        target.use();
        std::vector<float> depth(target.w*target.h);
        glReadPixels(0,0,target.w,target.h,GL::Depth,GL::Float,depth.data());
        checkGl("Field guide readback");
        glBindFramebuffer(GL::Frame,0);
        int occupied=0;
        std::string label=std::string(wildlife[species].name)+" clip "+std::to_string(clip+1);
        for(int y=0;y<target.h;y++)for(int x=0;x<target.w;x++){
            if(depth[y*target.w+x]>=.999f)continue;
            if(!x||!y||x==target.w-1||y==target.h-1)
                throw std::runtime_error(label+" touches a frame edge");
            ++occupied;
        }
        ensure(occupied>target.w*target.h/500,label+" is missing or too small");
    }
    // Also exercise the actual room shaders, LOD, surface contacts and
    // airborne culling with the entire population submitted together.
    Beast hero;
    for(int place=0;place<9;place++){
        motion.travel(place);motion.aim(.01f);hero.update(motion.pose,1.f/60);
        renderer.fauna.clear();
        for(int i=0;i<speciesCount;i++){
            const auto& s=wildlife[i];
            renderer.fauna.push_back({i,place%6,.25f,s.length,.4f,s.home});
        }
        renderer.quality=place%3;
        renderer.daylightBlend=-1;
        renderer.seq=0;
        renderer.render(motion.camera,hero,damage,true,place%3,0,width,height);
        checkGl("Live fauna");
    }
    std::printf("PASS %d framed guide clips and nine apartment views with %d species\n",
                speciesCount*6,speciesCount);
}
}

int main(int argc,char** argv)try{
    ensure(argc==1||(argc==2&&std::string(argv[1])=="--fauna"),"Usage: lighting_test [--fauna]");
    Context context;context.open();
    Renderer renderer;renderer.init();
    Motion motion(renderer.room);Damage damage(renderer.room);
    lighting(renderer,motion,damage);
    if(argc==2)fieldGuide(renderer,motion,damage);
    return 0;
}catch(const std::exception& e){
    std::fprintf(stderr,"FAIL %s\n",e.what());
    return 1;
}
