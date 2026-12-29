// Targeted package repairs. No level load or placement.
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshResources.h"
#include "PhysicsEngine/BodySetup.h"
#include "UObject/SavePackage.h"
#include <stdexcept>

namespace {
int InspectRunnerBasis(UStaticMesh* Mesh){
    if(Mesh->IsCompiling()) FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
    const auto& L=Mesh->GetRenderData()->LODResources[0];
    const auto& B=L.VertexBuffers.StaticMeshVertexBuffer;
    int Errors=0;
    for(uint32 i=0;i<B.GetNumVertices();i++){
        FVector3f X=B.VertexTangentX(i),Y=B.VertexTangentY(i),Z=B.VertexTangentZ(i);
        if(X.ContainsNaN()||Y.ContainsNaN()||Z.ContainsNaN()||X.IsNearlyZero(1.e-4f)||
           Y.IsNearlyZero(1.e-4f)||Z.IsNearlyZero(1.e-4f)||(X-Z).IsNearlyZero(1.f/255.f)){
            UE_LOG(LogTemp,Display,TEXT("%s LOD0 vertex %u local %s T %s B %s N %s"),*Mesh->GetName(),i,
                *L.VertexBuffers.PositionVertexBuffer.VertexPosition(i).ToString(),*X.ToString(),*Y.ToString(),*Z.ToString());
            Errors++;
        }
    }
    return Errors;
}
}
// Keep the authored slab triangles in the conventional render LOD. Automatic
// reduction lifts individual board vertices above the actual bearing plane.
// The existing simple collision box and Nanite render path stay in use.
void PreserveRunnerFloorFallbacks(){
    for(int32 Id:{0,15}){
        const FString Name=FString::Printf(TEXT("SM_Architecture_%04d_%04d"),Id+1,Id);
        const FString Pkg=TEXT("/Game/HouseRunner/ApartmentMeshes/Architecture/")+Name;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Pkg+TEXT(".")+Name));
        if(!Mesh)throw std::runtime_error("Missing floor asset");
        if(Mesh->IsCompiling())FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
        const auto* Source=Mesh->GetMeshDescription(0);
        const auto Expected=Id==0?22908:43860;
        auto Settings=Mesh->GetNaniteSettings();
        if(!Settings.bEnabled || !Source || Source->Triangles().Num()!=Expected ||
           !Mesh->GetBodySetup() || Mesh->GetBodySetup()->AggGeom.BoxElems.Num()!=1 ||
           Mesh->GetBodySetup()->CollisionTraceFlag!=CTF_UseSimpleAsComplex)
            throw std::runtime_error("Unexpected floor source or support box");
        auto& Box=Mesh->GetBodySetup()->AggGeom.BoxElems[0];
        const double Top=Box.Center.Z+.5*Box.Z;
        const uint32 Old=Mesh->GetRenderData()->LODResources[0].GetNumTriangles();
        Settings.FallbackTarget=ENaniteFallbackTarget::PercentTriangles;
        Settings.FallbackPercentTriangles=1.f;
        Settings.FallbackRelativeError=0.f;
        Mesh->SetNaniteSettings(Settings);
        Mesh->Build(true);
        if(InspectRunnerBasis(Mesh))throw std::runtime_error("Invalid floor basis");
        const auto& Lod=Mesh->GetRenderData()->LODResources[0];
        const auto& Points=Lod.VertexBuffers.PositionVertexBuffer;
        float High=-MAX_flt;
        for(uint32 i=0;i<Points.GetNumVertices();++i)High=FMath::Max(High,Points.VertexPosition(i).Z);
        if(Lod.GetNumTriangles()!=uint32(Expected)||FMath::Abs(double(High)-Top)>.005 ||
           Mesh->GetBodySetup()->AggGeom.BoxElems.Num()!=1 ||
           Mesh->GetBodySetup()->CollisionTraceFlag!=CTF_UseSimpleAsComplex)
            throw std::runtime_error("Floor fallback exceeds support tolerance or differs in topology");
        const auto File=FPackageName::LongPackageNameToFilename(Pkg,FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;
        if(!UPackage::SavePackage(Mesh->GetOutermost(),Mesh,*File,Args))throw std::runtime_error("Floor save failed");
        UE_LOG(LogTemp,Display,TEXT("Floor %d fallback %u to %d faces, local top %.6f, slab %.6f"),Id,Old,Expected,High,Top);
    }
}
void RepairRunnerTangents(){
    for(int Id:{2364,2365}){
        const FString Name=FString::Printf(TEXT("SM_PlantCart_0445_%d"),Id);
        const FString Pkg=TEXT("/Game/HouseRunner/ApartmentMeshes/PlantCart/")+Name;
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*(Pkg+TEXT(".")+Name));
        if(!Mesh) throw std::runtime_error("Missing retired garment");
        const int Before=InspectRunnerBasis(Mesh);
        if(!Before){UE_LOG(LogTemp,Display,TEXT("%s already clean"),*Name);continue;}
        auto* D=Mesh->GetMeshDescription(0);
        if(!D)throw std::runtime_error("Retired mesh has no editable source");
        FStaticMeshAttributes Attr(*D);
        auto Pos=Attr.GetVertexPositions();
        auto Norm=Attr.GetVertexInstanceNormals();
        auto Tan=Attr.GetVertexInstanceTangents();
        auto Sign=Attr.GetVertexInstanceBinormalSigns();
        auto UV=Attr.GetVertexInstanceUVs();
        int Fixed=0;
        for(FTriangleID F:D->Triangles().GetElementIDs()){
            const auto C=D->GetTriangleVertexInstances(F);
            auto P=[&](int I){return FVector(Pos[D->GetVertexInstanceVertex(C[I])]);};
            const FVector E1=P(1)-P(0), E2=P(2)-P(0);
            const FVector2D A=FVector2D(UV.Get(C[1],0)-UV.Get(C[0],0)),B=FVector2D(UV.Get(C[2],0)-UV.Get(C[0],0));
            const double Det=A.X*B.Y-A.Y*B.X;
            for(auto V:C){
                FVector N(Norm[V]),T(Tan[V]);
                if(!N.ContainsNaN()&&!T.ContainsNaN()&&N.SizeSquared()>.9&&T.SizeSquared()>.9&&
                   FMath::Abs(N|T)<.002&&FMath::Abs(Sign[V])>.9)continue;
                N=N.GetSafeNormal(1.e-16,(E2^E1).GetSafeNormal(1.e-22,FVector::UpVector));
                const FVector U=FMath::Abs(Det)>1.e-18?(E1*B.Y-E2*A.Y)/Det:E1;
                const FVector W=FMath::Abs(Det)>1.e-18?(E2*A.X-E1*B.X)/Det:E2;
                T=(U-N*(N|U)).GetSafeNormal(1.e-20);
                if(T.IsNearlyZero())T=(W^N).GetSafeNormal(1.e-20);
                if(T.IsNearlyZero()){FVector Aux;N.FindBestAxisVectors(T,Aux);}
                Norm[V]=FVector3f(N);Tan[V]=FVector3f(T);Sign[V]=((N^T)|W)<0?-1.f:1.f;
                Fixed++;
            }
        }
        auto& S=Mesh->GetSourceModel(0).BuildSettings;
        UE_LOG(LogTemp,Display,TEXT("%s invalid compiled %d, corrected source corners %d, previous recompute %d, precision %d"),
               *Name,Before,Fixed,int(S.bRecomputeTangents),int(S.bUseHighPrecisionTangentBasis));
        S.bRecomputeTangents=false;
        S.bRecomputeNormals=false;
        S.bUseHighPrecisionTangentBasis=true;
        Mesh->CommitMeshDescription(0);
        Mesh->Build(true);
        if(InspectRunnerBasis(Mesh))throw std::runtime_error("Refusing to save invalid garment tangent frames");
        if(Mesh->GetRenderData()->LODResources[0].GetNumTriangles()!=(Id==2364?34822u:32688u))
            throw std::runtime_error("Unexpected garment topology");
        FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;
        const auto File=FPackageName::LongPackageNameToFilename(Pkg,FPackageName::GetAssetPackageExtension());
        if(!UPackage::SavePackage(Mesh->GetOutermost(),Mesh,*File,Args)) throw std::runtime_error("Tangent package save failed");
        UE_LOG(LogTemp,Display,TEXT("%s rebuilt, zero invalid tangent frames"),*Name);
    }
}
