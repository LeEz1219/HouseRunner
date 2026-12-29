#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Misc/Crc.h"

// This bank preserves the compiled LOD 0 surfaces for cooked clients without
// pinning the CPU copies of thousands of meshes in memory. Windows format.
namespace RunnerFracture
{
constexpr uint32 Version = 0x52465231;
constexpr int32 PieceCount = 4838;
struct FRecord
{
    int64 Offset = 0;
    int32 VertexCount = 0;
    int32 IndexCount = 0;
    int32 SectionCount = 0;
    uint32 Asset = 0;
    uint32 CRC = 0;
    uint32 Reserved = 0;
};

struct FVertex
{
    FVector3f P;
    FVector3f N;
    FVector3f T;
    FColor Color;
    FVector2f UV[4];
    int32 Flip;
};

struct FSection
{
    int32 First, Count, Slot;
};

static_assert(sizeof(FRecord) == 32 && sizeof(FVertex) == 76 && sizeof(FSection) == 12);
inline FString FilePath()
{
    return FPaths::ProjectContentDir() / TEXT("RunnerData/assets/fracture.bin");
}

struct FSurface
{
    TArray<FVertex> Vertices;
    TArray<int32> Indices;
    TArray<FSection> Sections;

    uint32 Checksum() const
    {
        uint32 Result = FCrc::MemCrc32(Vertices.GetData(), Vertices.Num() * sizeof(FVertex));
        Result = FCrc::MemCrc32(Indices.GetData(), Indices.Num() * sizeof(int32), Result);
        return FCrc::MemCrc32(Sections.GetData(), Sections.Num() * sizeof(FSection), Result);
    }

    void Transfer(FArchive& Ar)
    {
        Ar.Serialize(Vertices.GetData(), Vertices.Num() * sizeof(FVertex));
        Ar.Serialize(Indices.GetData(), Indices.Num() * sizeof(int32));
        Ar.Serialize(Sections.GetData(), Sections.Num() * sizeof(FSection));
    }

    bool Valid(const UStaticMesh* Mesh) const
    {
        if (Vertices.IsEmpty() || Indices.IsEmpty() || Sections.IsEmpty()) return false;
        for (int32 Index : Indices)
            if (!Vertices.IsValidIndex(Index)) return false;
        int32 First = 0;
        for (const FSection& Section : Sections)
        {
            if (Section.First != First || Section.Count < 0 || Section.Count % 3 ||
                Section.Count > Indices.Num() - First || !Mesh->GetStaticMaterials().IsValidIndex(Section.Slot))
                return false;
            First += Section.Count;
        }
        return First == Indices.Num();
    }

#if WITH_EDITOR
    bool ReadLOD(UStaticMesh* Mesh)
    {
        const auto* Render = Mesh->GetRenderData();
        if (!Render || Render->LODResources.IsEmpty()) return false;
        const auto& LOD = Render->LODResources[0];
        const auto& Pos = LOD.VertexBuffers.PositionVertexBuffer;
        const auto& Attr = LOD.VertexBuffers.StaticMeshVertexBuffer;
        const auto& Color = LOD.VertexBuffers.ColorVertexBuffer;
        if (Attr.GetNumTexCoords() < 4 || Attr.GetNumVertices() != Pos.GetNumVertices() ||
            (Color.GetNumVertices() && Color.GetNumVertices() != Pos.GetNumVertices())) return false;
        Vertices.SetNumUninitialized(Pos.GetNumVertices());
        for (int32 I = 0; I < Vertices.Num(); ++I)
        {
            FVertex& V = Vertices[I];
            V.P = Pos.VertexPosition(I);
            const FVector4f N = Attr.VertexTangentZ(I), T = Attr.VertexTangentX(I);
            V.N = FVector3f(N.X, N.Y, N.Z);
            V.T = FVector3f(T.X, T.Y, T.Z);
            V.Flip = N.W < 0.f;
            V.Color = Color.GetNumVertices() ? Color.VertexColor(I) : FColor::White;
            for (int32 K = 0; K < 4; ++K) V.UV[K] = Attr.GetVertexUV(I, K);
        }
        const FIndexArrayView Source = LOD.IndexBuffer.GetArrayView();
        // Compiled Nanite fallback sections can be reordered and empty
        // sections can have FirstIndex zero. Preserve each live draw range
        // in material order without assuming a contiguous source buffer.
        Indices.Reset(Source.Num());
        Sections.Reset();
        for (const auto& S : LOD.Sections)
        {
            if (!S.NumTriangles) continue;
            const int32 Start = int32(S.FirstIndex), Count = int32(S.NumTriangles)*3;
            if (Start < 0 || Count > Source.Num()-Start) return false;
            Sections.Add({Indices.Num(), Count, int32(S.MaterialIndex)});
            for (int32 I=Start; I<Start+Count; ++I) Indices.Add(int32(Source[I]));
        }
        return Valid(Mesh);
    }
#endif
};
}
