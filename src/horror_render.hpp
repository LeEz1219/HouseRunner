#pragma once
#include "render.hpp"

// Asset IDs shared by the Blender library, sound bank and scare scheduler.
inline constexpr const char* scareNames[30]={
 "Shroud Widow","Bell Wraith","Hollow Bride","Frost Mourner","Moth Oracle",
 "Candle Saint","The Drowned","Ash Child","Mirror Twins","Whisper Choir",
 "Jawless Porter","Rot Gardener","Sewer Diver","Spore Host","Stitch Nurse",
 "Rust Butcher","Black Marrow","Lantern Eater","Wire Grinner","Bone Miller",
 "Choir of Eyes","Antler Shade","Veil Spider","Wick Centipede","Maw Flower",
 "Clockwork Raven","The Mimic","Rift Squid","Glass Serpent","Eclipse King"
};

struct HorrorRender {
    // Purely visual. This object has no handle to gameplay or collision state.
    void init();
    void draw(int id,float phase,int width,int height);
private:
    struct Mesh { U array=0,frames=0; int parts=0,count=0; V hue{}; };
    std::array<Mesh,30> cast{};
    Program model,composite;
    U empty=0;
    Target stage;
};
