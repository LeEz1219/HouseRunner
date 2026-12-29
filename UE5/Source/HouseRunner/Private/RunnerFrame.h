#pragma once

// Value-only transfer from simulation/game thread to UE's render thread.
// Resources persist per play session. Draws never point at game memory.
#include <cstdint>
#include <array>
#include <vector>
#include <cstring>
#include <memory>

namespace Runner
{
using Id = uint32_t;
using Vector = std::array<float,4>;
enum class Kind { Vertex, Image };
enum class Shader : Id { UI };
struct Resource
{
    Id id;
    Kind kind;
    int width=0,height=0;
    bool repeat=false,point=false,white=false;
    std::vector<uint8_t> bytes{};
};
struct Draw
{
    Shader shader;
    std::array<Vector,96> params{};
    Id textures[2]{};
    Id vertices=0,count=0;
    int x=0,y=0,width=0,height=0;
};
struct Frame
{
    std::vector<Resource> resources;
    std::vector<Draw> draws;
};
struct Encoder
{
    Frame frame;
    Id next=1,stream=0;
    Id allocate(Id& handle) { if (!handle) handle=next++; return handle; }
    template<class T> Id buffer(const std::vector<T>& items, Kind type=Kind::Vertex,Id handle=0)
    {
        Resource resource{allocate(handle),type};
        resource.bytes.resize(items.size()*sizeof(T));
        if (!items.empty()) std::memcpy(resource.bytes.data(),items.data(),resource.bytes.size());
        frame.resources.push_back(std::move(resource));
        return handle;
    }
    template<class T> Id dynamicBuffer(const std::vector<T>& items)
    {
        // Each stream is used by one draw; recycle its handle next frame.
        return buffer(items,Kind::Vertex,0x10000u+stream++);
    }
    std::shared_ptr<Frame> submit()
    {
        stream=0;
        auto result=std::make_shared<Frame>(std::move(frame));
        frame={};
        return result;
    }
};
}
