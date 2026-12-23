// Link like lighting_test.cpp and run from the game directory.
// To check the compatibility path on Mesa, run the test again with
// MESA_GL_VERSION_OVERRIDE=3.3 MESA_EXTENSION_OVERRIDE=-GL_ARB_clip_control.
#include "../src/render.hpp"
#include <cstdlib>

namespace {
constexpr int w=640,h=360;
struct Context {
    Window* window=nullptr;
    void* gl=nullptr;
    void open(){
        setenv("SDL_VIDEODRIVER","offscreen",1);
        if(SDL_Init(32)!=0)throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
        SDL_GL_SetAttribute(5,1);SDL_GL_SetAttribute(6,24);
        window=SDL_CreateWindow("Prints",0,0,w,h,2|8);
        if(!window)throw std::runtime_error(SDL_GetError());
        gl=SDL_GL_CreateContext(window);
        if(!gl)throw std::runtime_error(SDL_GetError());
        std::printf("%s | OpenGL %s\n",glGetString(0x1f01),glGetString(0x1f02));
    }
    ~Context(){
        if(gl)SDL_GL_DeleteContext(gl);
        if(window)SDL_DestroyWindow(window);
        SDL_Quit();
    }
};
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}

// The three prints above the sofa are 0.45 mm in front of their mats.
// Move the camera along its optical axis to cross depth quantization
// boundaries with less than a pixel of lateral travel on the artwork.
Camera west(float distance){
    return {{-1.323f+distance,-.68f,1.6f},{0,1,0},{0,0,1},{-1,0,0},false};
}
struct Sample {
    std::array<B,3*16*30*3> rgb{};
    float depth=0;
    Sample(Renderer& r,const Damage& damage,float distance){
        auto c=west(distance);
        Beast hero;
        hero.root=c.eye+c.forward*.04f;
        r.render(c,hero,damage,true,0,0,w,h);
        // Sample only the interiors of the three images, excluding frames.
        std::array<B,80*30*4> strip{};
        glReadPixels(w/2-40,h/2-15,80,30,GL::RGBA,GL::UByte,strip.data());
        size_t n=0;
        for(int y=0;y<30;y++)for(int x=0;x<80;x++)if(x%32<16)
            for(int k=0;k<3;k++)rgb[n++]=strip[(y*80+x)*4+k];
        r.main.use();
        float z=0;
        glReadPixels(w/2,h/2,1,1,GL::Depth,GL::Float,&z);
        glBindFramebuffer(GL::Frame,0);
        depth=r.proj.w/(z-r.proj.xyz.z);
        checkGl("Print readback");
    }
    double difference(const Sample& other)const{
        double sum=0;
        for(size_t i=0;i<rgb.size();++i)sum+=std::abs(int(rgb[i])-int(other.rgb[i]));
        return sum/rgb.size();
    }
};
void sweep(Renderer& r,Damage& damage,bool moving){
    const int count=moving?16:8;
    auto distance=[&](int i){return 3.175f+(moving?i:5)*.00135f;};
    r.seq=0;
    Sample previous(r,damage,distance(0));
    double sum=0,peak=0;
    float worst=std::abs(previous.depth-distance(0));
    for(int frame=1;frame<count;frame++){
        Sample current(r,damage,distance(frame));
        double error=current.difference(previous);
        sum+=error;peak=std::max(peak,error);
        worst=std::max(worst,std::abs(current.depth-distance(frame)));
        previous=current;
    }
    double mean=sum/(count-1);
    std::printf("Tier %d %s | adjacent RGB delta %.3f/255, peak %.3f, depth error %.2f um\n",
                r.quality,moving?"moving":"still",mean,peak,1e6*worst);
    // Allow TAA jitter and texture variation but reject a backing flash.
    require(mean<6&&peak<12,"Unstable print color");
    require(worst<.00004f,"Print face lost to the backing");
}
void destruction(Renderer& r,Damage& damage,Motion& m){
    constexpr float distance=3.175f;
    auto camera=west(distance);
    auto hit=[&](){return m.ray(camera.eye,camera.forward,4.f);};
    Hit print=hit();
    require(print.piece>=0&&std::abs(print.distance-distance)<.00004f,"Missing picture collider");
    r.seq=0;
    Sample before(r,damage,distance);
    damage.muzzle=camera.eye;
    damage.fire(print,.1f,false);
    for(int i=0;i<1500;i++)damage.step(1.f/120);
    Sample broken(r,damage,distance);
    require(r.room.pieces[print.piece].gone&&hit().distance>distance+.01f,
            "Picture collider survived destruction");
    require(broken.depth>distance+.01f&&broken.difference(before)>5,
            "Picture still rendered after destruction");
    damage.repair();
    Sample repaired(r,damage,distance);
    require(hit().piece==print.piece&&repaired.difference(before)<1,
            "Picture did not return after repair");
}
}

int main()try{
    Context context;context.open();
    Renderer r;r.init();
    Motion motion(r.room);
    Damage damage(r.room);damage.motion=&motion;
    for(int tier:{0,1,2}){
        r.quality=tier;
        sweep(r,damage,false);
        sweep(r,damage,true);
        destruction(r,damage,motion);
    }
    std::puts("PASS wall prints, stationary and moving cameras, destruction and repair on all three presets");
    return 0;
}catch(const std::exception& e){
    std::fprintf(stderr,"FAIL %s\n",e.what());
    return 1;
}
