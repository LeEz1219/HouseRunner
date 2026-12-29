#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshResources.h"
#include "PhysicsEngine/BodySetup.h"
#include <stdexcept>

// Read back the actual post-build UE LOD buffers. HasBadNTB reports at
// Display level in unattended runs, so a clean summary alone is inadequate.
void AuditRunnerContent(){
    FString Report=TEXT("mesh,lods,vertices,faces,nanite,uvs,bad_basis,bad_uv,no_material\n");
    int32 Failed=0,Count=0,Nanite=0;
    int64 Verts=0,Tris=0;
    TArray<FString> Files;
    const FString Folder=FPaths::ProjectContentDir()/TEXT("HouseRunner");
    IFileManager::Get().FindFilesRecursive(Files,*Folder,TEXT("SM_*.uasset"),true,false,true);
    Files.Sort();
    for(const FString& File:Files){
        FString Package;
        if(!FPackageName::TryConvertFilenameToLongPackageName(File,Package))throw std::runtime_error("Audit package error");
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+FPaths::GetBaseFilename(File)));
        if(!Mesh)throw std::runtime_error("Mesh missing");
        if(Mesh->IsCompiling())FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
        const auto* Render=Mesh->GetRenderData();
        if(!Render||Render->LODResources.IsEmpty())throw std::runtime_error("LOD missing");
        int32 Basis=0,Mapping=0,Vertices=0,Faces=0,Missing=0,UVCount=9;
        for(const FStaticMaterial& Slot:Mesh->GetStaticMaterials())if(!Slot.MaterialInterface)Missing++;
        for(const auto& LOD:Render->LODResources){
            const auto& Buffer=LOD.VertexBuffers.StaticMeshVertexBuffer;
            UVCount=FMath::Min(UVCount,int32(Buffer.GetNumTexCoords()));
            Faces+=LOD.GetNumTriangles();
            Vertices+=Buffer.GetNumVertices();
            for(uint32 I=0;I<Buffer.GetNumVertices();I++){
                const FVector3f X=Buffer.VertexTangentX(I),Y=Buffer.VertexTangentY(I);
                const FVector3f Z=Buffer.VertexTangentZ(I);
                if(X.ContainsNaN()||Y.ContainsNaN()||Z.ContainsNaN()||
                   X.IsNearlyZero(1.e-4f)||Y.IsNearlyZero(1.e-4f)||Z.IsNearlyZero(1.e-4f)||
                   (X-Z).IsNearlyZero(1.f/255.f))Basis++;
                for(uint32 Channel=0;Channel<Buffer.GetNumTexCoords();Channel++)
                    if(Buffer.GetVertexUV(I,Channel).ContainsNaN())Mapping++;
            }
        }
        if(Basis||Mapping||Missing||!Faces||!Vertices||!UVCount){
            ++Failed;UE_LOG(LogTemp,Error,TEXT("Audit: %s invalid basis %d, invalid UV %d, missing material %d"),*Package,Basis,Mapping,Missing);
        }
        const int IsNanite=Mesh->GetNaniteSettings().bEnabled?1:0;
        Report+=FString::Printf(TEXT("%s,%d,%d,%d,%d,%d,%d,%d,%d\n"),*Package,Render->LODResources.Num(),Vertices,Faces,IsNanite,UVCount,Basis,Mapping,Missing);
        Nanite+=IsNanite;Verts+=Vertices;Tris+=Faces;
        if(++Count%400==0){CollectGarbage(RF_NoFlags);UE_LOG(LogTemp,Display,TEXT("Verified %d static meshes."),Count);}
    }
    FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectDir()/TEXT("Verification/CompiledMeshes.csv")));
    UE_LOG(LogTemp,Display,TEXT("Final audit: %d meshes (%d Nanite), %lld LOD vertices, %lld triangles, %d failed."),Count,Nanite,Verts,Tris,Failed);
    if(Failed||Count<4990)throw std::runtime_error("Check CompiledMeshes.csv");
}
