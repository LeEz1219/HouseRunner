// Run from the game root. No SDL audio hardware is needed.
// g++ -O2 -std=c++17 -Isrc tests/fauna_audio_test.cpp -o Build/work/fauna_audio_test
#include "FaunaAudio.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <set>
#include <string>

static void check(bool condition,const char* message) {
    if(condition) return;
    std::fprintf(stderr,"Fauna audio test failed: %s\n",message);
    std::exit(EXIT_FAILURE);
}

constexpr int Frames=512;
using Block=std::array<float,2*Frames>;
static double energy(const Block& b,int channel) {
    double e=0;
    for(int i=channel;i<2*Frames;i+=2) {
        check(std::isfinite(b[i]),"non-finite sample");
        e+=double(b[i])*b[i];
    }
    return e;
}

int main(int argc,char** argv) {
    const std::string dir=argc>1?argv[1]:"assets/fauna/wav";
    FaunaAudio bank;
    Block block{};
    check(!bank.open(dir+"/missing"),"accepted a nonexistent bank");
    bank.play(0,0,0,0);
    bank.render(block.data(),Frames,false);
    check(energy(block,0)==0 && energy(block,1)==0,"missing asset was audible");
    check(bank.open(dir),"missing or malformed WAV");
    std::set<std::uint64_t> hashes;
    for(int s=0;s<40;++s) for(int e=0;e<4;++e) {
        bank.play(s,e,0.f,-1.f);
        double total=0;
        std::uint64_t hash=14695981039346656037ull;
        for(int k=0;k<85;++k) {
            bank.render(block.data(),Frames,false);
            total+=energy(block,0);
            check(!energy(block,1),"hard left leaked right");
            for(int i=0;i<2*Frames;i+=2) {
                check(std::abs(block[i])<1.f,"single cue clipped");
                hash=(hash^std::uint32_t(std::int32_t(32768*block[i])))*1099511628211ull;
            }
        }
        check(total>.03 && energy(block,0)==0,"missing sound or trailing voice");
        hashes.insert(hash);
    }
    check(hashes.size()==160,"duplicate render");
    bank.play(-1,0,0,0); bank.play(40,3,0,0); bank.play(1,4,0,0);
    bank.play(1,-1,0,0); bank.play(2,1,1.5f,0); bank.play(3,2,NAN,0);
    bank.play(7,1,0,NAN); bank.play(5,2,0,0,NAN);
    bank.render(block.data(),Frames,false);
    check(!energy(block,0) && !energy(block,1),"invalid input accepted");
    bank.play(12,0,.025f,1);
    for(int i=0;i<10;++i) bank.render(block.data(),Frames,false);
    check(!energy(block,0) && energy(block,1)>.001,"right pan");
    bank.track(12,.025f,-1);
    for(int i=0;i<10;++i) bank.render(block.data(),Frames,false);
    check(energy(block,0)>.001 && energy(block,1)<1.e-8,"moving source pan");
    bank.track(12,1.7f,0);
    for(int i=0;i<10;++i) bank.render(block.data(),Frames,false);
    check(energy(block,0)+energy(block,1)<1.e-8,"out-of-range tracking");
    for(int n=0;n<1600;++n) bank.play(n%40,n%4,.05f,.3f);
    bank.render(block.data(),Frames,false);
    check(energy(block,0)>0 && energy(block,1)>0,"queue overflow lost all audio");
    bank.play(0,1,.01f,0);
    bank.render(block.data(),Frames,true);
    check(!energy(block,0) && !energy(block,1),"pause was audible");
    bank.render(block.data(),Frames,false);
    check(!energy(block,0) && !energy(block,1),"stale voice after pause");
    std::puts("Fauna audio OK: 160 renders, stereo tracking, attenuation, pause, overflow and invalid input");
}
