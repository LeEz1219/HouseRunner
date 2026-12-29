#include "CoreMinimal.h"
#include "RunnerFragmentAssets.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/ConvexElem.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/SavePackage.h"
#include <stdexcept>

namespace RunnerFragments
{
struct FCut
{
    FVector Normal;
    double Distance;
    float Shade;
    double Side(FVector Point) const { return FVector::DotProduct(Point, Normal) - Distance; }
};

// A shard is the bounded intersection of oblique fracture planes. Solve the
// triple intersections directly so the render mesh and collision hull can
// share every corner without seam welding or primitive approximations.
TArray<FVector> Corners(const TArray<FCut>& Cuts)
{
    TArray<FVector> Points;
    for (int32 I = 0; I < Cuts.Num(); ++I)
        for (int32 J = I + 1; J < Cuts.Num(); ++J)
            for (int32 K = J + 1; K < Cuts.Num(); ++K)
            {
                const FCut &A = Cuts[I], &B = Cuts[J], &C = Cuts[K];
                const FVector BC = B.Normal ^ C.Normal;
                const double Denom = A.Normal | BC;
                if (FMath::Abs(Denom) < 1.e-8) continue;
                const FVector P = (BC * A.Distance + (C.Normal ^ A.Normal) * B.Distance +
                    (A.Normal ^ B.Normal) * C.Distance) / Denom;
                if (Cuts.ContainsByPredicate([&](const FCut& Cut) { return Cut.Side(P) > 1.e-7; })) continue;
                if (!Points.ContainsByPredicate([&](FVector V) { return V.Equals(P, 1.e-7); })) Points.Add(P);
            }
    return Points;
}

void Split(int32 Variant, TArray<FCut>& Cuts, TArray<FVector>& Points)
{
    FRandomStream Stream(51707 + Variant * 193);
    const int32 Sides = 4 + Variant % 4;
    const double Start = Stream.FRandRange(0.f, 6.28f);
    auto Add = [&Cuts](FVector Axis, double Distance, float Shade)
    {
        Cuts.Add(FCut{Axis.GetSafeNormal(), Distance, Shade});
    };
    for (int32 I = 0; I < Sides; ++I)
    {
        const double Angle = Start + 2. * UE_DOUBLE_PI * I / Sides + Stream.FRandRange(-.2f, .2f);
        const double Tilt = Stream.FRandRange(-.35f, .35f);
        const float Depth = Stream.FRandRange(.60f, 1.1f);
        Add(FVector(FMath::Cos(Angle), FMath::Sin(Angle), Tilt), Depth, Stream.FRandRange(.63f, .92f));
    }
    for (double Z : {-1., 1.})
    {
        const float X = Stream.FRandRange(-.46f, .46f);
        const float Y = Stream.FRandRange(-.46f, .46f);
        Add(FVector(X, Y, Z), Stream.FRandRange(.65f, .97f), .96f);
    }
    // Break up the large planes with uneven diagonal cuts.
    for (int32 I = 0; I < 3 + Variant / 4; ++I)
    {
        const double Angle = Start + I * 2.4;
        const double Z = (I % 2 ? -1. : 1.) * Stream.FRandRange(.48f, 1.4f);
        Add(FVector(FMath::Cos(Angle), FMath::Sin(Angle), Z), Stream.FRandRange(.76f, 1.06f), .84f);
    }
    Points = Corners(Cuts);
    if (Points.Num() < 6) throw std::runtime_error("Degenerate shard");
    // Bevel selected real edges. A narrow, lighter facet on the shared edge
    // picks up specular highlights as the fragment tumbles.
    const int32 MajorPlanes = Cuts.Num();
    int32 Bevels = 0;
    for (int32 I = 0; I < MajorPlanes && Bevels < 6; ++I)
        for (int32 J = I + 1; J < MajorPlanes && Bevels < 6; ++J)
        {
            TArray<FVector> Ends;
            for (const FVector& V : Points)
                if (FMath::Abs(Cuts[I].Side(V)) < 1.e-6 && FMath::Abs(Cuts[J].Side(V)) < 1.e-6)
                    Ends.Add(V);
            if (Ends.Num() != 2 || FVector::Distance(Ends[0], Ends[1]) < .45) continue;
            const FVector N = (Cuts[I].Normal + Cuts[J].Normal).GetSafeNormal();
            Add(N, (N | Ends[0]) - Stream.FRandRange(.022f, .054f), 1.f);
            ++Bevels;
        }
    Points = Corners(Cuts);
}

UStaticMesh* CreateShard(int32 Index, UMaterialInterface* Material)
{
    TArray<FCut> Cuts;
    TArray<FVector> Points;
    Split(Index, Cuts, Points);
    const FBox Bounds(Points);
    if (Points.Num() < 8 || Bounds.GetSize().GetMin() < .1) throw std::runtime_error("Invalid fracture hull");
    UPackage* Outer = CreatePackage(*Package(Index));
    auto* Mesh = NewObject<UStaticMesh>(Outer, *Name(Index), RF_Public | RF_Standalone);
    Mesh->AddToRoot();
    Mesh->InitResources();
    Mesh->SetLightingGuid();
    FMeshDescription Data;
    FStaticMeshAttributes Attributes(Data);
    Attributes.Register();
    auto Positions = Attributes.GetVertexPositions();
    auto Normals = Attributes.GetVertexInstanceNormals();
    auto Tangents = Attributes.GetVertexInstanceTangents();
    auto Signs = Attributes.GetVertexInstanceBinormalSigns();
    auto Colors = Attributes.GetVertexInstanceColors();
    auto UV = Attributes.GetVertexInstanceUVs();
    UV.SetNumChannels(2);
    const FName Slot(TEXT("Fracture"));
    const FPolygonGroupID Group = Data.CreatePolygonGroup();
    Attributes.GetPolygonGroupMaterialSlotNames()[Group] = Slot;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, Slot, Slot));

    // A normalized 100 cm bounding box makes the original chip half extents
    // directly usable as the live component scale, including thin slivers.
    TArray<FVector> Hull;
    for (const FVector& P : Points)
    {
        const FVector Local = (P - Bounds.GetCenter()) * 100. / Bounds.GetSize();
        Hull.Add(Local);
        Positions[Data.CreateVertex()] = FVector3f(Local);
    }
    const int32 Grid = FMath::CeilToInt(FMath::Sqrt(double(Cuts.Num())));
    int32 FaceCount = 0;
    for (const FCut& Cut : Cuts)
    {
        TArray<int32> Face;
        FVector Center = FVector::ZeroVector;
        for (int32 P = 0; P < Points.Num(); ++P)
            if (FMath::Abs(Cut.Side(Points[P])) < 1.e-6)
            {
                Face.Add(P);
                Center += Hull[P];
            }
        if (Face.Num() < 3) continue;
        Center /= Face.Num();
        const FVector Normal = (Cut.Normal * Bounds.GetSize()).GetSafeNormal();
        const FVector Reference = FMath::Abs(Normal.Z) < .95 ? FVector::UpVector : FVector::ForwardVector;
        const FVector U = (Reference ^ Normal).GetSafeNormal();
        const FVector V = Normal ^ U;
        auto Angle = [&](int32 I)
        {
            const FVector D = Hull[I] - Center;
            return FMath::Atan2(D | V, D | U);
        };
        Face.Sort([&](int32 A, int32 B) { return Angle(A) < Angle(B); });

        // UV0 keeps a common texture density across facets. UV1 gives each
        // fracture plane a padded, non-overlapping lightmap island.
        FBox2D Box(ForceInit);
        TArray<FVector2D> Planar;
        for (int32 P : Face)
        {
            const FVector2D Projected(Hull[P] | U, Hull[P] | V);
            Planar.Add(Projected);
            Box += Projected;
        }
        const FVector2D Tile(FaceCount % Grid + .5, FaceCount / Grid + .5);
        const double Fit = .88 / FMath::Max(Box.GetSize().GetMax(), 1.e-8);
        ++FaceCount;
        for (int32 J = 1; J < Face.Num() - 1; ++J)
        {
            TArray<FVertexInstanceID, TInlineAllocator<3>> Triangle;
            // Unreal expects clockwise faces when seen from outside.
            for (int32 K : {0, J + 1, J})
            {
                const auto ID = Data.CreateVertexInstance(FVertexID(Face[K]));
                Triangle.Add(ID);
                Normals[ID] = FVector3f(Normal);
                Tangents[ID] = FVector3f(U);
                Signs[ID] = 1.f;
                Colors[ID] = FVector4f(Cut.Shade, Cut.Shade, Cut.Shade, 1.f);
                UV.Set(ID, 0, FVector2f(Planar[K] / 85. + FVector2D(.5, .5)));
                UV.Set(ID, 1, FVector2f((Tile + (Planar[K] - Box.GetCenter()) * Fit) / Grid));
            }
            Data.CreateTriangle(Group, Triangle);
        }
    }
    if (Data.Triangles().Num() != 2 * Hull.Num() - 4)
        throw std::runtime_error("Fracture mesh is not a closed convex surface");
    auto& Settings = Mesh->AddSourceModel().BuildSettings;
    Settings.bRecomputeNormals = false;
    Settings.bRecomputeTangents = false;
    Settings.bUseFullPrecisionUVs = true;
    Settings.bGenerateLightmapUVs = false;
    Settings.DistanceFieldResolutionScale = 0.f;
    Mesh->SetLightMapCoordinateIndex(1);
    Mesh->SetLightMapResolution(128);
    Mesh->CreateMeshDescription(0, MoveTemp(Data));
    Mesh->CommitMeshDescription(0);
    Mesh->CreateBodySetup();
    auto* Body = Mesh->GetBodySetup();
    Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
    auto& CollisionHull = Body->AggGeom.ConvexElems.AddDefaulted_GetRef();
    CollisionHull.VertexData = MoveTemp(Hull);
    CollisionHull.UpdateElemBox();
    Body->InvalidatePhysicsData();
    FAssetRegistryModule::AssetCreated(Mesh);
    return Mesh;
}
}

void BuildRunnerFragments()
{
    auto* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HouseRunner/Materials/MI_Debris.MI_Debris"));
    if (!Material) throw std::runtime_error("Build HouseRunner materials before creating shards");
    TArray<UStaticMesh*> Meshes;
    for (int32 I = 0; I < RunnerFragments::Count; ++I)
        Meshes.Add(RunnerFragments::CreateShard(I, Material));
    UStaticMesh::BatchBuild(Meshes, true);
    FStaticMeshCompilingManager::Get().FinishCompilation(Meshes);
    FSavePackageArgs Save;
    Save.TopLevelFlags = RF_Public | RF_Standalone;
    Save.SaveFlags = SAVE_NoError;
    for (auto* Mesh : Meshes)
    {
        auto* Body = Mesh->GetBodySetup();
        Body->CreatePhysicsMeshes();
        if (Body->AggGeom.ConvexElems.Num() != 1 || !Body->AggGeom.ConvexElems[0].GetChaosConvexMesh())
            throw std::runtime_error("Chaos failed to create a shard convex hull");
        UPackage* Pkg = Mesh->GetOutermost();
        const FString File = FPackageName::LongPackageNameToFilename(Pkg->GetName(), FPackageName::GetAssetPackageExtension());
        if (!UPackage::SavePackage(Pkg, Mesh, *File, Save)) throw std::runtime_error("Could not save fragment asset");
        UE_LOG(LogTemp, Display, TEXT("Saved %s with %d triangles and one Chaos hull (%d vertices)"),
            *Mesh->GetName(), Mesh->GetNumTriangles(0), Body->AggGeom.ConvexElems[0].VertexData.Num());
        Mesh->RemoveFromRoot();
    }
}

