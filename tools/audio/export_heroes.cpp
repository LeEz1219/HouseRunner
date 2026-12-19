// Render all preview actions or a compact comparison reel using the actual
// game mixer. The master score is intentionally left at its startup silence.
#include "../../src/audio.hpp"
#include "../../src/roster.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cmath>

namespace fs=std::filesystem;
namespace {
constexpr int hz=48000;
using Stereo=std::vector<float>;
constexpr const char* names[]={"charged","secondary","ultimate","jump","double-jump","grip",
                               "flight","hover","charge","steps","tap","trait"};
static_assert(std::size(names)==HeroAudio::Trait+1);
void save(const fs::path& file,const Stereo& data){
    std::ofstream out(file,std::ios::binary);
    auto put=[&](uint32_t n,int bytes){for(int i=0;i<bytes;++i)out.put(char((n>>(8*i))&255));};
    const auto bytes=uint32_t(2*data.size());
    out.write("RIFF",4);put(bytes+36,4);out.write("WAVEfmt ",8);put(16,4);
    put(1,2);put(2,2);put(hz,4);put(hz*4,4);put(4,2);put(16,2);
    out.write("data",4);put(bytes,4);
    for(float x:data)put(uint16_t(int(std::lround(std::clamp(x,-1.f,1.f)*32767))),2);
    out.close();
    if(!out)throw std::runtime_error("Could not write "+file.string());
}
Stereo preview(Audio& a,int hero,int action){
    a.previewHero(hero,action);
    Stereo pcm(4*hz);
    for(int i=0;i<2*hz;i+=512)a.render(pcm.data()+2*i,std::min(512,2*hz-i));
    return pcm;
}
}
int main(int argc,char** argv){
    if(argc!=2&&argc!=3){std::cerr<<"Usage: export_heroes reel.wav [clip-directory]\n";return 2;}
    Audio mixer{};
    mixer.update(0,true,0,0,true);
    Stereo reel;
    // Eight seconds per hero in roster order. Apply edge fades only to the reel.
    for(int id=0;id<int(std::size(roster));++id){
        std::cout<<id*8<<"s  "<<roster[id].name<<"\n";
        if(argc==3){
            fs::path folder=fs::path(argv[2])/roster[id].name;
            fs::create_directories(folder);
            for(int i=0;i<int(std::size(names));++i)
                save(folder/(std::string(names[i])+".wav"),preview(mixer,id,i));
        }
        for(int act:{HeroAudio::Primary,HeroAudio::Secondary,HeroAudio::Ultimate,HeroAudio::Trait,HeroAudio::Flight}){
            Stereo clip=preview(mixer,id,act);
            const int width=act==HeroAudio::Primary?hz*2:hz*3/2;
            for(int i=0;i<width;i++){
                float ramp=std::min({1.f,i/96.f,(width-1-i)/2400.f});
                for(int ch=0;ch<2;ch++)reel.push_back(clip[2*i+ch]*ramp);
            }
        }
    }
    save(argv[1],reel);
}
