#pragma once
#include "common.hpp"

// Species-specific reach between adjoining walkable surfaces, in metres.
// Tall climbs require an uninterrupted wall. A short hop can clear a lip.
inline constexpr bool wallCrawler(int i){
    return i==0||i==1||i==2||i==4||(i>=8&&i<=10)||i==18||i==20||
           i==23||i==26||i==27||i==28||i==30||i==31;
}
inline constexpr bool spring(int i){
    return i==7||i==16||i==17||i==19||i==22||i==38||i==39;
}
inline constexpr float climbLimit(int i){
    if(wallCrawler(i))return .80f;
    switch(i){
        case 7:case 22:return .105f; // cricket and flea
        case 16:case 17:case 19:case 38:case 39:return .065f;
        case 3:case 5:case 6:case 21:case 24:case 25:case 29:return .045f;
        default:return 0;
    }
}

struct Climb {
    Climb() {} // GCC 13 needs a constructor for resets with nested V arrays.
    bool active=false,hop=false,vertical=false;
    float tilt=0,elapsed=0,duration=0;
    // Motion is parameterized by distance on walk and climb segments,
    // by time on ballistic arcs. Segment ends are strictly increasing.
    static constexpr int segments=20;
    V point[segments+1]{};
    float end[segments+1]{};
    int count=0;
    uint64_t revision=0;
};
