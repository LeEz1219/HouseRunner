// Offscreen proofing pass. No game loop, decision making or sound device.
// Build from the game root as described in tools/horror/README.md.
#include "horror_render.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

namespace {
struct Offscreen {
    Window* win{};
    void* context{};
    void open(int w,int h){
        setenv("SDL_VIDEODRIVER","offscreen",1);
        if(SDL_Init(32)!=0)throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
        SDL_GL_SetAttribute(5,1);SDL_GL_SetAttribute(6,24);
        win=SDL_CreateWindow("HouseRunner creature proof",0x2fff0000,0x2fff0000,w,h,10);
        if(!win || !(context=SDL_GL_CreateContext(win)))throw std::runtime_error(SDL_GetError());
    }
    ~Offscreen(){
        if(context)SDL_GL_DeleteContext(context);
        if(win)SDL_DestroyWindow(win);
        SDL_Quit();
    }
};
}

int main(int argc,char**argv){
    try {
        const int width=768,height=432;
        Offscreen platform;
        platform.open(width,height);
        HorrorRender cast;
        cast.init();
        std::set<uint64_t> hashes;
        std::vector<B> pixels(width*height*4);
        if(argc==2)std::filesystem::create_directories(argv[1]);
        for(int i=0;i<30;i++){
            for(float t:{.12f,.31f,.65f}){
                glClearColor(.035f,.048f,.083f,1);glClear(0x4100);
                cast.draw(i,t,width,height);
                glReadPixels(0,0,width,height,GL::RGBA,GL::UByte,pixels.data());
                checkGl("Jump scare proof");
                uint64_t hash=14695981039346656037ULL;
                int bright=0;
                for(size_t p=0;p<pixels.size();p+=4){
                    if(std::max({pixels[p],pixels[p+1],pixels[p+2]})>88)++bright;
                    for(int c=0;c<3;++c)hash=(hash^pixels[p+c])*1099511628211ULL;
                }
                if(bright<128||!hashes.insert(hash).second)
                    throw std::runtime_error(std::string("Empty or repeated frame for ")+scareNames[i]);
                if(argc!=2||t!=.31f)continue;
                const auto file=std::filesystem::path(argv[1])/(std::to_string(i)+".ppm");
                std::ofstream out(file,std::ios::binary);
                out<<"P6\n"<<width<<" "<<height<<"\n255\n";
                for(int y=height-1;y>=0;y--)
                    for(int x=0;x<width;++x)
                        out.write(reinterpret_cast<char*>(&pixels[(y*width+x)*4]),3);
                out.close();
                if(!out)throw std::runtime_error("Cannot write "+file.string());
            }
        }
        std::cout<<"PASS: "<<hashes.size()<<" distinct frames across all 30 jump scare creatures.\n";
        return 0;
    } catch(const std::exception& e){
        std::cerr<<e.what()<<"\n";
        return 1;
    }
}
