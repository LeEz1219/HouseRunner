#include "CoreMinimal.h"
#include "RunnerCharacterGeometry.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/Csv/CsvParser.h"
#include <stdexcept>

namespace {
using namespace Runner;
using namespace Runner::Rig;

struct FPoint {
    FVector Position,Normal,Tangent;
    FVector2D UV;
    FColor Pigment;
    int32 Joint;
    float Roughness,Metal;
};
struct FDetailCounts {
    int32 Plates=0,Brushes=0,Sockets=0,Curls=0,ExtraFaces=0;
    FDetailCounts operator+(const FDetailCounts& B)const{
        return {Plates+B.Plates,Brushes+B.Brushes,Sockets+B.Sockets,Curls+B.Curls,ExtraFaces+B.ExtraFaces};
    }
};
struct FModel {
    FDetailCounts Details;
    TArray<FPoint> Vertices;
    TArray<int32> Indices;
    void Triangle(int32 I,int32 J,int32 K) {
        const FPoint& A=Vertices[I]; const FPoint& B=Vertices[J]; const FPoint& C=Vertices[K];
        const FVector Face=(B.Position-A.Position)^(C.Position-A.Position);
        if(Face.SizeSquared()<1.e-21)return;
        if((Face|(A.Normal+B.Normal+C.Normal))>0)Swap(J,K);
        Indices.Add(I);Indices.Add(J);Indices.Add(K);
    }
};

// These are the recovered Blender meshes. Reuse their polygon connectivity
// and averaged corner normals, splitting only the longitude seam and poles.
// The larger anatomy gets a curved refinement between the imported samples.
struct FStudioProfile {
    TArray<FPartVertex> Points;
    TArray<int32> Faces;

    void Load(FMemoryReader& Archive) {
        uint32 Nv=0,Ni=0;
        Archive<<Nv<<Ni;
        if(Nv!=222||Ni!=1320)throw std::runtime_error("Unexpected Blender hero topology");
        TArray<FPartVertex> Raw;
        for(int32 I=0;I<222;++I){
            float Row[6];
            Archive.Serialize(Row,sizeof(Row));
            if(Archive.IsError())throw std::runtime_error("Incomplete Blender profile");
            const FVector P(Row[0],Row[1],Row[2]);
            const FVector N=FVector(Row[3],Row[4],Row[5]).GetSafeNormal(1.e-16);
            if(P.ContainsNaN()||N.ContainsNaN()||N.IsNearlyZero())throw std::runtime_error("Invalid profile point");
            const int32 Band=I==0?0:I==221?12:1+(I-1)/20;
            const int32 Col=I>0&&I<221?(I-1)%20:0;
            Raw.Add(FPartVertex{P,N,FVector::ZeroVector,{Col/20.,Band/12.}});
        }
        TMap<int32,int32> Seam;
        auto Corner=[&](int32 Id,double U) {
            const int32 Key=Id*64+FMath::RoundToInt(U*40.);
            if(const auto* Found=Seam.Find(Key))return *Found;
            FPartVertex P=Raw[Id];
            P.UV.X=U;
            const double Angle=U*UE_TWO_PI;
            FVector T(-FMath::Sin(Angle),-FMath::Cos(Angle),0);
            if(Id!=0&&Id!=221){
                const int32 Start=1+20*((Id-1)/20);
                T=Raw[Start+(Id-Start+1)%20].Point-Raw[Start+(Id-Start+19)%20].Point;
            }
            P.Tangent=(T-P.Normal*(T|P.Normal)).GetSafeNormal(1.e-16);
            const int32 Index=Points.Add(P);
            Seam.Add(Key,Index);
            return Index;
        };
        for(uint32 I=0;I<Ni;I+=3){
            int32 Triangle[3];
            Archive.Serialize(Triangle,sizeof(Triangle));
            if(Archive.IsError())throw std::runtime_error("Incomplete Blender profile topology");
            double U[3]={};
            double Min=1.,Max=0.;
            int32 Pole=-1;
            for(int32 K=0;K<3;++K){
                const int32 Id=Triangle[K];
                if(!Raw.IsValidIndex(Id))throw std::runtime_error("Invalid Blender mesh index");
                if(Id==0||Id==221){Pole=K;continue;}
                U[K]=Raw[Id].UV.X;
                Min=FMath::Min(Min,U[K]);Max=FMath::Max(Max,U[K]);
            }
            if(Max-Min>.5)for(double& X:U)if(X<.5)X+=1.;
            if(Pole>=0)U[Pole]=.5*(U[(Pole+1)%3]+U[(Pole+2)%3]);
            for(int32 K=0;K<3;++K)Faces.Add(Corner(Triangle[K],U[K]));
        }
    }
    void Refine(const FStudioProfile& Coarse) {
        Points=Coarse.Points;
        TMap<uint64,int32> Split;
        auto Mid=[&](int32 A,int32 B){
            const uint64 Key=(uint64(FMath::Min(A,B))<<32)|uint64(FMath::Max(A,B));
            if(const int32* Found=Split.Find(Key))return *Found;
            const auto& P=Coarse.Points[A];
            const auto& Q=Coarse.Points[B];
            const FVector Edge=Q.Point-P.Point;
            const FVector Center=(P.Point+Q.Point)*.5;
            const FVector Smooth=(Q.Normal*(Q.Normal|Edge)-P.Normal*(P.Normal|Edge))*.125;
            const FVector N=(P.Normal+Q.Normal).GetSafeNormal(1.e-16,P.Normal);
            const FVector T=(P.Tangent+Q.Tangent).GetSafeNormal(1.e-16,P.Tangent);
            const int32 Index=Points.Add(FPartVertex{Center+Smooth,N,T,(P.UV+Q.UV)*.5});
            Split.Add(Key,Index);
            return Index;
        };
        for(int32 I=0;I<Coarse.Faces.Num();I+=3){
            const int32 A=Coarse.Faces[I],B=Coarse.Faces[I+1],C=Coarse.Faces[I+2];
            const int32 AB=Mid(A,B),BC=Mid(B,C),CA=Mid(C,A);
            Faces.Append({A,AB,CA,AB,B,BC,CA,BC,C,AB,BC,CA});
        }
    }
};

struct FHeroWorkshop {
    FStudioProfile Meshes[14],Detailed[14];
    TArray<int32> Slots[FirstAnimal];
    TArray<FRunnerJoint> Accessories[FirstAnimal];
    TMap<int32,FName> ObjectNames[CharacterCount];
    explicit FHeroWorkshop(const FString& Path) {
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()<12||
           FMemory::Memcmp(Bytes.GetData(),"HRPROF01",8)!=0)
            throw std::runtime_error("Missing recovered Blender profiles");
        FMemoryReader Reader(Bytes,true);
        Reader.Seek(8);
        int32 Count=0;
        Reader<<Count;
        if(Count!=14)throw std::runtime_error("Unexpected number of Blender profile meshes");
        for(int32 I=0;I<Count;++I){
            Meshes[I].Load(Reader);
            Detailed[I].Refine(Meshes[I]);
        }
        Reader<<Count;
        if(Count!=FirstAnimal)throw std::runtime_error("Unexpected number of hero part assignments");
        int32 Total=0;
        for(auto& Parts:Slots){
            int32 Num=0;
            Reader<<Num;
            if(Num<=0||Num>1024)throw std::runtime_error("Invalid hero part count");
            Parts.SetNum(Num);
            Reader.Serialize(Parts.GetData(),Num*sizeof(int32));
            for(int32 Model:Parts)if(Model<0||Model>=14)throw std::runtime_error("Invalid hero profile slot");
            Total+=Num;
        }
        if(Reader.IsError()||Reader.Tell()!=Bytes.Num())throw std::runtime_error("Unexpected hero profile length");
        UE_LOG(LogTemp,Display,TEXT("Blender workshop: 14 profile meshes, %d heroes, %d neutral part assignments"),Count,Total);
        LoadAccessories(FPaths::GetPath(Path)/TEXT("hero_extras.bin"));
        FString Catalog;
        if(!FFileHelper::LoadFileToString(Catalog,*(FPaths::ProjectDir()/TEXT("Verification/Blend/Objects.csv"))))
            throw std::runtime_error("Missing recovered Blender object names");
        FCsvParser Parse(MoveTemp(Catalog));
        for(const auto& Row:Parse.GetRows()){
            if(Row.Num()<12||FCString::Strcmp(Row[4],TEXT("Mesh")))continue;
            const int32 Id=FCString::Atoi(Row[0]);
            if(Id<0||Id>=CharacterCount)continue;
            const int32 Slot=*Row[10]?1024+FCString::Atoi(Row[10]):FCString::Atoi(Row[9]);
            const int32 Shape=Id<FirstAnimal?FCString::Atoi(Row[11])/2:0;
            ObjectNames[Id].Add(8*Slot+Shape,FName(Row[3]));
        }
    }
    void LoadAccessories(const FString& Path){
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()<12||
           FMemory::Memcmp(Bytes.GetData(),"HREXTR01",8)!=0)
            throw std::runtime_error("Missing recovered Blender accessories");
        FMemoryReader Reader(Bytes,true);
        Reader.Seek(8);
        int32 Count=0;
        Reader<<Count;
        if(Count!=FirstAnimal)throw std::runtime_error("Invalid hero accessory directory");
        int32 Total=0;
        for(int32 Id=0;Id<Count;++Id){
            int32 Num=0;
            Reader<<Num;
            if(Num<=0||Num>1024)throw std::runtime_error("Invalid hero accessory count");
            for(int32 K=0;K<Num;++K){
                uint32 Address=0,Model=0,Frame=0;
                float Key[14];
                Reader<<Address<<Model;
                Reader.Serialize(Key,sizeof(Key));
                Reader<<Frame;
                const bool Ornament=(Address&0x80000000u)!=0;
                const int32 Slot=int32(Address&0x7fffffffu);
                if(Reader.IsError()||Slot>=1024||Model>=14||Frame<1||Frame>120)
                    throw std::runtime_error("Invalid hero accessory key");
                FRunnerJoint J;
                J.Center={Key[0],Key[1],Key[2]};
                const FQuat Q=FQuat(Key[3],Key[4],Key[5],Key[6]).GetNormalized();
                J.X=Q.GetAxisX()*Key[7];J.Y=Q.GetAxisY()*Key[8];J.Z=Q.GetAxisZ()*Key[9];
                J.Pigment=FLinearColor(Key[10],Key[11],Key[12]);
                J.Coat=8.f*float(Model/2)+Key[13];
                J.MotionSlot=Slot+(Ornament?1024:0);
                Accessories[Id].Add(J);
                Slots[Id].Add(int32(Model));
                ++Total;
            }
        }
        if(Reader.IsError()||Reader.Tell()!=Bytes.Num())throw std::runtime_error("Incomplete Blender accessories");
        UE_LOG(LogTemp,Display,TEXT("Blender workshop: %d deployed and ornament parts"),Total);
    }
};

bool MetallicHero(int Id) {return Id==1||Id==5||Id==7||Id==10||Id==11||(Id>=15&&Id<=17);}
#include "RunnerCharacterSculpt.inl"
void SculptHero(FModel& Out,const URunnerRigData& Data,int Id,const FHeroWorkshop& Workshop,int32 First,int32 End) {
    if(Workshop.Slots[Id].Num()!=Data.BindPose.Num())throw std::runtime_error("Blender and live hero part counts differ");
    for(int32 I=First;I<End;++I) {
        const FRunnerJoint& J=Data.BindPose[I];
        const int32 Base=Out.Vertices.Num();
        const int32 FirstFace=Out.Indices.Num();
        const float F=Finish(J.Coat);
        const FColor Paint=Color(J.Pigment,HeroGlow(J.Coat));
        const float Rough=F>1.f?.26f:FMath::Clamp(F,.15f,.86f);
        const float Metal=F>1.f?.08f:MetallicHero(Id)?.63f:(Rough<.26f?.24f:.04f);
        const FRunnerJoint Normal=InverseTranspose(J);
        const double Radius=FMath::Max3(J.X.Size(),J.Y.Size(),J.Z.Size());
        const int32 Slot=Workshop.Slots[Id][I];
        const auto& Shape=Radius>1.1?Workshop.Detailed[Slot]:Workshop.Meshes[Slot];
        for(const FPartVertex& A:Shape.Points){
            FVector N=Direction(Normal,A.Normal).GetSafeNormal(1.e-16);
            FVector T=Direction(J,A.Tangent).GetSafeNormal(1.e-16);
            Out.Vertices.Add(FPoint{Position(J,A.Point),N,T,A.UV,Paint,I,Rough,Metal});
        }
        for(int32 K=0;K<Shape.Faces.Num();K+=3)
            Out.Triangle(Base+Shape.Faces[K],Base+Shape.Faces[K+1],Base+Shape.Faces[K+2]);
        const int32 DetailStart=Out.Indices.Num();
        const int32 EndProfile=Out.Vertices.Num();
        SculptHeroSurface(Out,Base,FirstFace,J,Id,I,Radius);
        FamilyDetail(Out,Base,EndProfile,J,Id,Radius,I);
        Out.Details.ExtraFaces+=(Out.Indices.Num()-DetailStart)/3;
    }
}

void SculptCreature(FModel& Out,const URunnerRigData& Data,const CharacterSource& Source) {
    const bool Horror=Source.Id>=FirstScare;
    const int Id=Source.Id-FirstAnimal;
    const bool Fur=Id==14||Id==16||Id==17||Id==19||Id==26||(Id>=34&&Id<=36)||Id==38||Id==39;
    const float Rough=Horror?.49f:Fur?.76f:(Id==30||Id==31)?.235f:.41f;
    FBox Box(ForceInit);
    TArray<FPoint> Base;
    TArray<FRunnerJoint> Normals;
    for(const auto& J:Data.BindPose)Normals.Add(InverseTranspose(J));
    Base.Reserve(int32(Source.Points.size()));
    for(const auto& In:Source.Points){
        const int Bone=In.Joint;
        const FVector P=Position(Data.BindPose[Bone],V(In.Position));
        const FVector N=Direction(Normals[Bone],V(In.Normal)).GetSafeNormal(1.e-16,FVector::UpVector);
        const auto& C=In.Color;
        const FColor Paint=Color({C[0],C[1],C[2]},In.Emission);
        const float SurfaceRough=FMath::Max3(C[0],C[1],C[2])<.08f?.19f:Rough;
        Base.Add(FPoint{P,N,FVector::ZeroVector,{},Paint,Bone,SurfaceRough,.02f});
        Box+=P;
    }

    // Shallow PN interpolation adds curved silhouettes between authored
    // normals. A shared edge cache keeps joints and hard boundaries intact.
    TMap<uint64,int32> EdgePts;
    auto Midpoint=[&](int32 A,int32 B) {
        const uint64 Key=(uint64(FMath::Min(A,B))<<32)|uint64(FMath::Max(A,B));
        if(const int32* Found=EdgePts.Find(Key))return *Found;
        const auto& X=Base[A];const auto& Y=Base[B];
        FPoint P=X;
        const FVector Delta=Y.Position-X.Position;
        P.Position=(X.Position+Y.Position)*.5;
        if((X.Normal|Y.Normal)>.45 && X.Joint==Y.Joint)
            P.Position+=(Y.Normal*(Y.Normal|Delta)-X.Normal*(X.Normal|Delta))*.125;
        P.Normal=(X.Normal+Y.Normal).GetSafeNormal(1.e-16,X.Normal);
        P.Pigment=FColor((uint32(X.Pigment.R)+Y.Pigment.R)/2,(uint32(X.Pigment.G)+Y.Pigment.G)/2,
                         (uint32(X.Pigment.B)+Y.Pigment.B)/2,(uint32(X.Pigment.A)+Y.Pigment.A)/2);
        const int32 Index=Base.Add(P);EdgePts.Add(Key,Index);return Index;
    };
    // Box seams split only where the dominant surface axis changes. UV0
    // carries the PBR grain, UV1 the rigid joint, UV2 the surface finish.
    TMap<int32,int32> Chart;
    const double Span=FMath::Max(Box.GetSize().GetMax(),.00001);
    auto Project=[&](int32 Index,int32 Axis){
        const int32 Key=Index*3+Axis;
        if(const int32* Found=Chart.Find(Key))return *Found;
        FPoint P=Base[Index];
        const int U=(Axis+1)%3,VAxis=(Axis+2)%3;
        const FVector Local=(P.Position-Box.GetCenter())/Span;
        P.UV={.5+Local[U],.5+Local[VAxis]};
        FVector Ref=FVector::ZeroVector;Ref[U]=1;
        P.Tangent=(Ref-P.Normal*(P.Normal|Ref)).GetSafeNormal(1.e-16);
        if(P.Tangent.IsNearlyZero()){FVector Other;P.Normal.FindBestAxisVectors(P.Tangent,Other);}
        const int32 NewIndex=Out.Vertices.Add(P);Chart.Add(Key,NewIndex);return NewIndex;
    };
    for(size_t I=0;I<Source.Indices.size();I+=3) {
        const int32 A=Source.Indices[I],B=Source.Indices[I+1],C=Source.Indices[I+2];
        const FVector N=((Base[B].Position-Base[A].Position)^(Base[C].Position-Base[A].Position)).GetAbs();
        const int Axis=N.X>N.Y?(N.X>N.Z?0:2):(N.Y>N.Z?1:2);
        const int A0=Project(A,Axis),B0=Project(B,Axis),C0=Project(C,Axis);
        if(Base[A].Joint!=Base[B].Joint || Base[B].Joint!=Base[C].Joint){
            Out.Triangle(A0,B0,C0);continue;
        }
        const int AB=Project(Midpoint(A,B),Axis),BC=Project(Midpoint(B,C),Axis),CA=Project(Midpoint(C,A),Axis);
        Out.Triangle(A0,AB,CA);Out.Triangle(AB,B0,BC);Out.Triangle(CA,BC,C0);Out.Triangle(AB,BC,CA);
    }
    const int32 DetailStart=Out.Indices.Num();
    SculptCreatureSurface(Out,Data,Source.Id,Span);
    Out.Details.ExtraFaces+=(Out.Indices.Num()-DetailStart)/3;
}

template<class T>
T* NewAsset(const FString& Path) {
    UPackage* PackageObject=CreatePackage(*Path);
    PackageObject->FullyLoad();
    const FName AssetName(*FPackageName::GetLongPackageAssetName(Path));
    return NewObject<T>(PackageObject,AssetName,RF_Public|RF_Standalone|RF_Transactional);
}

const TCHAR* EnhancementClass(int Id) {
    if(Id==99)return TEXT("Coffer fittings");
    if(Id==102)return TEXT("Orrery vanes");
    if(Id>=FirstScare)return Id<83?TEXT("Spectral filaments"):Id<93?TEXT("Corroded sutures"):TEXT("Abyssal shell");
    if(Id>=FirstAnimal){
        switch(Id-FirstAnimal){
            case 16:case 17:case 19:case 38:case 39:return TEXT("Mammal guard coat");
            case 18:return TEXT("Reptile scales");
            case 30:case 31:return TEXT("Mantle nodules");
            case 14:case 35:case 36:return TEXT("Wing fringe and down");
            case 6:case 8:case 26:case 34:return TEXT("Bristled carapace");
            default:return TEXT("Chitin plates");
        }
    }
    if(MetallicHero(Id))return Id==5||Id>=15?TEXT("War marine fittings"):TEXT("Machined alloy panels");
    if(Id>=29)return TEXT("Pet guard coat");
    if(Id>=25)return TEXT("Ectoplasmic tendrils");
    if(Id>=21)return TEXT("Luminous crest plates");
    if(Id>=18||Id==6)return TEXT("Tentacle suckers");
    if(Id>=12||Id==4)return TEXT("Feather relief");
    return TEXT("Kaiju scutes");
}
void SaveAsset(UObject* Asset) {
    FAssetRegistryModule::AssetCreated(Asset);
    UPackage* Outer=Asset->GetOutermost();
    Outer->MarkPackageDirty();
    const FString File=FPackageName::LongPackageNameToFilename(Outer->GetName(),FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    Args.SaveFlags=SAVE_NoError;
    if(!UPackage::SavePackage(Outer,Asset,*File,Args))
        throw std::runtime_error("Unable to save character package");
}

void CommitModel(UStaticMesh& Mesh,const FModel& Model,UMaterialInterface* Material) {
    FMeshDescription Desc;
    FStaticMeshAttributes Attr(Desc);
    Attr.Register();
    auto Tex=Attr.GetVertexInstanceUVs();Tex.SetNumChannels(3);
    auto Points=Attr.GetVertexPositions();auto Normal=Attr.GetVertexInstanceNormals();
    auto Tangent=Attr.GetVertexInstanceTangents();auto Sign=Attr.GetVertexInstanceBinormalSigns();
    auto Colors=Attr.GetVertexInstanceColors();
    const FName Slot(TEXT("Pigment"));
    const FPolygonGroupID Group=Desc.CreatePolygonGroup();
    Attr.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    Desc.ReserveNewVertices(Model.Vertices.Num());
    Desc.ReserveNewVertexInstances(Model.Vertices.Num());
    Desc.ReserveNewTriangles(Model.Indices.Num()/3);
    Desc.ReserveNewPolygons(Model.Indices.Num()/3);
    Desc.ReserveNewEdges(Model.Indices.Num()/2);
    TArray<FVertexInstanceID> Instances;
    Instances.Reserve(Model.Vertices.Num());
    for(const FPoint& P:Model.Vertices){
        const auto Vertex=Desc.CreateVertex();
        Points[Vertex]=FVector3f(P.Position);
        const auto Instance=Desc.CreateVertexInstance(Vertex);
        Instances.Add(Instance);
        Normal[Instance]=FVector3f(P.Normal);
        Tangent[Instance]=FVector3f(P.Tangent);
        Sign[Instance]=-1.f;
        const FLinearColor C=FLinearColor::FromSRGBColor(P.Pigment);
        Colors[Instance]=FVector4f(C.R,C.G,C.B,C.A);
        Tex.Set(Instance,0,FVector2f(P.UV));
        Tex.Set(Instance,1,FVector2f(float(P.Joint),0));
        Tex.Set(Instance,2,FVector2f(P.Roughness,P.Metal));
    }
    for(int32 I=0;I<Model.Indices.Num();I+=3){
        FVertexInstanceID Corners[]={Instances[Model.Indices[I]],Instances[Model.Indices[I+1]],Instances[Model.Indices[I+2]]};
        Desc.CreateTriangle(Group,Corners);
    }
    Mesh.GetStaticMaterials().Emplace(Material,Slot,Slot);
    Mesh.bAllowCPUAccess=true;
    Mesh.SetLightMapCoordinateIndex(0);
    Mesh.SetNumSourceModels(1);
    auto& Build=Mesh.GetSourceModel(0).BuildSettings;
    Build.bGenerateLightmapUVs=false;
    Build.bRecomputeNormals=false;
    Build.bRecomputeTangents=false;
    Build.bRemoveDegenerates=false;
    Build.DistanceFieldResolutionScale=0;
    UStaticMesh::FBuildMeshDescriptionsParams Options;
    Options.bFastBuild=true;Options.bAllowCpuAccess=true;
    Options.PerLODOverrides.SetNum(1);
    Options.PerLODOverrides[0].bUseFullPrecisionUVs=true;
    Options.PerLODOverrides[0].bUseHighPrecisionTangentBasis=true;
    if(!Mesh.BuildFromMeshDescriptions({&Desc},Options))throw std::runtime_error("Invalid character mesh");
}
}

void BuildRunnerCharacters() {
    using namespace Runner;
    const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("RunnerData"));
    const auto Models=ReadCharacterSources(TCHAR_TO_UTF8(*Directory));
    const FHeroWorkshop Workshop(Directory/TEXT("assets/hero_profiles.bin"));
    auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HouseRunner/Materials/MI_Character.MI_Character"));
    if(!Mat)throw std::runtime_error("Generate MI_Character before character packages");
    const bool Force=FParse::Param(FCommandLine::Get(),TEXT("ForceCharacters"));
    FString Manifest=TEXT("id,name,family,main_mesh,accessory_mesh,main_vertices,main_triangles,accessory_vertices,accessory_triangles,bind_slots,motion_samples,raised_plates,tapered_fibres,ring_fittings,curved_strands,detail_triangles\n");
    int32 AuthoredCount=0;
    for(const auto& Model:Models){
        const int Id=Model.Id;
        const FString MeshPath=Rig::Package(Id,TEXT("SM"));
        const FString DataPath=Rig::Package(Id,TEXT("DA"));
        const FString ExtraPath=MeshPath+TEXT("_Accessories");
        if(!Force && FPackageName::DoesPackageExist(DataPath)&&FPackageName::DoesPackageExist(MeshPath)&&
           (Id>=FirstAnimal||FPackageName::DoesPackageExist(ExtraPath)))continue;
        auto* RigData=NewAsset<URunnerRigData>(DataPath);
        RigData->DisplayName=Rig::Name(Id);
        RigData->FramesPerClip=Model.FramesPerClip;
        for(const auto& J:Model.Bind)RigData->BindPose.Add(Rig::Joint(J));
        const int32 BodyCount=RigData->BindPose.Num();
        if(Id<FirstAnimal){
            for(int32 I=0;I<BodyCount;++I)RigData->BindPose[I].MotionSlot=I;
            RigData->BindPose.Append(Workshop.Accessories[Id]);
        }
        RigData->JointOffsets.Init(FTransform::Identity,RigData->BindPose.Num());
        for(int32 I=0;I<RigData->BindPose.Num();++I){
            auto& J=RigData->BindPose[I];
            const int32 Slot=Id<FirstAnimal?J.MotionSlot:I;
            const int32 Key=8*Slot+(Id<FirstAnimal?Profile(J.Coat):0);
            J.Label=Workshop.ObjectNames[Id].FindRef(Key);
            if(J.Label.IsNone())J.Label=FName(*FString::Printf(TEXT("Joint %d"),I));
        }
        for(const auto& J:Model.Keys)RigData->Samples.Add(Rig::Joint(J));
        if(Id>=FirstScare)RigData->Clips.Add(FName(TEXT("Apparition")));
        else if(Id>=FirstAnimal)for(const TCHAR* Clip:{TEXT("Rest"),TEXT("Patrol"),TEXT("Alert"),TEXT("Chase"),TEXT("Attack"),TEXT("Hurt")})
            RigData->Clips.Add(FName(Clip));
        FModel Geometry;
        int32 ExtraVertices=0,ExtraTriangles=0;
        FDetailCounts ExtraDetail;
        if(Id<FirstAnimal){
            SculptHero(Geometry,*RigData,Id,Workshop,0,BodyCount);
            FModel Extras;
            SculptHero(Extras,*RigData,Id,Workshop,BodyCount,RigData->BindPose.Num());
            ExtraVertices=Extras.Vertices.Num();ExtraTriangles=Extras.Indices.Num()/3;
            ExtraDetail=Extras.Details;
            auto* AccessoryAsset=NewAsset<UStaticMesh>(ExtraPath);
            CommitModel(*AccessoryAsset,Extras,Mat);
            RigData->Accessories=AccessoryAsset;
            SaveAsset(AccessoryAsset);
            UE_LOG(LogTemp,Display,TEXT("Accessories %02d: %d vertices, %d faces, %d joints"),
                Id,Extras.Vertices.Num(),Extras.Indices.Num()/3,RigData->BindPose.Num()-BodyCount);
        }
        else SculptCreature(Geometry,*RigData,Model);
        auto* Mesh=NewAsset<UStaticMesh>(MeshPath);
        CommitModel(*Mesh,Geometry,Mat);
        RigData->Mesh=Mesh;
        SaveAsset(Mesh);SaveAsset(RigData);
        const FDetailCounts Detail=Geometry.Details+ExtraDetail;
        Manifest+=FString::Printf(TEXT("%d,\"%s\",%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n"),
            Id,*RigData->DisplayName,EnhancementClass(Id),*MeshPath,Id<FirstAnimal?*ExtraPath:TEXT(""),
            Geometry.Vertices.Num(),Geometry.Indices.Num()/3,ExtraVertices,ExtraTriangles,
            RigData->BindPose.Num(),RigData->Samples.Num(),Detail.Plates,Detail.Brushes,Detail.Sockets,Detail.Curls,Detail.ExtraFaces);
        ++AuthoredCount;
        UE_LOG(LogTemp,Display,TEXT("Character %02d %s: %d vertices, %d faces, %d joints, %d keys"),
            Id,*RigData->DisplayName,Geometry.Vertices.Num(),Geometry.Indices.Num()/3,RigData->BindPose.Num(),RigData->Samples.Num());
    }
    if(AuthoredCount==CharacterCount){
        const FString File=FPaths::ProjectDir()/TEXT("Verification/CharacterEnhancements.csv");
        if(!FFileHelper::SaveStringToFile(Manifest,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            throw std::runtime_error("Unable to save character enhancement manifest");
    }
}
