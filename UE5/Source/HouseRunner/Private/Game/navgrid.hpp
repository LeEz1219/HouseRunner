#pragma once
#include "common.hpp"
#include <cstddef>
#include <cstring>
#include <fstream>
#include "RunnerFiles.hpp"
#include <stdexcept>

// A sparse, immutable snapshot of the full detail collision mesh. Coordinates
// are metres. Each cell can contain multiple independently destructible pieces.
namespace navgrid {
inline constexpr float step=.04f;
inline constexpr V origin{-1.40f,-1.55f,-.10f};
inline constexpr int nx=189,ny=109,nz=80,plane=nx*ny,cells=plane*nz;
inline constexpr int index(int i,int j,int k){return i+nx*j+plane*k;}
inline constexpr bool valid(int i,int j,int k){
    return unsigned(i)<nx&&unsigned(j)<ny&&unsigned(k)<nz;
}
inline constexpr int x(int id){return id%nx;}
inline constexpr int y(int id){return (id/nx)%ny;}
inline constexpr int z(int id){return id/plane;}
inline constexpr V center(int id){
    return {origin.x+(x(id)+.5f)*step,origin.y+(y(id)+.5f)*step,origin.z+(z(id)+.5f)*step};
}
// Half-open bounds. A point rounded onto a shared face belongs to the next
// cell even when division by step would round the quotient down.
inline int axis(float p,float start,int extent){
    if(!(p>=start&&p<start+step*extent))return -1;
    int a=int((p-start)/step);
    if(p<start+a*step)--a;
    else if(p>=start+(a+1)*step)++a;
    return a;
}
inline int cell(V p){
    int i=axis(p.x,origin.x,nx),j=axis(p.y,origin.y,ny),k=axis(p.z,origin.z,nz);
    return valid(i,j,k)?index(i,j,k):-1;
}
inline constexpr uint16_t walk=1,interior=2;
struct Record {
    uint32_t cell;
    uint16_t piece,flags;
    float top;  // Absolute height of highest upward support at column centre, if walk.
};
struct Header {
    uint32_t magic=0x394e5248u,version=1,sx=nx,sy=ny,sz=nz;
    float spacing=step;
    V lower=origin;
    uint32_t roomTag=0,count=0,checksum=0;
};
static_assert(sizeof(Record)==12&&sizeof(Header)==48);
inline uint32_t hash(uint32_t h,const void* ptr,size_t n){
    auto bytes=static_cast<const unsigned char*>(ptr);
    for(size_t i=0;i<n;++i)h=(h^bytes[i])*16777619u;
    return h;
}
inline uint32_t roomTag(const Room& room){
    // The rendering loader drops the lower detail index streams held by the
    // offline reader. Hash their shared piece layout and bounds only.
    uint32_t h=2166136261u;
    for(const auto& piece:room.survey.empty()?room.pieces:room.survey){
        h=hash(h,&piece.lo,sizeof(V));h=hash(h,&piece.hi,sizeof(V));
        h=hash(h,&piece.group,sizeof(int));h=hash(h,&piece.flags,sizeof(int));
        h=hash(h,&piece.count,sizeof(int));
    }
    return h;
}
inline uint32_t checksum(const std::vector<Record>& records){
    return hash(2166136261u,records.data(),records.size()*sizeof(Record));
}
void updateSculpted(const Room& room,std::vector<Record>& records);
inline std::vector<Record> load(const Room& room,const char* path="assets/apartment.nav"){
    std::ifstream in(HRFiles::path(path),std::ios::binary|std::ios::ate);
    if(!in)throw std::runtime_error("Missing apartment navigation grid");
    auto bytes=in.tellg();in.seekg(0);
    Header h,expected;
    if(!in.read(reinterpret_cast<char*>(&h),sizeof h)||
        std::memcmp(&h,&expected,offsetof(Header,roomTag))||h.roomTag!=roomTag(room)||
        h.count==0||h.count>4*cells||bytes!=std::streamoff(sizeof h+h.count*sizeof(Record)))
        throw std::runtime_error("Wrong navigation grid for this apartment");
    std::vector<Record> records(h.count);
    if(!in.read(reinterpret_cast<char*>(records.data()),records.size()*sizeof(Record))||
       checksum(records)!=h.checksum)throw std::runtime_error("Damaged navigation grid");
    uint64_t previous=0;
    for(const auto& r:records){
        uint64_t key=(uint64_t(r.cell)<<16)+r.piece+1;
        if(r.cell>=cells||r.piece>=room.pieces.size()||key<=previous||
            (r.flags!=0&&r.flags!=walk&&r.flags!=interior)||
            ((r.flags&walk)&&!(std::abs(r.top-center(r.cell).z)<=step*.501f)))
            throw std::runtime_error("Invalid navigation record");
        previous=key;
    }
    // Filter after validation and before indexing. A chair and its removed
    // garment can share a cell, so retain all non-garment contributors.
    std::erase_if(records,[&](const Record& r){return room.pieces[r.piece].retired();});
    if(room.sculpted)updateSculpted(room,records);
    return records;
}
}
