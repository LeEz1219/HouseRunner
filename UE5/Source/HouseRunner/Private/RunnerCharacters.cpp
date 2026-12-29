#include "RunnerCharacters.h"
#include "RunnerCharacterGeometry.h"
#include "Async/ParallelFor.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif

namespace Runner {
namespace {
using namespace Rig;
struct FLocalPoint {
    FVector P,N,T;
    FVector2D UV,FinishUV;
    FColor Color;
    int32 Bone;
    bool FlipLocal=true;
};
static bool Reflected(const FRunnerJoint& J){return (J.X|(J.Y^J.Z))<0.;}
struct FGeometry {
    TArray<FLocalPoint> Points;
    TArray<int32> Faces;
};

struct FBindMesh {
    TStrongObjectPtr<URunnerRigData> Data;
    TArray<FGeometry> Groups;
    TMap<int32,int32> Slots;
    bool Load(int Id) {
        const FString Path=Package(Id,TEXT("DA"));
        const FString Ref=Path+TEXT(".")+FPackageName::GetLongPackageAssetName(Path);
        auto* RigAsset=LoadObject<URunnerRigData>(nullptr,*Ref);
        if(!RigAsset || !RigAsset->Mesh || RigAsset->BindPose.IsEmpty())return false;
        Data.Reset(RigAsset);
        if(Id<FirstAnimal){
            for(int32 I=0;I<Data->BindPose.Num();++I){
                const auto& J=Data->BindPose[I];
                const int32 Slot=J.MotionSlot<0?I:J.MotionSlot;
                Slots.Add(Slot*8+Profile(J.Coat),I);
            }
        }
        if(!LoadPart(Id,RigAsset->Mesh))return false;
        return !RigAsset->Accessories||LoadPart(Id,RigAsset->Accessories);
    }
    bool LoadPart(int Id,UStaticMesh* Mesh) {
#if WITH_EDITOR
        if(Mesh->IsCompiling())FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
#endif
        const auto* Render=Mesh->GetRenderData();
        if(!Render || Render->LODResources.IsEmpty() || !Mesh->bAllowCPUAccess)return false;
        const auto& LOD=Render->LODResources[0];
        const auto& Pos=LOD.VertexBuffers.PositionVertexBuffer;
        const auto& Attrib=LOD.VertexBuffers.StaticMeshVertexBuffer;
        const auto& Colors=LOD.VertexBuffers.ColorVertexBuffer;
        if(Attrib.GetNumTexCoords()<3||!Pos.GetNumVertices())return false;
        TArray<FRunnerJoint> Inv;
        for(const auto& J:Data->BindPose)Inv.Add(InverseTranspose(J));
        const bool Dynamic=Id<FirstAnimal;
        Groups.SetNum(Dynamic?Inv.Num():1);
        TArray<int32> Part,Local;
        Part.SetNumUninitialized(Pos.GetNumVertices());
        Local.SetNumUninitialized(Part.Num());
        for(int32 I=0;I<Part.Num();++I){
            const int32 JointId=FMath::RoundToInt(Attrib.GetVertexUV(I,1).X);
            if(!Inv.IsValidIndex(JointId))return false;
            Part[I]=Dynamic?JointId:0;
            const FRunnerJoint& Bind=Data->BindPose[JointId];
            const FVector4f T=Attrib.VertexTangentX(I),N=Attrib.VertexTangentZ(I);
            FLocalPoint Vertex;
            Vertex.P=Inverse(Inv[JointId],FVector(Pos.VertexPosition(I))-Bind.Center);
            Vertex.N=Inverse(Bind,{N.X,N.Y,N.Z}).GetSafeNormal(1.e-16);
            Vertex.T=Inverse(Inv[JointId],{T.X,T.Y,T.Z}).GetSafeNormal(1.e-16);
            Vertex.UV=FVector2D(Attrib.GetVertexUV(I,0));
            Vertex.FinishUV=FVector2D(Attrib.GetVertexUV(I,2));
            Vertex.Color=Colors.GetNumVertices()?Colors.VertexColor(I):FColor::White;
            Vertex.Bone=JointId;
            // Bind and runtime bones may have opposite handedness. Preserve
            // the imported bitangent, including on manually edited meshes.
            Vertex.FlipLocal=(N.W<0.f)!=Reflected(Bind);
            Local[I]=Groups[Part[I]].Points.Add(Vertex);
        }
        const FIndexArrayView Indices=LOD.IndexBuffer.GetArrayView();
        for(int32 I=0;I+2<Indices.Num();I+=3){
            const int32 A=Indices[I],B=Indices[I+1],C=Indices[I+2];
            if(Part[A]!=Part[B]||Part[A]!=Part[C])continue;
            auto& Faces=Groups[Part[A]].Faces;
            Faces.Add(Local[A]);Faces.Add(Local[B]);Faces.Add(Local[C]);
        }
        return true;
    }
};

FQuat Rotation(const FRunnerJoint& J) {
    FQuat Q(FRotationMatrix::MakeFromXY(J.X,J.Y));
    Q.Normalize();
    return Q;
}

// Dual-quaternion blending avoids shortening wings and rotating limbs.
// Scare performances deliberately interpolate affine matrices, including
// squash and stretch, in the same space as the workshop keyframes.
FRunnerJoint BlendJoint(const FRunnerJoint& A,const FRunnerJoint& B,double Alpha,bool Affine) {
    FRunnerJoint Result;
    if(Affine){
        Result.Center=FMath::Lerp(A.Center,B.Center,Alpha);
        Result.X=FMath::Lerp(A.X,B.X,Alpha);
        Result.Y=FMath::Lerp(A.Y,B.Y,Alpha);
        Result.Z=FMath::Lerp(A.Z,B.Z,Alpha);
    } else {
        const FQuat QA=Rotation(A),QB=Rotation(B);
        const double T=(QA|QB)<0?-Alpha:Alpha;
        const FQuat R=QA*(1.-Alpha)+QB*T;
        const FQuat DA=FQuat(A.Center.X,A.Center.Y,A.Center.Z,0.)*QA;
        const FQuat DB=FQuat(B.Center.X,B.Center.Y,B.Center.Z,0.)*QB;
        const double InvLength=FMath::InvSqrt(FMath::Max(R.SizeSquared(),1.e-12));
        const FQuat Real=R*InvLength;
        const FQuat D=((DA*(1.-Alpha)+DB*T)*InvLength)*Real.Inverse();
        Result.Center={D.X,D.Y,D.Z};
        Result.X=Real.GetAxisX();Result.Y=Real.GetAxisY();Result.Z=Real.GetAxisZ();
    }
    return Result;
}

void Evaluate(const CharacterPose& Pose,const URunnerRigData& Data,TArray<FRunnerJoint>& Live) {
    if(Pose.Index<FirstAnimal){
        Live.Reset(int32(Pose.Parts.size()));
        for(const auto& P:Pose.Parts)Live.Add(Joint(P));
        return;
    }
    const bool Scare=Pose.Index>=FirstScare;
    const int32 Frames=Data.FramesPerClip;
    const int32 Count=Data.BindPose.Num();
    if(Frames<2||!Data.Clips.IsValidIndex(Pose.Clip)||Data.Samples.Num()<Frames*Count*(1+Pose.Clip)){
        Live=Data.BindPose;return;
    }
    const double Phase=Scare?FMath::Clamp(Pose.Phase,0.f,1.f)*(Frames-1):FMath::Frac(Pose.Phase)*Frames;
    const int32 K=FMath::Clamp(FMath::FloorToInt(Phase),0,Frames-1);
    const int32 A=(Pose.Clip*Frames+K)*Count;
    const int32 B=(Pose.Clip*Frames+(K+1)%Frames)*Count;
    Live.SetNum(Count);
    for(int32 I=0;I<Count;++I)
        Live[I]=BlendJoint(Data.Samples[A+I],Data.Samples[B+I],Phase-K,Scare);
}

// Animation can deploy an extra wing, plume, or temporary class ornament
// beyond the neutral mesh. Build each such profile once and reuse it.
const FGeometry* ExtraProfile(int Shape) {
    static FGeometry Extra[7];
    FGeometry& Group=Extra[FMath::Clamp(Shape,0,6)];
    if(Group.Points.IsEmpty()){
        Surface(Shape,40,24,[&](const FPartVertex& P) {
            Group.Points.Add(FLocalPoint{P.Point,P.Normal,P.Tangent,P.UV,{.35,.08},FColor::White,0});
        },[&](int32 I,int32 J,int32 K){
            Group.Faces.Add(I);Group.Faces.Add(J);Group.Faces.Add(K);
        });
    }
    return &Group;
}

struct FAnimated {
    TWeakObjectPtr<AActor> Actor;
    UProceduralMeshComponent* Mesh=nullptr;
    int32 ModelId=-1;
    int32 LastClip=INDEX_NONE;
    float LastPhase=0.f;
    bool WasVisible=false;
    TArray<FRunnerJoint> Live,NormalMatrix;
    TArray<bool> Reflections;
    TArray<FVector> P,N;
    TArray<FVector2D> UV,SurfaceUV;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Triangles;
    TArray<int32> PartMap;
    TArray<const FGeometry*> Layout,NextLayout;
    TArray<int32> FirstVertex;
    struct FBindFinish { FLinearColor Pigment; float Coat; bool Added; };
    TArray<FBindFinish> Finishes;

    void Spawn(UWorld* World,bool Studio) {
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Actor=World->SpawnActor<AActor>(Params);
        Mesh=NewObject<UProceduralMeshComponent>(Actor.Get(),TEXT("ArticulatedSurface"),RF_Transient);
        Actor->SetRootComponent(Mesh);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(true);
        if(Studio){
            Mesh->SetLightingChannels(false,true,false);
            Mesh->SetVisibleInSceneCaptureOnly(true);
        } else Mesh->SetLightingChannels(true,false,true);
        Mesh->RegisterComponent();
    }
    void Hide() {
        WasVisible=false;
        if(Actor.IsValid()&&Mesh->IsVisible())Mesh->SetVisibility(false);
    }
    void Destroy() {
        if(Actor.IsValid())Actor->Destroy();
        Actor.Reset(); Mesh=nullptr;
    }

    void Pose(UWorld* World,const CharacterPose& Source,FBindMesh& Bind,bool Studio,
              FVector Offset,bool Animate) {
        if(!Actor.IsValid())Spawn(World,Studio);
        const bool Changed=Source.Index!=ModelId;
        const bool Dynamic=Source.Index<FirstAnimal;
        if(Changed){
            ModelId=Source.Index;
            Mesh->SetMaterial(0,Bind.Data->Mesh->GetMaterial(0));
#if WITH_EDITOR
            Actor->SetActorLabel((Studio?FString(TEXT("Studio - ")):FString(TEXT("HouseRunner - ")))+Bind.Data->DisplayName);
#endif
        }
        const FRotator RotationDegrees(FMath::RadiansToDegrees(Source.Tilt),FMath::RadiansToDegrees(Source.Yaw),0);
        Mesh->SetWorldTransform(FTransform(RotationDegrees,Offset+V(Source.Origin),FVector(Source.Scale)));
        if(!Mesh->IsVisible())Mesh->SetVisibility(true);
        if(!Animate&&!Changed)return;
        LastClip=Source.Clip;
        LastPhase=Source.Phase;
        Evaluate(Source,*Bind.Data,Live);
        PartMap.SetNumUninitialized(Live.Num());
        for(int32 I=0;I<Live.Num();++I){
            const int32 Slot=Source.OrnamentStart>=0&&I>=Source.OrnamentStart?1024+I-Source.OrnamentStart:I;
            const int32* Match=Dynamic?Bind.Slots.Find(Slot*8+Profile(Live[I].Coat)):nullptr;
            PartMap[I]=!Dynamic?I:Match?*Match:INDEX_NONE;
        }
        const auto& Offsets=Bind.Data->JointOffsets;
        for(int32 I=0;I<Live.Num();++I) {
            if(!Offsets.IsValidIndex(PartMap[I]))continue;
            const FTransform& Delta=Offsets[PartMap[I]];
            if(Delta.Equals(FTransform::Identity))continue;
            FRunnerJoint& J=Live[I];
            const FVector Move=Delta.GetTranslation(),Scale=Delta.GetScale3D();
            const FQuat R=Rotation(J);
            const FQuat Local=R*Delta.GetRotation()*R.Inverse();
            J.Center+=R.RotateVector(Move);
            J.X=Local.RotateVector(J.X)*Scale.X;
            J.Y=Local.RotateVector(J.Y)*Scale.Y;
            J.Z=Local.RotateVector(J.Z)*Scale.Z;
        }
        NormalMatrix.Reset(Live.Num());
        Reflections.Reset(Live.Num());
        for(const auto& J:Live){
            NormalMatrix.Add(InverseTranspose(J));
            Reflections.Add(Reflected(J));
        }
        NextLayout.Reset();
        if(Dynamic){
            // Snapshot the editable rig on the game thread. The parallel
            // skinning pass only needs geometry, joint and finish values.
            Finishes.Reset(Live.Num());
            for(int32 I=0;I<Live.Num();++I) {
                const int32 Shape=Profile(Live[I].Coat);
                const int32 Index=PartMap[I];
                const bool Original=Bind.Groups.IsValidIndex(Index)&&!Bind.Groups[Index].Points.IsEmpty();
                NextLayout.Add(Original?&Bind.Groups[Index]:ExtraProfile(Shape));
                const FRunnerJoint& Ref=Original?Bind.Data->BindPose[Index]:Live[I];
                Finishes.Add(FBindFinish{Ref.Pigment,Ref.Coat,!Original});
            }
        } else NextLayout.Add(&Bind.Groups[0]);
        const bool NewTopology=Changed||NextLayout!=Layout;
        if(NewTopology){
            Layout=NextLayout;
            Triangles.Reset();
            FirstVertex.Reset(Layout.Num());
            int32 Base=0;
            for(const auto* Group:Layout){
                FirstVertex.Add(Base);
                for(int32 Index:Group->Faces)Triangles.Add(Base+Index);
                Base+=Group->Points.Num();
            }
            P.SetNumUninitialized(Base);N.SetNumUninitialized(Base);
            Tangents.SetNum(Base);UV.SetNumUninitialized(Base);Colors.SetNumUninitialized(Base);
            SurfaceUV.SetNumUninitialized(Base);
        }
        auto Frame=[this](const FLocalPoint& A,int32 Joint,int32 At){
            const FVector Axis=N[At],U=Direction(Live[Joint],A.T);
            FVector T=(U-Axis*(U|Axis)).GetSafeNormal(1.e-16);
            if(T.IsNearlyZero()){FVector Other;Axis.FindBestAxisVectors(T,Other);}
            Tangents[At]=FProcMeshTangent(T,A.FlipLocal!=Reflections[Joint]);
        };
        // Each rigid part owns a disjoint vertex interval. ParallelFor joins
        // before the mesh component sees the completed buffers.
        auto SkinPart=[this,Dynamic,NewTopology,&Frame](int32 I){
            int32 At=FirstVertex[I];
            const FGeometry* Group=Layout[I];
            if(Dynamic){
                const FRunnerJoint& J=Live[I];
                const FRunnerJoint& Normal=NormalMatrix[I];
                const auto& Ref=Finishes[I];
                const bool Added=Ref.Added;
                const FColor Now=Color(J.Pigment,HeroGlow(J.Coat));
                const FColor Base=Added?Now:Color(Ref.Pigment,HeroGlow(Ref.Coat));
                const int DR=int(Now.R)-Base.R,DG=int(Now.G)-Base.G,DB=int(Now.B)-Base.B,DA=int(Now.A)-Base.A;
                const float FinishNow=Finish(J.Coat);
                const float Rough=FinishNow>1.f?.26f:FMath::Clamp(FinishNow,.15f,.86f);
                const float Rest=Finish(Ref.Coat);
                const float BindRough=Rest>1.f?.26f:FMath::Clamp(Rest,.15f,.86f);
                for(const auto& A:Group->Points){
                    P[At]=Position(J,A.P);
                    N[At]=Direction(Normal,A.N).GetSafeNormal(1.e-16,FVector::UpVector);
                    Frame(A,I,At);
                    auto ClampByte=[](int Value){return uint8(FMath::Clamp(Value,0,255));};
                    Colors[At]=Added?Now:FColor(ClampByte(A.Color.R+DR),ClampByte(A.Color.G+DG),
                                                ClampByte(A.Color.B+DB),ClampByte(A.Color.A+DA));
                    if(NewTopology)UV[At]=A.UV;
                    if(Added)SurfaceUV[At]=FVector2D(Rough,FinishNow>1.f?.08f:Rough<.26f?.24f:.04f);
                    else{
                        SurfaceUV[At]=FVector2D(FMath::Clamp(A.FinishUV.X+Rough-BindRough,.04,1.),A.FinishUV.Y);
                    }
                    ++At;
                }
            } else {
                for(const auto& A:Group->Points){
                    const FRunnerJoint& J=Live[A.Bone];
                    P[At]=Position(J,A.P);
                    N[At]=Direction(NormalMatrix[A.Bone],A.N).GetSafeNormal(1.e-16,FVector::UpVector);
                    Frame(A,A.Bone,At);
                    if(NewTopology){UV[At]=A.UV;SurfaceUV[At]=A.FinishUV;Colors[At]=A.Color;}
                    ++At;
                }
            }
        };
        if(Dynamic&&P.Num()>=12000)
            ParallelFor(TEXT("HouseRunner.HeroSkin"),Layout.Num(),4,SkinPart);
        else
            for(int32 I=0;I<Layout.Num();++I)SkinPart(I);
        const TArray<FVector2D> Empty;
        if(NewTopology)Mesh->CreateMeshSection(0,P,Triangles,N,UV,Empty,SurfaceUV,Empty,Colors,Tangents,false);
        // Unreal retains existing channels when no replacement array is
        // supplied. Only the hero changes its surface properties during play.
        else if(Dynamic)Mesh->UpdateMeshSection(0,P,N,Empty,Empty,SurfaceUV,Empty,Colors,Tangents);
        else Mesh->UpdateMeshSection(0,P,N,Empty,Empty,Empty,Empty,TArray<FColor>(),Tangents);
    }
};

struct FStudioLights {
    TWeakObjectPtr<AActor> Actor;
    USceneCaptureComponent2D* Camera=nullptr;
    UPointLightComponent* Key=nullptr;
    UPointLightComponent* Fill=nullptr;
    UPointLightComponent* Edge=nullptr;
    const FVector Origin{0,0,10000};
    void Spawn(UWorld* World) {
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Actor=World->SpawnActor<AActor>(Params);
#if WITH_EDITOR
        Actor->SetActorLabel(TEXT("HouseRunner portrait studio"));
#endif
        auto* Root=NewObject<USceneComponent>(Actor.Get(),TEXT("Stage"),RF_Transient);
        Actor->SetRootComponent(Root);
        Root->RegisterComponent();
        Root->SetWorldLocation(Origin);
        Camera=NewObject<USceneCaptureComponent2D>(Actor.Get(),TEXT("Portrait"),RF_Transient);
        Camera->SetupAttachment(Root);
        Camera->bCaptureEveryFrame=false;
        Camera->bCaptureOnMovement=false;
        Camera->bAlwaysPersistRenderingState=true;
        Camera->bOverride_CustomNearClippingPlane=true;
        Camera->CustomNearClippingPlane=.35f;
        Camera->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        Camera->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
        Camera->ShowFlags.SetAtmosphere(false);
        Camera->ShowFlags.SetFog(false);
        Camera->ShowFlags.SetVolumetricFog(false);
        Camera->ShowFlags.SetMotionBlur(false);
        Camera->ShowFlags.SetSkyLighting(false);
        Camera->ShowFlags.SetTemporalAA(false);
        Camera->ShowFlags.SetBloom(false);
        Camera->ShowFlags.SetEyeAdaptation(false);
        auto* Target=NewObject<UTextureRenderTarget2D>(Actor.Get(),TEXT("CharacterStage"),RF_Transient);
        Target->ClearColor=FLinearColor(0,0,0,1);
        Target->InitCustomFormat(2048,2048,PF_FloatRGBA,true);
        Target->UpdateResourceImmediate(true);
        Camera->TextureTarget=Target;
        Camera->RegisterComponent();
        auto Light=[&](FName LightName,float Power,FLinearColor Tint,bool Shadow) {
            auto* Lamp=NewObject<UPointLightComponent>(Actor.Get(),LightName,RF_Transient);
            Lamp->SetupAttachment(Root);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetLightingChannels(false,true,false);
            Lamp->SetIntensityUnits(ELightUnits::Candelas);
            Lamp->SetIntensity(Power);
            Lamp->SetLightColor(Tint,false);
            Lamp->SetAttenuationRadius(145);
            Lamp->SetSourceRadius(5.5f);
            Lamp->SetCastShadows(Shadow);
            Lamp->RegisterComponent();
            return Lamp;
        };
        Key=Light(TEXT("Softbox"),.94f,{1,.83f,.71f},true);
        Fill=Light(TEXT("Bounce"),.40f,{.48f,.73f,1},false);
        Edge=Light(TEXT("Rim"),1.15f,{.51f,.91f,1},false);
    }
    void Capture(UWorld* World,const CharacterFrame& Frame,UProceduralMeshComponent* Subject) {
        if(!Actor.IsValid())Spawn(World);
        const FRotator Aim=FRotationMatrix::MakeFromXZ(V(Frame.StudioForward),V(Frame.StudioUp)).Rotator();
        Camera->SetWorldLocationAndRotation(Origin+V(Frame.StudioEye),Aim);
        Camera->FOVAngle=FMath::RadiansToDegrees(2.f*FMath::Atan(1.f/FMath::Max(Frame.Focal,.1f)));
        Camera->ClearShowOnlyComponents();
        Camera->ShowOnlyComponent(Subject);
        const FVector Center=Origin+(Frame.Studio.Index<FirstAnimal?FVector(0,0,5):FVector::ZeroVector);
        Key->SetWorldLocation(Center+Aim.RotateVector(FVector(-28,-22,24)));
        Fill->SetWorldLocation(Center+Aim.RotateVector(FVector(-20,24,7)));
        Edge->SetWorldLocation(Center+Aim.RotateVector(FVector(24,13,16)));
        Camera->CaptureScene();
    }
};
}

struct FCharacterPresenter::FImpl {
    TUniquePtr<FBindMesh> Models[CharacterCount];
    bool Tried[CharacterCount]{};
    uint32 LastUse[CharacterCount]{};
    FAnimated Hero, Studio, Wildlife[FirstScare-FirstAnimal];
    FStudioLights Lights;
    uint32 Counter=0;
    bool HasPortrait=false;
    FBindMesh* Load(int32 Id) {
        if(Id<0||Id>=CharacterCount)return nullptr;
        LastUse[Id]=Counter;
        if(!Tried[Id]){
            Tried[Id]=true;
            TUniquePtr<FBindMesh> Model=MakeUnique<FBindMesh>();
            if(Model->Load(Id))Models[Id]=MoveTemp(Model);
            else UE_LOG(LogTemp,Error,TEXT("HouseRunner: unable to read rig or editable CPU mesh %s"),*Rig::Package(Id,TEXT("DA")));
        }
        return Models[Id].Get();
    }
    // Keep the active apartment plus a small recently used studio set.
    // Layout points into the corresponding bind buffers. Pin every model
    // referenced by an actor so even a paused pose remains safe to resume.
    void Trim(){
        constexpr int32 StudioCacheLimit=6;
        int32 Idle=0,Oldest=INDEX_NONE;
        uint32 Age=0;
        for(int32 Id=0;Id<CharacterCount;++Id){
            if(!Models[Id]||Hero.ModelId==Id||Studio.ModelId==Id)continue;
            if(Id>=FirstAnimal&&Id<FirstScare&&Wildlife[Id-FirstAnimal].ModelId==Id)continue;
            ++Idle;
            const uint32 Elapsed=Counter-LastUse[Id];
            if(Elapsed>Age){Oldest=Id;Age=Elapsed;}
        }
        if(Idle>StudioCacheLimit&&Oldest!=INDEX_NONE){
            Tried[Oldest]=false;
            Models[Oldest].Reset();
        }
    }
    void Update(UWorld* World,const CharacterFrame& Frame,bool bPerformance){
        ++Counter;
        if(auto* Model=Load(Frame.Hero.Index))Hero.Pose(World,Frame.Hero,*Model,false,FVector::ZeroVector,true);
        else Hero.Hide();
        bool Shown[FirstScare-FirstAnimal]{};
        for(const auto& Pose:Frame.Wildlife){
            const int32 Slot=Pose.Index-FirstAnimal;
            if(Slot<0||Slot>=FirstScare-FirstAnimal)continue;
            if(auto* Model=Load(Pose.Index)){
                FAnimated& Animal=Wildlife[Slot];
                Shown[Slot]=true;
                const double DistanceSq=FVector::DistSquared(Rig::V(Pose.Origin),Rig::V(Frame.Eye));
                const bool NewActor=!Animal.Actor.IsValid();
                const bool Near=DistanceSq<350.*350.;
                bool Animate;
                if(bPerformance){
                    // Shadow passes also count as WasRecentlyRendered. Use
                    // the main view so distant creatures behind a wall don't
                    // repeatedly skin and upload their entire mesh. Keep
                    // updating their world transform and stagger shadow poses.
                    const bool Visible=NewActor||!Animal.Mesh->IsVisible()||
                        Animal.Mesh->GetLastRenderTimeOnScreen()>World->GetTimeSeconds()-.15;
                    constexpr int32 AttackClip=4;
                    const bool NewClip=Pose.Clip!=Animal.LastClip;
                    const bool Changed=NewClip||Pose.Phase!=Animal.LastPhase;
                    // Distant patrols advance at 10 Hz together. Spread their
                    // uploads across two frames, including every new pose on
                    // first visibility, approach, clip change or attack.
                    const bool UpdateVisible=Visible&&(!Animal.WasVisible||DistanceSq<=550.*550.||
                        (Counter+Slot)%2u==0);
                    Animal.WasVisible=Visible;
                    Animate=NewActor||NewClip||(Changed&&(Near||UpdateVisible||Pose.Clip==AttackClip||
                        (Counter+Slot)%16u==0));
                }else{
                    Animal.WasVisible=false;
                    Animate=NewActor||Near||Animal.Actor->WasRecentlyRendered(.25f)||(Counter+Slot)%4u==0;
                }
                Animal.Pose(World,Pose,*Model,false,FVector::ZeroVector,Animate);
            }
        }
        for(int32 I=0;I<FirstScare-FirstAnimal;++I)if(!Shown[I])Wildlife[I].Hide();
        HasPortrait=false;
        if(auto* Model=Load(Frame.Studio.Index)){
            Studio.Pose(World,Frame.Studio,*Model,true,Lights.Origin,true);
            Lights.Capture(World,Frame,Studio.Mesh);
            HasPortrait=true;
        }else Studio.Hide();
        Trim();
    }
    ~FImpl(){
        Hero.Destroy(); Studio.Destroy();
        for(auto& Animal:Wildlife)Animal.Destroy();
        if(Lights.Actor.IsValid())Lights.Actor->Destroy();
    }
};

FCharacterPresenter::FCharacterPresenter()=default;
FCharacterPresenter::~FCharacterPresenter(){Release();}
void FCharacterPresenter::Release(){Impl.reset();}
void FCharacterPresenter::Update(UWorld* World,const CharacterFrame& Frame,bool bPerformance){
    if(!World)return;
    if(!Impl)Impl=std::make_unique<FImpl>();
    Impl->Update(World,Frame,bPerformance);
}
UTextureRenderTarget2D* FCharacterPresenter::Portrait()const{
    if(Impl&&Impl->HasPortrait&&Impl->Lights.Actor.IsValid())return Impl->Lights.Camera->TextureTarget;
    return nullptr;
}
}

