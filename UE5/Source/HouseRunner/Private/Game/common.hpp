#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <vector>
#include "steady.hpp"
struct V {
 float x=0,y=0,z=0;
 float& operator[](int i){return i==0?x:i==1?y:z;}
 float operator[](int i)const{return i==0?x:i==1?y:z;}
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator-()const{return {-x,-y,-z};}
 V operator*(float f)const{return {x*f,y*f,z*f};}
 V operator/(float f)const{return *this*(1.f/f);}
 V& operator+=(V b){return *this=*this+b;}
 V& operator-=(V b){return *this=*this-b;}
 V& operator*=(float f){return *this=*this*f;}
};
inline V operator*(float f,V v){return v*f;}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V a){return std::sqrt(dot(a,a));}
inline V unit(V a,V fallback={1,0,0}){float l=len(a);return l>1e-11f?a/l:fallback;}
inline V mix(V a,V b,float f){return a+(b-a)*f;}
inline float clamp(float f,float a,float b){return std::clamp(f,a,b);}
inline V rotate(V a,V u,float b){return a*steady::cos(b)+cross(u,a)*steady::sin(b)+u*(dot(a,u)*(1-steady::cos(b)));}
struct Instance {V center,ax,ay,az,color;float coat;};
struct Piece {
 V lo,hi,color; int group,flags,first,count; bool gone=false;
 // Preserve the source IDs and bounds used to validate the baked grid. The
 // replaced wall decorations, chair and sectional garments stay absent after repair.
 bool wallArt()const{
     return (group>=71 && group<=73) || group==339 || group==343 || group==344
         || (group>=400 && group<=402) || group==421 || (group>=878 && group<=891);
 }
 bool retired()const{
     return wallArt() || group==64 || group==65 || group==70 || (group>=445 && group<=447);
 }
 bool present()const{return !gone && !retired();}
};
struct Room {
 std::vector<V> pos;
 std::vector<uint32_t> idx;
 std::vector<Piece> pieces;
 uint64_t revision=0;
 // Keep the unmodified layout for validating the original navigation grid.
 std::vector<Piece> survey;
 int sculpted=0;
};
struct Camera {V eye,right,up,forward;bool show=true;};
struct Pose {V center,facing,up;float speed=0,charge=0,attack=0;bool grounded=false;};
struct Hit {int piece=-1; V point,normal;float distance=100;int foe=-1;};
