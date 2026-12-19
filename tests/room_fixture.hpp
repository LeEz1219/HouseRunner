#pragma once
#include "../src/motion.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

static void check(bool good,const char* why){
    if(!good)throw std::runtime_error(why);
}

// Read just the full-resolution collision data from the native release asset.
static Room loadRoom(){
    std::ifstream data("assets/room.d3",std::ios::binary);
    uint32_t header[4]{};
    data.read(reinterpret_cast<char*>(header),16);
    check(header[0]==0x52483344&&header[1]==4838&&header[2]==3265813,"Invalid HouseRunner data");
    struct Chunk {uint32_t group,flags,verts,counts[6];};
    std::vector<Chunk> chunks(header[1]);
    data.read(reinterpret_cast<char*>(chunks.data()),chunks.size()*sizeof(Chunk));
    Room room;
    for(const Chunk& c:chunks){
        Piece piece{};
        piece.hi={-100,-100,-100};piece.lo={100,100,100};
        piece.group=c.group;piece.flags=c.flags;piece.count=c.counts[0]+c.counts[1];
        for(unsigned i=0;i<c.verts;++i){
            V p;
            data.read(reinterpret_cast<char*>(&p),12);data.ignore(16);
            for(int j=0;j<3;++j){
                piece.hi[j]=std::max(piece.hi[j],p[j]);
                piece.lo[j]=std::min(piece.lo[j],p[j]);
            }
            room.pos.push_back(p);
        }
        room.pieces.push_back(piece);
    }
    room.idx.resize(header[3]);
    data.read(reinterpret_cast<char*>(room.idx.data()),4*header[3]);
    check(bool(data),"Missing room geometry");
    int offset=0;
    for(unsigned i=0;i<chunks.size();++i){
        room.pieces[i].first=offset;
        for(auto count:chunks[i].counts)offset+=count;
    }
    check(unsigned(offset)==header[3],"Invalid index stream");
    return room;
}

