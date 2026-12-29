// LOD 0 surface masks for the editable UE room. Only vertex alpha is painted.
// Units are source mm. A white channel leaves the original finish unchanged.
#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "MeshDescription.h"
#include "UObject/SavePackage.h"
#include <stdexcept>

namespace RunnerSurface {
struct FPane {
    FVector3f P,E,F,N,C;
    FBox3f Box{ForceInit};
    FPane(const FVector3f& A,const FVector3f& B,const FVector3f& D):
        P(A),E(B-A),F(D-A),N((F^E).GetSafeNormal()),C((A+B+D)/3.f) {
        Box+=P;Box+=B;Box+=D;
    }
    float Span(const FPane& T,float Best) const {
        // Intersect the centroid's normal line with the nearest opposed
        // glass triangle. Test both directions because winding varies.
        if((N|T.N)>-.55f||T.Box.ComputeSquaredDistanceToPoint(C)>Best*Best)return Best;
        const FVector3f H=N^T.F;
        const float Det=T.E|H;
        if(FMath::Abs(Det)<1.e-7f)return Best;
        const FVector3f D=C-T.P;
        const float U=(D|H)/Det;
        if(U<-.00001f||U>1.00001f)return Best;
        const FVector3f Q=D^T.E;
        const float V=(N|Q)/Det;
        if(V<-.00001f||U+V>1.00001f)return Best;
        const float Dist=FMath::Abs((T.F|Q)/Det);
        return Dist>.38f?FMath::Min(Best,Dist):Best;
    }
};
struct FHit {float Sum=0;int Count=0;};
struct FCorner {FVector3f First;float Turn=0;};
bool Handled(int G){
    return G==252||G==321||G==373||G==434||G==435||G==631||G==632||
           G==645||G==647||G==648||(G>=668&&G<=673)||G==909||G==910;
}

bool Paint(UStaticMesh* Mesh,int Group,FString& Report){
    if(Mesh->IsCompiling())FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
    auto* D=Mesh->GetMeshDescription(0);
    if(!D)throw std::runtime_error("Missing editable surface");
    FStaticMeshAttributes Attr(*D);
    auto Pos=Attr.GetVertexPositions();auto Color=Attr.GetVertexInstanceColors();
    auto Slot=Attr.GetPolygonGroupMaterialSlotNames();
    auto P=[&](FVertexInstanceID V){return Pos[D->GetVertexInstanceVertex(V)];};
    auto Key=[](FVector3f A){return FIntVector(FMath::RoundToInt(100*A.X),FMath::RoundToInt(100*A.Y),FMath::RoundToInt(100*A.Z));};
    TArray<FPane> Panes;
    TArray<FTriangleID> Glass,Wood;
    TMap<FIntVector,FCorner> Corners;
    TMap<FIntVector,FHit> Depth;
    for(auto F:D->Triangles().GetElementIDs()){
        const FName Finish=Slot[D->GetTrianglePolygonGroup(F)];
        const auto Vs=D->GetTriangleVertexInstances(F);
        const FPane Tri(P(Vs[0]),P(Vs[1]),P(Vs[2]));
        if(Finish==TEXT("Finish_06")){
            Glass.Add(F);Panes.Add(Tri);
        }else if(Handled(Group)&&(Finish==TEXT("Finish_03")||Finish==TEXT("Finish_05"))){
            Wood.Add(F);
            for(auto V:Vs){
                auto K=Key(P(V));
                if(auto* Point=Corners.Find(K)){
                    const float A=1-FMath::Abs(Tri.N|Point->First);
                    Point->Turn=FMath::Max(Point->Turn,A);
                }else Corners.Add(K,FCorner{Tri.N,0});
            }
        }
    }
    int Rays=0;float Lo=12.f,Hi=0;
    // Limit the quadratic worst case on custom high resolution meshes.
    // Spatially bin triangles by the dominant span of the surface.
    FBox3f All(ForceInit);
    for(const auto& Tri:Panes)All+=Tri.Box;
    const int Axis=Panes.IsEmpty()?0:All.GetSize().GetMax()==All.GetSize().X?0:All.GetSize().Y>=All.GetSize().Z?1:2;
    TArray<int32> Cells[64];
    auto Cell=[&](float X){return FMath::Clamp(int((X-All.Min[Axis])*64/FMath::Max(All.GetSize()[Axis],.01f)),0,63);};
    for(int i=0;i<Panes.Num();i++){
        const auto& Box=Panes[i].Box;
        for(int k=Cell(Box.Min[Axis]);k<=Cell(Box.Max[Axis]);k++)Cells[k].Add(i);
    }
    for(int i=0;i<Panes.Num();i++){
        const auto& T=Panes[i];
        float Dist=12.01f;
        const float R=Dist*FMath::Abs(T.N[Axis]);
        for(int k=Cell(T.C[Axis]-R);k<=Cell(T.C[Axis]+R);k++)
            for(int j:Cells[k])if(j!=i)Dist=T.Span(Panes[j],Dist);
        if(Dist>12.f)continue;
        Lo=FMath::Min(Lo,Dist);Hi=FMath::Max(Hi,Dist);Rays++;
        for(auto V:D->GetTriangleVertexInstances(Glass[i])){
            auto& S=Depth.FindOrAdd(Key(P(V)));S.Sum+=Dist;S.Count++;
        }
    }
    int Glazed=0,Patina=0;
    for(auto F:Glass)for(auto V:D->GetTriangleVertexInstances(F)){
        const auto* H=Depth.Find(Key(P(V)));
        if(H){
            Color[V].W=H->Sum/(12.5f*H->Count);
            Glazed++;
        }
    }
    for(auto F:Wood)for(auto V:D->GetTriangleVertexInstances(F)){
        const FVector3f A=P(V);
        const float Turn=Corners.FindChecked(Key(A)).Turn;
        // Fine exposed edges and polished handles. Do not age the centre
        // of a wide board through interpolation across its two triangles.
        const bool IsMetal=Slot[D->GetTrianglePolygonGroup(F)]==TEXT("Finish_05");
        const float Knuckle=.5f+.5f*FMath::PerlinNoise3D(FVector(A)*.068+FVector(Group,3,17));
        const float Scuff=.5f+.5f*FMath::Sin(A.X*.371f+A.Y*.71f+A.Z*.91f);
        float Wear=FMath::Clamp(Turn*2.8f,0.f,1.f)*Knuckle*(.043f+.16f*Scuff);
        if(IsMetal)Wear=Wear*.22f+Knuckle*.057f;
        if(Wear>.002f){Color[V].W=1.f-Wear;Patina++;}
    }
    if(!Glazed&&!Patina)return false;
    // Auto simplification can collapse the tangent frame on small polished
    // seams (observed on the segmented desk). Preserve the painted topology
    // in collision and the CPU fracture source as well as the Nanite draw.
    auto Nanite=Mesh->GetNaniteSettings();
    if(Nanite.bEnabled){
        Nanite.FallbackTarget=ENaniteFallbackTarget::PercentTriangles;
        Nanite.FallbackPercentTriangles=1.f;
        Nanite.FallbackRelativeError=0.f;
        Mesh->SetNaniteSettings(Nanite);
    }
    Mesh->CommitMeshDescription(0);
    Mesh->Build(true);
    FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
    const auto File=FPackageName::LongPackageNameToFilename(Mesh->GetOutermost()->GetName(),FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;
    if(!UPackage::SavePackage(Mesh->GetOutermost(),Mesh,*File,Args))throw std::runtime_error("Surface package save failed");
    Report+=FString::Printf(TEXT("%s,%d,%d,%d,%d,%.4f,%.4f,%d\n"),*Mesh->GetName(),Group,Panes.Num(),Rays,Glazed,Rays?Lo:0.f,Hi,Patina);
    return true;
}
}
void BuildRunnerSurfaces(const FString& Params){
    using namespace RunnerSurface;
    TArray<FString> Rows,Profiles;
    const FString Folder=FPaths::ProjectDir()/TEXT("Verification");
    if(!FFileHelper::LoadFileToStringArray(Rows,*(Folder/TEXT("Apartment.csv")))||
       !FFileHelper::LoadFileToStringArray(Profiles,*(Folder/TEXT("Pieces.csv")))||
       Rows.Num()!=4839||Profiles.Num()!=Rows.Num())throw std::runtime_error("Apartment inventory mismatch");
    FString Report=TEXT("mesh,group,glassFaces,opposedHits,glassCorners,minMM,maxMM,agedCorners\n");
    int First=0,Last=Rows.Num()-2;
    FParse::Value(*Params,TEXT("First="),First);
    FParse::Value(*Params,TEXT("Last="),Last);
    if(First<0||First>Last||Last>=Rows.Num()-1)throw std::runtime_error("Invalid surface range");
    int Saved=0;
    for(int i=1;i<Rows.Num();i++){
        if(i-1<First||i-1>Last)continue;
        TArray<FString> Data,Details;
        Rows[i].ParseIntoArray(Data,TEXT(","),false);
        Profiles[i].ParseIntoArray(Details,TEXT(","),false);
        if(Data.Num()!=8||Details.Num()<11||FCString::Atoi(*Data[0])!=i-1||Details[0]!=Data[0])throw std::runtime_error("Bad surface index");
        const int G=FCString::Atoi(*Data[1]);
        const bool Glass=(TEXT(":")+Details[10]+TEXT(":")).Contains(TEXT(":6:"));
        if(G==255||G==256||G==651||(!Handled(G)&&!Glass))continue;
        const auto Path=Data[7]+TEXT(".")+FPackageName::GetLongPackageAssetName(Data[7]);
        UStaticMesh* M=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!M) throw std::runtime_error("Bad surface path");
        if(Paint(M,G,Report)){
            if(++Saved%75==0){UE_LOG(LogTemp,Display,TEXT("Surface masks %d"),Saved);CollectGarbage(RF_NoFlags);}
        }
    }
    if(!FFileHelper::SaveStringToFile(Report,*(Folder/TEXT("Fidelity/Surfaces.csv"))))throw std::runtime_error("Surface report failed");
    UE_LOG(LogTemp,Display,TEXT("Editable glass and wear masks on %d meshes"),Saved);
}
