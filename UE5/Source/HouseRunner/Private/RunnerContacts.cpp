#include "RunnerFractureData.h"
#include "HAL/FileManager.h"
#include "Game/common.hpp"

namespace
{
// Indexed meshes with sculpted geometry in Verification/Continuity/Models.csv.
// A sparse list is deliberate. The original high-resolution shell is better
// than the Nanite fallback on untouched pieces, especially floors and walls.
bool UsesNewShape(int32 Id)
{
    static constexpr int32 Ranges[][2] = {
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
}

void LoadRunnerContacts(Room& Data)
{
    using namespace RunnerFracture;
    if (Data.pieces.size()!=PieceCount) return;
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*FilePath(),FILEREAD_Silent));
    const int64 Header = sizeof(uint32)+PieceCount*sizeof(FRecord);
    if (!Reader || Reader->TotalSize()<=Header) return;
    uint32 Magic = 0;
    *Reader << Magic;
    if (Magic!=Version) return;
    TArray<FRecord> Index;
    Index.SetNum(PieceCount);
    Reader->Serialize(Index.GetData(),sizeof(FRecord)*PieceCount);
    int64 Positions=0, Indices=0;
    for (int32 Id=0; Id<PieceCount; ++Id)
    {
        if (!UsesNewShape(Id)) continue;
        const auto& Entry = Index[Id];
        if (Entry.VertexCount<=0 || Entry.VertexCount>1000000 || Entry.IndexCount<=0 ||
            Entry.IndexCount>6000000 || Entry.IndexCount%3 || Entry.SectionCount<1 || Entry.SectionCount>64 ||
            Entry.Offset<Header || Entry.Offset>Reader->TotalSize()-int64(Entry.VertexCount*sizeof(RunnerFracture::FVertex)
                +Entry.IndexCount*sizeof(int32)+Entry.SectionCount*sizeof(FSection))) return;
        Positions+=Entry.VertexCount;
        Indices+=Entry.IndexCount;
    }
    if (Positions>16000000 || Indices>60000000 || Reader->IsError()) return;
    Data.pos.reserve(Data.pos.size()+Positions);
    Data.idx.reserve(Data.idx.size()+Indices);
    Data.survey=Data.pieces;
    FSurface Surface;
    for (int32 Id=0; Id<PieceCount; ++Id)
    {
        auto& PieceData=Data.pieces[Id];
        if (!UsesNewShape(Id) || PieceData.retired()) continue;
        const auto& Entry=Index[Id];
        Surface.Vertices.SetNumUninitialized(Entry.VertexCount);
        Surface.Indices.SetNumUninitialized(Entry.IndexCount);
        Surface.Sections.SetNumUninitialized(Entry.SectionCount);
        Reader->Seek(Entry.Offset);
        Surface.Transfer(*Reader);
        bool bValid=!Reader->IsError() && Surface.Checksum()==Entry.CRC;
        for (int32 I : Surface.Indices) bValid &= Surface.Vertices.IsValidIndex(I);
        for (const auto& Corner : Surface.Vertices) bValid &= !Corner.P.ContainsNaN();
        if (!bValid)
        {
            UE_LOG(LogTemp,Display,TEXT("Using source contacts for invalid fracture record %d"), Id);
            continue;
        }
        // The apartment author places each component at the centre of the
        // original piece bounds. Undo the Y reflection when returning to game.
        const V Pivot=(PieceData.lo+PieceData.hi)*.5f;
        const uint32 Base=uint32(Data.pos.size());
        PieceData.first=int(Data.idx.size());
        PieceData.count=Entry.IndexCount;
        for (const auto& Corner : Surface.Vertices)
        {
            const V Point=Pivot+V{Corner.P.X,-Corner.P.Y,Corner.P.Z}*.001f;
            if (Data.pos.size()==Base) PieceData.lo=PieceData.hi=Point;
            for (int K=0; K<3; ++K)
            {
                PieceData.lo[K]=std::min(PieceData.lo[K],Point[K]);
                PieceData.hi[K]=std::max(PieceData.hi[K],Point[K]);
            }
            Data.pos.push_back(Point);
        }
        for (int32 I : Surface.Indices) Data.idx.push_back(Base+uint32(I));
        ++Data.sculpted;
    }
    UE_LOG(LogTemp, Display, TEXT("Updated %d indexed contact surfaces from %lld vertices and %lld triangles"),
        Data.sculpted, Positions, Indices/3);
}
