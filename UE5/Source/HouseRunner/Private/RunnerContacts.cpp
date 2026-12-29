#include "RunnerFractureFormat.h"
#include "Game/RunnerFiles.hpp"
#include "Game/common.hpp"
#include <fstream>
#ifndef HR_PORTABLE_CHECKS
#include "CoreMinimal.h"
#include "Misc/Crc.h"
#else
#include <stdexcept>
uint32_t ContactCRC(const void* Data, int Size, uint32_t Prior);
#endif

namespace
{
// Indexed meshes with sculpted geometry in Verification/Continuity/Models.csv.
// A sparse list is deliberate. The original high-resolution shell is better
// than the Nanite fallback on untouched pieces, especially floors and walls.
bool UsesNewShape(int32_t Id)
{
    static constexpr int32_t Ranges[][2] = {
        {1195,1367},{1524,1547},{1564,1569},{1572,1573},{1575,1579},{1693,1700},
        {1780,1783},{2252,2253},
        {2498,2561},{2580,2631},{2640,2642},{2741,2759},{2964,3057},{3544,3549},
        {3686,3699},{3714,3754},{3759,3760},{3774,3774},{3786,3818},{3823,3847},
        {3867,3869},{4246,4248},{4358,4367},{4409,4428},{4734,4747},
        {4757,4759},{4765,4768},{4770,4776}
    };
    for (const auto& Range : Ranges) if (Id>=Range[0] && Id<=Range[1]) return true;
    return (Id&1) && ((Id>=3701 && Id<=3707) || (Id>=4475 && Id<=4521) || (Id>=4563 && Id<=4673));
}

// Only positions enter the simulation. Check the complete record including
// material data, exactly as the cooked fracture reader does.
struct FContactVertex
{
    V P;
    uint8_t Attributes[RunnerFracture::VertexBytes - 12];
};
static_assert(sizeof(FContactVertex) == RunnerFracture::VertexBytes);

template<class T>
uint32_t ReadBlock(std::ifstream& Reader, std::vector<T>& Block, int Count, uint32_t Prior = 0)
{
    Block.resize(Count);
    const int Size = int(Block.size() * sizeof(T));
    if (!Reader.read(reinterpret_cast<char*>(Block.data()), Size)) return 0;
#ifdef HR_PORTABLE_CHECKS
    return ContactCRC(Block.data(), Size, Prior);
#else
    return FCrc::MemCrc32(Block.data(), Size, Prior);
#endif
}
}

void LoadRunnerContacts(Room& Data)
{
    using namespace RunnerFracture;
    if (Data.pieces.size()!=PieceCount) return;
    std::ifstream Reader(HRFiles::path("assets/fracture.bin"),std::ios::binary|std::ios::ate);
    const int64_t Header = sizeof(uint32_t)+PieceCount*sizeof(FRecord);
    const int64_t Size = Reader.tellg();
    if (!Reader || Size<=Header) return;
    uint32_t Magic = 0;
    Reader.seekg(0);
    if (!Reader.read(reinterpret_cast<char*>(&Magic),sizeof(Magic)) || Magic!=Version) return;
    std::vector<FRecord> Index(PieceCount);
    if (!Reader.read(reinterpret_cast<char*>(Index.data()),sizeof(FRecord)*PieceCount)) return;
    long long Positions=0, Indices=0;
    for (int Id=0; Id<PieceCount; ++Id)
    {
        if (!UsesNewShape(Id)) continue;
        const auto& Entry = Index[Id];
        if (Entry.VertexCount<=0 || Entry.VertexCount>1000000 || Entry.IndexCount<=0 ||
            Entry.IndexCount>6000000 || Entry.IndexCount%3 || Entry.SectionCount<1 || Entry.SectionCount>64 ||
            Entry.Offset<Header || Entry.Offset>Size-int64_t(Entry.VertexCount*VertexBytes
                +Entry.IndexCount*sizeof(int32_t)+Entry.SectionCount*sizeof(FSection))) return;
        Positions+=Entry.VertexCount;
        Indices+=Entry.IndexCount;
    }
    if (Positions>16000000 || Indices>60000000) return;
    Data.pos.reserve(Data.pos.size()+Positions);
    Data.idx.reserve(Data.idx.size()+Indices);
    Data.survey=Data.pieces;
    std::vector<FContactVertex> Vertices;
    std::vector<int32_t> Triangles;
    std::vector<FSection> Sections;
    for (int Id=0; Id<PieceCount; ++Id)
    {
        auto& PieceData=Data.pieces[Id];
        if (!UsesNewShape(Id) || PieceData.retired()) continue;
        const auto& Entry=Index[Id];
        Reader.seekg(Entry.Offset);
        auto CRC=ReadBlock(Reader,Vertices,Entry.VertexCount);
        CRC=ReadBlock(Reader,Triangles,Entry.IndexCount,CRC);
        CRC=ReadBlock(Reader,Sections,Entry.SectionCount,CRC);
        bool bValid=Reader && CRC==Entry.CRC;
        for (int32_t I : Triangles)
            if (I<0 || I>=Entry.VertexCount) bValid=false;
        for (const auto& Corner : Vertices)
            if (!std::isfinite(Corner.P.x) || !std::isfinite(Corner.P.y) || !std::isfinite(Corner.P.z))
                bValid=false;
        if (!bValid)
        {
#ifdef HR_PORTABLE_CHECKS
            throw std::runtime_error("Invalid fracture record " + std::to_string(Id));
#else
            UE_LOG(LogTemp,Display,TEXT("Using source contacts for invalid fracture record %d"), Id);
            continue;
#endif
        }
        // The apartment author places each component at the centre of the
        // original piece bounds. Undo the Y reflection when returning to game.
        const V Pivot=(PieceData.lo+PieceData.hi)*.5f;
        const uint32_t Base=uint32_t(Data.pos.size());
        PieceData.first=int(Data.idx.size());
        PieceData.count=Entry.IndexCount;
        for (const auto& Corner : Vertices)
        {
            const V Point=Pivot+V{Corner.P.x,-Corner.P.y,Corner.P.z}*.001f;
            if (Data.pos.size()==Base) PieceData.lo=PieceData.hi=Point;
            for (int K=0; K<3; ++K)
            {
                PieceData.lo[K]=std::min(PieceData.lo[K],Point[K]);
                PieceData.hi[K]=std::max(PieceData.hi[K],Point[K]);
            }
            Data.pos.push_back(Point);
        }
        for (int32_t I : Triangles) Data.idx.push_back(Base+uint32_t(I));
        ++Data.sculpted;
    }
#ifndef HR_PORTABLE_CHECKS
    UE_LOG(LogTemp, Display, TEXT("Updated %d indexed contact surfaces from %lld vertices and %lld triangles"),
        Data.sculpted, Positions, Indices/3);
#endif
}
