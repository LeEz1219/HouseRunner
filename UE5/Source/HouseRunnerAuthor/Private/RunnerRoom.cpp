#include "CoreMinimal.h"
#include "StaticMeshResources.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BoxElem.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "MeshDescription.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceConstant.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Engine/Texture2D.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "FileHelpers.h"
#include "UObject/SavePackage.h"
#include "Components/StaticMeshComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/RectLight.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/PlayerStart.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include <stdexcept>

void BuildRunnerCouchMaterials(bool Update);
namespace Apartment
{
struct Part { uint32 Group,Flags,N,Counts[3][2]; };
struct Packed { float X,Y,Z; int8 Nx,Ny,Nz,Pad; uint8 R,G,B,Kind; uint16 U,V; uint8 Light[4];
    FVector3f P()const{return FVector3f(X,-Y,Z)*1000.f;}
    FVector3f Normal()const{return FVector3f(Nx,-Ny,Nz).GetSafeNormal();}
};
static_assert(sizeof(Part)==36&&sizeof(Packed)==28);
struct Item {
    FString Zone,Name,Path;
    FVector Center;
    int Group,Flags;
    int Index;
};
FString Zone(const FVector& P,uint32 Flags){
    if(Flags==1)return TEXT("Architecture");
    const float X=P.X,Y=-P.Y;
    if(X>3555)return Y<-285?TEXT("Pantry"):Y>1610?TEXT("Range"):TEXT("Kitchen");
    if(X>2080&&Y>490)return Y>1380?TEXT("PlantBench"):TEXT("EspressoBar");
    if(X>1885&&Y<10)return TEXT("WorkDesk");
    if(X>1435&&Y>1454)return TEXT("CoffeeCorner");
    if(X>918&&X<1600&&Y<-274)return TEXT("PlantCart");
    if(X<-730&&Y>111&&Y<1040)return TEXT("GrowShelves");
    if((Y<-480&&X<920)||(X<-520&&Y<124))return TEXT("Sectional");
    if(X>-520&&X<918&&Y<-270)return TEXT("SofaPassage");
    if(X<465&&X>-449&&Y>-272&&Y<240)return TEXT("CoffeeTable");
    if(Y>620&&X<1310)return TEXT("TVConsole");
    return TEXT("LivingRoom");
}
FString Filename(const FString& Path){
    return FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
}
void Flush(TArray<UStaticMesh*>& Batch){
    if(!Batch.Num())return;
    UStaticMesh::BatchBuild(Batch,true);
    FStaticMeshCompilingManager::Get().FinishCompilation(Batch);
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    Args.SaveFlags=SAVE_NoError;
    for(UStaticMesh* Mesh:Batch){
        UPackage* Pkg=Mesh->GetOutermost();
        const FString File=Filename(Pkg->GetName());
        if(!UPackage::SavePackage(Pkg,Mesh,*File,Args)) throw std::runtime_error("Apartment mesh package save failed");
        Mesh->RemoveFromRoot();
    }
    Batch.Reset();
}
#include "DetailGeometry.inl"
#include "PropSculpt.inl"
#include "Throw.inl"
#include "Footwear.inl"
#include "Wardrobe.inl"
#include "SeatLingerie.inl"
#include "GarmentContacts.inl"
#include "LoungeDevices.inl"
#include "LoungeWhips.inl"
UStaticMesh* Model(const Item& ItemInfo,const Part& Info,const Packed* V,const uint32* IX,uint32 Base,UMaterialInterface** Materials,int32& Nanites,FString& Report,const Wardrobe& Clothes,const FBox3f* Sculpt=nullptr){
    UPackage* Package=CreatePackage(*ItemInfo.Path);
    UStaticMesh* Mesh=nullptr;
    if(Sculpt&&FPaths::FileExists(Filename(ItemInfo.Path))){
        Package->FullyLoad();
        Mesh=LoadObject<UStaticMesh>(nullptr,*(ItemInfo.Path+TEXT(".")+ItemInfo.Name));
        if(!Mesh||Mesh->GetNumSourceModels()!=1)throw std::runtime_error("Unexpected prop LOD setup");
        if(Mesh->IsCompiling())FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
    }
    const bool Refit=Mesh!=nullptr;
    if(!Refit){
        Mesh=NewObject<UStaticMesh>(Package,*ItemInfo.Name,RF_Public|RF_Standalone);
        Mesh->InitResources();
    }
    Mesh->AddToRoot();
    Mesh->SetLightingGuid();
    FMeshDescription D;
    FStaticMeshAttributes A(D);A.Register();
    auto Pos=A.GetVertexPositions();auto Norm=A.GetVertexInstanceNormals();auto Tan=A.GetVertexInstanceTangents();
    auto Sign=A.GetVertexInstanceBinormalSigns();auto Col=A.GetVertexInstanceColors();
    auto UV=A.GetVertexInstanceUVs(); UV.SetNumChannels(4);
    auto Names=A.GetPolygonGroupMaterialSlotNames();
    const uint32 Count=Info.Counts[0][0]+Info.Counts[0][1];
    D.ReserveNewVertices(Info.N); D.ReserveNewVertexInstances(Count);D.ReserveNewTriangles(Count/3);
    FPolygonGroupID Groups[16];bool Slots[16]={};
    FBox3f Bounds(ForceInit);
    FVector3f Pivot(ItemInfo.Center);
    for(uint32 J=0;J<Info.N;++J){
        Bounds+=V[J].P()-Pivot;
    }
    const int Id=ItemInfo.Group;
    const bool Trainers=Id>=833&&Id<=864;
    const bool OnPad=Underthings::IsSeat(Id)||(Id>=1300&&Id<=1334);
    const bool Garment=Wardrobe::Garment(Id)||OnPad;
    const bool Knit=Id==63||Garment;
    FRandomStream Rand(int(Base)*7+113);
    // In these assets, Nanite's automatic fallback reconstruction collapsed
    // tiny UV islands. Keep the exact authored triangles and tangent frame.
    static const TSet<int32> FullDetail{890,893,942,1008,1011,1024,1025,1028,1055,1058,1082,1084,1092,1101,1107,1109,1110,1149,1406,1641,1645,1646,2001,2010,2015,2064,2097,2098,2101,2102,2109,2114,2122,2126,2212,2214,2216,2221,2223,2230,2234,2243,2360,2373,2380,2385,2595,2603,3452,3512,3513,3525,3534,3777,3778,3784,3849,3851,3858,3859,3938,3944,3951,4041,4100,4131,4152,4165,4166,4290,4717,4726,4748};
    const bool Preserve=FullDetail.Contains(ItemInfo.Index)||Knit||Trainers||Sculpt;
    if(Refit){
        // Preserve imported slot names, material references and their order.
        for(const auto& Slot:Mesh->GetStaticMaterials()){
            FString SlotName=Slot.MaterialSlotName.ToString();
            int K=FCString::Atoi(*SlotName+7);
            if(!SlotName.StartsWith(TEXT("Finish_"))||K<0||K>=16||Slots[K])throw std::runtime_error("Unexpected prop material");
            Slots[K]=true;Groups[K]=D.CreatePolygonGroup();Names[Groups[K]]=Slot.MaterialSlotName;
        }
    }
    bool Used[16]={};
    int32 Refined=0,Tufts=0;
    auto Emit=[&](int K,const Corner& Q0,const Corner& Q1,const Corner& Q2){
        V3 Face=(Q2.P-Q0.P)^(Q1.P-Q0.P);
        if(Face.SizeSquared()<(Preserve?1.e-10f:1.e-14f))return;
        if(Preserve&&FMath::Min3((Q0.P-Q1.P).SizeSquared(),(Q1.P-Q2.P).SizeSquared(),(Q2.P-Q0.P).SizeSquared())<1.e-9f)return;
        Face.Normalize(1.e-16f);
        bool Flip=(Face|(Q0.N+Q1.N+Q2.N))<0;
        if(Flip)Face=-Face;
        Used[K]=true;
        if(!Slots[K]){
            if(Refit)throw std::runtime_error("Unexpected new prop finish");
            FName Name(*FString::Printf(TEXT("Finish_%02d"),K));
            Slots[K]=true; Groups[K]=D.CreatePolygonGroup();Names[Groups[K]]=Name;
            const bool Pane=Id==368||Id==370||Id==406||Id==407||Id==408||Id==967||Id==968;
            // Moisture is local to the two cold drinks. Thin flat glazing and
            // dry vessels have separate optical thickness and roughness values.
            int Finish=K==6&&Id!=255&&Id!=256?(Pane?16:17):K;
            Mesh->GetStaticMaterials().Add(FStaticMaterial(Materials[Finish],Name,Name));
        }
        const V3 Abs=Face.GetAbs();
        const bool Horizontal=Abs.Z>=FMath::Max(Abs.X,Abs.Y);
        V3 U=(!Horizontal&&Abs.X>Abs.Y)?V3(0,1,0):V3(1,0,0);
        V3 W=Horizontal?V3(0,1,0):V3(0,0,-1);
        if(K==3&&Horizontal)Swap(U,W);
        // Preserve the UV frame across the fine trim and near-coincident seams.
        if(Id==445||OnPad||Q0.DirectUV){
            FVector2f A1=Q1.Atlas-Q0.Atlas,A2=Q2.Atlas-Q0.Atlas;
            V3 E1=Q1.P-Q0.P,E2=Q2.P-Q0.P;
            float Det=A1.X*A2.Y-A2.X*A1.Y;
            if(FMath::Abs(Det)>1.e-14f){
                U=((E1*A2.Y-E2*A1.Y)/Det).GetSafeNormal(1.e-11f,U);
                W=((E2*A1.X-E1*A2.X)/Det).GetSafeNormal(1.e-11f,W);
            }
        }
        TArray<FVertexInstanceID,TInlineAllocator<3>> Tri;
        for(const Corner* CornerPtr:{&Q0,Flip?&Q2:&Q1,Flip?&Q1:&Q2}){
            const Corner& Q=*CornerPtr;
            const FVertexID Vertex=D.CreateVertex();
            Pos[Vertex]=(Sculpt?PropSculpt::PackNursery(Id,K,Q.P):Q.P)-Pivot;
            const auto Instance=D.CreateVertexInstance(Vertex); Tri.Add(Instance);
            V3 N=Q.N;if(N.IsNearlyZero())N=Face;
            if(Preserve){
                N=N.GetSafeNormal(1.e-10f,Face);
                // A grazing smooth normal cannot supply the local projected UV frame.
                if(FMath::Abs(N|Face)<.16f)N=Face;
            }
            Norm[Instance]=N;
            V3 T=(U-N*(N|U)).GetSafeNormal(1.e-10f,(W^N).GetSafeNormal());
            if(Preserve&&FMath::Abs(N|T)>.002f)T=(W^N).GetSafeNormal();
            if(T.SizeSquared()<.90f){V3 B;N.FindBestAxisVectors(T,B);}
            Tan[Instance]=T;Sign[Instance]=((N^T)|W)>0?1.f:-1.f;
            const auto& Tint=Q.Tint;Col[Instance]=FVector4f(Tint.R,Tint.G,Tint.B,1);
            const V3 P=Q.P*.001f;
            const FVector2f Projection=(Knit||Q.DirectUV)?Q.Atlas:FVector2f(P|U,P|W);
            UV.Set(Instance,0,K>=14?Q.Atlas:Projection); UV.Set(Instance,1,Projection);
            UV.Set(Instance,2,Q.Ambient);UV.Set(Instance,3,Q.Atlas);
        }
        D.CreateTriangle(Groups[K],Tri);
    };
    // Cut-pile throws, loose threads on the linen, and natural breaks along leaf margins.
    auto Pile=[&](int K,const Corner& X,const Corner& Y,const Corner& Z){
        const float Area=.5f*((Y.P-X.P)^(Z.P-X.P)).Length();
        if(Area<.001f||Area>65000.f)return;
        const float Density=K==11?.003f:Knit?.042f:.0015f;
        int32 Loops=FMath::Min(16,int32(Area*Density+Rand.FRand()));
        for(int32 J=0;J<Loops;++J){
            float L=Rand.FRand(),M=Rand.FRand();
            if(L+M>1){L=1-L;M=1-M;}
            V3 N=(X.N*L+Y.N*M+Z.N*(1-L-M)).GetSafeNormal();
            V3 P=X.P*L+Y.P*M+Z.P*(1-L-M);
            V3 Side=(N^V3(.3f,.93f,.1f)).GetSafeNormal();
            V3 Along=(Side^N).GetSafeNormal();
            const float Size=K==11?.42f:Knit?Rand.FRandRange(.68f,1.65f):.32f;
            float H=Rand.FRandRange(.75f,1.7f)*Size;
            float W=Size*(K==11?.14f:.43f);
            float T=Rand.FRandRange(-.8f,.8f);
            V3 Axis=(Along+Side*T).GetSafeNormal();
            V3 S=(N^Axis).GetSafeNormal();
            FLinearColor Tint=X.Tint*Rand.FRandRange(.58f,1.62f);
            if(K==11)Tint=X.Tint*1.56f;
            // Smooth the printed side of paper stock. Retain the fibre
            // relief elsewhere, and keep its deterministic seed sequence.
            if(Sculpt&&K==11&&((Id==712&&P.Y<1131.f)||
                ((Id==722||Id==723||Id==726||Id==731||Id==732||Id==737)&&P.X>4049.f)))continue;
            auto Node=[&](float A,float B,float C){
                return Corner{P+Axis*(A*Size)+S*(W*B)+N*C*H,(N+Axis*A*.49f+S*B*.28f).GetSafeNormal(),Tint,{},X.Ambient};
            };
            auto A=Node(-1,-1,-.23f),B=Node(-1,1,-.23f),C=Node(.1f,-.8f,1),E=Node(.1f,.8f,1);
            Emit(K,A,B,C);Emit(K,C,B,E);Emit(K,C,E,Node(1,0,K==11?.42f:-.25f));Tufts++;
        }
    };
    TOptional<PropSculpt::Studio> Shop;
    if(Sculpt)Shop.Emplace(Id,V,int(Info.N),Emit);
    int Stem=0;
    if(Sculpt&&Shop->Build(Sculpt)){
        // The entire prop was authored in its original damage piece.
    }else if(Garment){
        for(const auto& T:Clothes.Parts.FindChecked(ItemInfo.Index))Emit(T.K,T.A,T.B,T.C);
    }else if(Knit)Tailor(ItemInfo,Emit);
    else if(Trainers)Footwear(ItemInfo,Emit);
    else for(uint32 J=0;J<Count;J+=3){
        uint32 I[3]={IX[J]-Base,IX[J+1]-Base,IX[J+2]-Base};
        if(I[0]>=Info.N||I[1]>=Info.N||I[2]>=Info.N)throw std::runtime_error("Bad apartment triangle");
        const auto& Src=V[I[0]];
        int K=Src.Kind;
        if(Sculpt&&Id<=617){
            if((Id<=251||Id==588)&&K==6)continue;
            if(Id>=605&&K!=11)continue;
            if(K==11&&((Id>=283&&Id<=306)||(Id>=308&&Id<=310))){
                if(Stem==28){
                    if(J+64*3>Count)throw std::runtime_error("Incomplete broad leaf");
                    Shop->Leaf(IX+J,Base,true);J+=63*3;Stem=0;continue;
                }
                ++Stem;
            }else if(K==11&&PropSculpt::Pigment(Src)==0xa4c256){
                if(J+28*3>Count)throw std::runtime_error("Incomplete nursery leaf");
                Shop->Leaf(IX+J,Base,false);J+=27*3;continue;
            }
        }
        if((Id==255||Id==256)&&((K==0&&Src.R==0xeb&&Src.G==0xe3)||(K==0&&Src.R==0x42&&Src.G==0x20&&Src.B==0x1a)||
           K==12||(K==6&&Src.R==0xa2)))continue;
        auto Unpack=[&](uint32 Index){
            const auto& S=V[Index];
            V3 P=S.P(),N=S.Normal();
            if(Sculpt&&Id==307&&P.X>-900.f){
                // Curl the split leaf towards the room around the side of the glass.
                // Each cut uses identical world coordinates at partition boundaries.
                float T=FMath::Clamp((P.Z-390.f)/100.f,0.f,1.f);
                float D=P.X+900.f,A=T*T*(3-2*T),B=.06f*T*(1-T);
                P.X-=D*.94f*A;P.Y+=D*.43f*A;
                N.X=(N.X-.43f*A*N.Y)/(1.f-.94f*A);
                N.Z+=D*B*(.94f*N.X-.43f*N.Y);
                N.Normalize();
            }
            if(Sculpt&&Id>=699&&Id<=742)P=PropSculpt::FitCarton(Id,P);
            if(Sculpt&&K==14&&Id>=699&&Id<=741){
                // Bond the printed face to the carton while retaining its UVs.
                if(Id>=722)P.X-=.44f;else P.Y+=Id==701?.24f:.44f;
            }
            FLinearColor Tint=FLinearColor::FromSRGBColor(FColor(S.R,S.G,S.B));
            if(K==11)Tint*=.90f+.17f*FMath::Cos(.47f*P.Z+.08f*P.X);
            return Corner{P,N,Tint,FVector2f(S.U/65535.f,S.V/65535.f),FVector2f(S.Light[2]/255.f,S.Light[3]/255.f)};
        };
        Corner X=Unpack(I[0]),Y=Unpack(I[1]),Z=Unpack(I[2]);
        const float Alignment=FMath::Min3(X.N|Y.N,Y.N|Z.N,Z.N|X.N);
        const bool Soft=K==4||K==11||K==6||K==3||K==0||K==5||K==12||K==13;
        if(Soft&&Alignment>.14f&&Alignment<.9999f){
            Corner XY=Mid(X,Y),YZ=Mid(Y,Z),ZX=Mid(Z,X);
            Emit(K,X,XY,ZX);Emit(K,Y,YZ,XY);Emit(K,Z,ZX,YZ);Emit(K,XY,YZ,ZX);Refined++;
        }else Emit(K,X,Y,Z);
        if(K==4||K==11)Pile(K,X,Y,Z);
    }
    Mill(ItemInfo,Emit);
    if(Refit)for(int K=0;K<16;++K)if(Slots[K]!=Used[K]){
        UE_LOG(LogTemp,Error,TEXT("Check slot %d on %s"),K,*ItemInfo.Name);
        throw std::runtime_error("Unused prop finish");
    }
    const int32 Added=D.Triangles().Num()-int(Count/3);
    Report+=FString::Printf(TEXT("%s,%d,%d,%d,%d,%d,%s\n"),*ItemInfo.Name,Count/3,D.Triangles().Num(),Refined,Tufts,Added,
        Sculpt?PropSculpt::Family(Id):(Id==255||Id==256||Id==262||Id==909||Id==910)?TEXT("turned profiles"):Trainers?TEXT("footwear"):Garment?TEXT("garment"):Knit?TEXT("layered drape"):Tufts?TEXT("fibres or foliage"):Refined?TEXT("surface refinement"):TEXT("source shape"));
    if(!D.Triangles().Num())throw std::runtime_error("Empty source geometry");
    auto& Settings=(Refit?Mesh->GetSourceModel(0):Mesh->AddSourceModel()).BuildSettings;
    Settings.bRecomputeNormals=false; Settings.bRecomputeTangents=false;
    Settings.bUseFullPrecisionUVs=true; Settings.bGenerateLightmapUVs=false;
    Settings.bRemoveDegenerates=true;
    const float Span=OnPad?0.f:Bounds.GetSize().GetMax();
    Settings.DistanceFieldResolutionScale=Span<60?0.f:(Span>1000?.56f:1.f);
    Settings.bUseHighPrecisionTangentBasis=Preserve;
    if(Knit&&Id!=445&&!OnPad)Settings.bRecomputeTangents=true;
    if(Refit&&Mesh->GetNaniteSettings().bEnabled){
        auto Config=Mesh->GetNaniteSettings();
        Config.FallbackTarget=ENaniteFallbackTarget::PercentTriangles;
        Config.FallbackPercentTriangles=1.f;Config.FallbackRelativeError=0.f;
        Mesh->SetNaniteSettings(Config);++Nanites;
    }
    if(!Preserve&&!Slots[6]&&D.Triangles().Num()>=4000&&Span>35){
        FMeshNaniteSettings Config;Config.bEnabled=true;Config.FallbackPercentTriangles=1.f;Config.FallbackRelativeError=0;
        Mesh->SetNaniteSettings(Config);Nanites++;
    }
    Mesh->CreateMeshDescription(0,MoveTemp(D)); Mesh->CommitMeshDescription(0);
    if(!Refit)Mesh->CreateBodySetup();
    else Mesh->GetBodySetup()->InvalidatePhysicsData();
    Mesh->GetBodySetup()->CollisionTraceFlag=CTF_UseComplexAsSimple;
    Mesh->GetBodySetup()->bDoubleSidedGeometry=true;
    if(OnPad){
        Mesh->GetBodySetup()->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        Mesh->GetBodySetup()->DefaultInstance.SetCollisionProfileName(TEXT("NoCollision"));
        Mesh->MarkAsNotHavingNavigationData();
    }
    if(ItemInfo.Index==0||ItemInfo.Index==15){
        // Continuous support over flooring seams. Do not feed Nanite fallback
        // quantisation of individual boards into the 3.45 cm character sweep.
        const V3 Extent=Bounds.GetSize();
        FKBoxElem Slab(Extent.X,Extent.Y,Extent.Z);Slab.Center=FVector(Bounds.GetCenter());
        Mesh->GetBodySetup()->AggGeom.BoxElems.Add(Slab);
        Mesh->GetBodySetup()->CollisionTraceFlag=CTF_UseSimpleAsComplex;
    }
    if(!Refit)FAssetRegistryModule::AssetCreated(Mesh);
    else Package->MarkPackageDirty();
    return Mesh;
}
#include "Lounge.inl"
#include "CouchSets.inl"
void Lights(UWorld* World){
    auto Label=[](AActor* Actor,const TCHAR* Name,bool Interior=true){
        Actor->SetActorLabel(Name);Actor->SetFolderPath(TEXT("Lighting"));Actor->Tags.Add(Interior?TEXT("Day"):TEXT("Practical"));
    };
    auto Panel=[&](const TCHAR* Name,FVector Location,float Power,float Width,float Height,FLinearColor Color){
        auto* Actor=World->SpawnActor<ARectLight>(Location,FRotator(-90,0,0));
        auto* Light=CastChecked<URectLightComponent>(Actor->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetSourceWidth(Width); Light->SetSourceHeight(Height);
        Light->SetLightColor(Color); Light->SetIntensity(Power);
        Light->SetAttenuationRadius(4000); Light->SetCastShadows(true);
        Light->SetIndirectLightingIntensity(1.45f);
        Label(Actor,Name);
    };
    auto Bulb=[&](const TCHAR* Name,FVector Location,float Power,float Radius,FLinearColor Color,bool Day=false){
        auto* Actor=World->SpawnActor<APointLight>(Location,FRotator::ZeroRotator);
        auto* Light=CastChecked<UPointLightComponent>(Actor->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Lumens); Light->SetLightColor(Color);
        Light->SetAttenuationRadius(Radius);Light->SetSourceRadius(65);
        Light->SetIntensity(Power);Light->SetCastShadows(false);Label(Actor,Name,Day);
    };
    Panel(TEXT("Living room diffuser"),{1300,-620,2035},84000,500,475,{1,.87f,.73f});
    Panel(TEXT("Study ceiling"),{2910,550,2030},72000,410,415,{1,.84f,.66f});
    Panel(TEXT("Pantry ceiling"),{4830,520,2040},64000,370,360,{1,.87f,.68f});
    Panel(TEXT("Kitchen ceiling"),{4780,-990,2040},79000,390,380,{.87f,.93f,1});
    Bulb(TEXT("Television spill"),{-100,-960,710},5300,1780,{.30f,.64f,1});
    Bulb(TEXT("Grow light"),{-945,-530,650},1900,920,{1,.44f,.31f});
    Bulb(TEXT("Monitor"),{2120,1040,1020},2350,1200,{.46f,.77f,1});
    Bulb(TEXT("Stove lamp"),{4800,-1870,1130},2700,1320,{1,.59f,.25f});
    Bulb(TEXT("Lounge bounce"),{-420,240,1350},23100,2670,{.81f,.91f,1},true);
    Bulb(TEXT("Floor return"),{1360,110,320},7100,2350,{1,.82f,.66f},true);
    Bulb(TEXT("Kitchen return"),{4670,-175,620},11800,2370,{1,.85f,.76f},true);
    Bulb(TEXT("Low shelf return"),{165,192,222},815,625,{.95f,.79f,.64f},true);
    Bulb(TEXT("Cart fill"),{1340,696,256},2250,1180,{.89f,.87f,1},true);
    Bulb(TEXT("Theater aisle"),{604,114,895},3180,2750,{.53f,.67f,1});
    Bulb(TEXT("Pantry fill"),{4540,728,720},3750,1460,{1,.82f,.68f},true);
    Bulb(TEXT("Shelf wash"),{-640,-135,844},8500,1700,{.66f,.83f,1},true);
    Bulb(TEXT("Walnut desk fill"),{1930,590,832},2600,1130,{1,.71f,.47f},true);
    Bulb(TEXT("Hall return"),{3220,-85,500},7000,2050,{.78f,.87f,1},true);
    auto* PP=World->SpawnActor<APostProcessVolume>();
    PP->SetActorLabel(TEXT("Apartment exposure"));PP->SetFolderPath(TEXT("Lighting"));
    PP->Tags.Add(TEXT("RunnerLook"));PP->bUnbound=true;
    FPostProcessSettings& S=PP->Settings;
    S.bOverride_AutoExposureMethod=true;S.AutoExposureMethod=AEM_Manual;
    S.bOverride_AutoExposureApplyPhysicalCameraExposure=true;S.AutoExposureApplyPhysicalCameraExposure=false;
    S.bOverride_AutoExposureBias=true; S.AutoExposureBias=-4.95f;
    S.bOverride_VignetteIntensity=true; S.VignetteIntensity=.24f;
    S.bOverride_BloomIntensity=true; S.BloomIntensity=.25f;
    S.bOverride_AmbientOcclusionIntensity=true; S.AmbientOcclusionIntensity=1.1f;
    S.bOverride_AmbientOcclusionRadius=true; S.AmbientOcclusionRadius=24.f;
}
// This is also used to patch an existing map. Only the tagged clothing and
// the two new accessories are touched. The old pieces retain their IDs and
// mesh references for recovery and for the simulation's fixed index space.
void PlaceClothing(UWorld* World,const TArray<Item>& Pads){
    TSet<int> Retired;
    for(TActorIterator<AStaticMeshActor> It(World);It;++It){
        const bool Scarf=It->ActorHasTag(TEXT("HRGroup_70"));
        if(!Scarf&&!It->ActorHasTag(TEXT("HRGroup_445"))&&!It->ActorHasTag(TEXT("HRGroup_446"))&&
           !It->ActorHasTag(TEXT("HRGroup_447")))continue;
        for(const FName& Tag:It->Tags){
            const FString Name=Tag.ToString();
            if(!Name.StartsWith(TEXT("HRPiece_")))continue;
            const int Id=FCString::Atoi(*Name+8);
            const bool Expected=Scarf?(Id>=1148&&Id<=1151):(Id>=2352&&Id<=2394);
            if(!Expected||Retired.Contains(Id))throw std::runtime_error("Unexpected clothing ID");
            Retired.Add(Id);
        }
        auto* C=It->GetStaticMeshComponent();
        C->SetVisibility(false);
        C->SetCollisionProfileName(TEXT("NoCollision"));
        C->SetCanEverAffectNavigation(false);
        It->SetActorEnableCollision(false);
        It->SetActorHiddenInGame(true);
    }
    if(Retired.Num()!=47||Pads.Num()!=2)throw std::runtime_error("Incomplete clothing selection");
    for(const Item& Pad:Pads){
        const FName Tag(*FString::Printf(TEXT("HRPad_%d"),Pad.Index));
        AStaticMeshActor* Actor=nullptr;
        for(TActorIterator<AStaticMeshActor> It(World);It;++It)if(It->ActorHasTag(Tag)){
            if(Actor)throw std::runtime_error("Duplicate seat decoration");
            Actor=*It;
        }
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Pad.Path+TEXT(".")+Pad.Name));
        if(!Mesh)throw std::runtime_error("Missing seat decoration");
        if(!Actor){
            Actor=World->SpawnActor<AStaticMeshActor>(Pad.Center,FRotator::ZeroRotator);
            Actor->Tags.Add(Tag);
            Actor->SetActorLabel(Pad.Name.Mid(3));Actor->SetFolderPath(TEXT("Apartment/Dining"));
        }
        auto* C=Actor->GetStaticMeshComponent();
        C->SetStaticMesh(Mesh);
        C->SetCollisionProfileName(TEXT("NoCollision"));
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        Actor->SetActorEnableCollision(false);
    }
    UE_LOG(LogTemp,Display,TEXT("Retained and disabled %d pieces (43 on chairs, 4 scarf), fitted two seat garments."),Retired.Num());
}
void Level(const TArray<Item>& Data,const TArray<Item>& Pads){
    UWorld* World=UEditorLoadingAndSavingUtils::NewBlankMap(false);
    if(!World)throw std::runtime_error("Editor could not create map");
    for(int32 I=0;I<Data.Num();++I){
        const Item& PartInfo=Data[I];
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(PartInfo.Path+TEXT(".")+PartInfo.Name));
        if(!Mesh)throw std::runtime_error("Missing apartment mesh for map");
        auto* Actor=World->SpawnActor<AStaticMeshActor>(PartInfo.Center,FRotator::ZeroRotator);
        Actor->SetActorLabel(PartInfo.Name.Mid(3));Actor->SetFolderPath(FName(*(TEXT("Apartment/")+PartInfo.Zone)));
        Actor->Tags.Add(FName(*FString::Printf(TEXT("HRPiece_%d"),I)));
        Actor->Tags.Add(FName(*FString::Printf(TEXT("HRGroup_%d"),PartInfo.Group)));
        auto* C=Actor->GetStaticMeshComponent();
        C->SetStaticMesh(Mesh);C->SetCollisionProfileName(TEXT("BlockAll")); C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        if((I%400)==0) UE_LOG(LogTemp,Display,TEXT("Placed %d/%d"),I,Data.Num());
    }
    PlaceClothing(World,Pads);
    Lounge::Place(World);
    CouchSets::PlaceSets(World,CouchSets::ExistingSets());
    World->SpawnActor<APlayerStart>(FVector(346,184,625),FRotator(0,80,0));
    Lights(World);
    auto View=[&](const TCHAR* Name,FVector Location,FVector Aim){
        auto* Camera=World->SpawnActor<ACameraActor>(Location,(Aim-Location).Rotation());
        Camera->GetCameraComponent()->SetFieldOfView(87.f);
        Camera->SetActorLabel(Name);Camera->SetFolderPath(TEXT("Reference views"));
    };
    View(TEXT("Living room"),{1690,-310,790},{-70,190,390});
    View(TEXT("Kitchen"),{3910,80,1120},{5060,-490,700});
    View(TEXT("Desk"),{1680,140,1140},{2350,910,870});
    World->EditorViews.SetNum(8);
    for(auto& ViewInfo:World->EditorViews) ViewInfo=FLevelViewportInfo({1690,-310,790},FRotator(-13,164,0),4600.f);
    FStaticMeshCompilingManager::Get().FinishAllCompilation();
    if(!UEditorLoadingAndSavingUtils::SaveMap(World,TEXT("/Game/HouseRunner/Apartment")))throw std::runtime_error("Could not save apartment");
    UE_LOG(LogTemp,Display,TEXT("Saved Apartment with %d individually placed components."),Data.Num());
}
}
void SurveyRunnerCouch(bool Place){ Apartment::CouchSets::Run(Place); }
void BuildRunnerRoom(const FString& Params){
    using namespace Apartment;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("RunnerData/assets/room.d3")))||Bytes.Num()!=164130920)throw std::runtime_error("Bad room bank length");
    const uint32* H=reinterpret_cast<const uint32*>(Bytes.GetData());
    if(H[0]!=0x52483344||H[1]!=4838||H[2]!=3265813||H[3]!=18128493)throw std::runtime_error("Unknown floor plan");
    const auto* Meta=reinterpret_cast<const Part*>(H+4);
    const auto* V=reinterpret_cast<const Packed*>(Meta+H[1]);
    const auto* IX=reinterpret_cast<const uint32*>(V+H[2]);
    UMaterialInterface* Materials[18];
    for(int K=0;K<16;++K){
        const FString Path=FString::Printf(TEXT("/Game/HouseRunner/Materials/MI_Room_%02d.MI_Room_%02d"),K,K);
        Materials[K]=LoadObject<UMaterialInterface>(nullptr,*Path);
        if(!Materials[K])throw std::runtime_error("Run -Materials before -Room");
        Materials[K]->AddToRoot();
    }
    for(int Extra=16;Extra<18;Extra++){
        FString M=Extra==16?TEXT("MI_Pane"):TEXT("MI_DryGlass");
        Materials[Extra]=LoadObject<UMaterialInterface>(nullptr,*(TEXT("/Game/HouseRunner/Materials/")+M+TEXT(".")+M));
        if(!Materials[Extra])throw std::runtime_error("Missing dry glass materials");
        Materials[Extra]->AddToRoot();
    }
    int32 First=0,Last=4837;
    const bool MapOnly=FParse::Param(*Params,TEXT("MapOnly"));
    const bool Clothing=FParse::Param(*Params,TEXT("Clothing"));
    const bool PatchMap=FParse::Param(*Params,TEXT("PlaceClothing"));
    const bool Sculpt=FParse::Param(*Params,TEXT("FidelityModels"));
    if(Sculpt&&(MapOnly||Clothing||PatchMap||!FParse::Param(*Params,TEXT("MeshesOnly"))||
        FParse::Param(*Params,TEXT("PlaceLounge"))||FParse::Param(*Params,TEXT("Lounge"))))
        throw std::runtime_error("FidelityModels requires -Room -MeshesOnly without map or clothing options");
    TMap<int,FBox3f> Shells;
    const TArray<Item> Pads=Underthings::Seats();
    FParse::Value(*Params,TEXT("First="),First);FParse::Value(*Params,TEXT("Last="),Last);
    Wardrobe Clothes;
    TMap<int,TArray<Item>> Centers;
    uint32 Start=0;
    for(int32 I=0;I<int32(H[1]);++I){
        const Part& P=Meta[I];
        if(Sculpt&&PropSculpt::Family(P.Group)){
            FBox3f& Shell=Shells.FindOrAdd(P.Group,FBox3f(ForceInit));
            for(uint32 J=0;J<P.N;++J)if(V[Start+J].Kind==3)Shell+=V[Start+J].P();
        }
        if(Wardrobe::Garment(P.Group)){
            FBox3f Box(ForceInit);
            for(uint32 J=0;J<P.N;++J)Box+=V[Start+J].P();
            Centers.FindOrAdd(P.Group).Add(Item{FString(),FString(),FString(),FVector(Box.GetCenter()),int(P.Group),int(P.Flags),I});
        }
        Start+=P.N;
    }
    TArray<UStaticMesh*> Pending;
    TArray<Item> Data;
    int32 Nanites=0,Built=0;uint32 Base=0,Offset=0;
    FString Report=TEXT("asset,sourceFaces,authoredFaces,curvedFaces,tufts,delta,modeling\n");
    FString Manifest=TEXT("piece,group,flags,triangles,x,y,z,asset\n");
    for(int32 I=0;I<int32(H[1]);++I){
        const Part& P=Meta[I];
        FBox3f Box(ForceInit);
        for(uint32 J=0;J<P.N;++J)Box+=V[Base+J].P();
        const FVector Center(Box.GetCenter());
        FString Area=Zone(Center,P.Flags);
        FString Name=FString::Printf(TEXT("SM_%s_%04d_%04d"),*Area,P.Group,I);
        FString Path=TEXT("/Game/HouseRunner/ApartmentMeshes/")+Area+TEXT("/")+Name;
        Item& PartInfo=Data.Add_GetRef({Area,Name,Path,Center,int(P.Group),int(P.Flags),I});
        Manifest+=FString::Printf(TEXT("%d,%d,%d,%d,%.4f,%.4f,%.4f,%s\n"),I,P.Group,P.Flags,(P.Counts[0][0]+P.Counts[0][1])/3,Center.X,Center.Y,Center.Z,*Path);
        const bool Selected=!Clothing||P.Group==64||P.Group==65||P.Group==68||P.Group==902;
        if(!MapOnly&&Selected&&I>=First&&I<=Last&&(Sculpt?PropSculpt::Selected(P.Group,Box):!FPaths::FileExists(Filename(Path)))){
            if(Wardrobe::Garment(P.Group)&&!Clothes.Parts.Contains(I)){
                Clothes.Parts.Reset();Clothes.Sew(P.Group,Centers.FindChecked(P.Group));
            }
            Pending.Add(Model(PartInfo,P,V+Base,IX+Offset,Base,Materials,Nanites,Report,Clothes,Sculpt?&Shells.FindChecked(P.Group):nullptr));++Built;
            if(Pending.Num()>=40){
                Flush(Pending);
                UE_LOG(LogTemp,Display,TEXT("Apartment piece %d of %d, %d Nanite"),I,H[1],Nanites);
                if(Built%320==0)CollectGarbage(RF_NoFlags);
            }
        }
        Base+=P.N;
        for(auto& L:P.Counts)Offset+=L[0]+L[1];
    }
    if(!Sculpt&&!MapOnly&&(Clothing||(First==0&&Last==4837)))for(const Item& Pad:Pads){
        if(FPaths::FileExists(Filename(Pad.Path)))continue;
        Needle Pattern;
        Underthings::Sew(Pattern,Pad);
        Clothes.Parts.Reset();
        Clothes.Parts.Add(Pad.Index,MoveTemp(Pattern.Faces));
        Pending.Add(Model(Pad,Part{},nullptr,nullptr,0,Materials,Nanites,Report,Clothes));
        ++Built;
    }
    Flush(Pending);
    if(FParse::Param(*Params,TEXT("Lounge")))Lounge::Build(Data,Materials);
    if(FParse::Param(*Params,TEXT("ClothingContacts")))InspectGarmentContacts(Data,Pads);
    if(Base!=H[2]||Offset!=H[3])throw std::runtime_error("Vertex/triangle count mismatch");
    if(Built)FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectDir()/(Sculpt?TEXT("Verification/Fidelity/Models.csv"):Built>=4838?TEXT("Verification/Modeling.csv"):Clothing?TEXT("Verification/Clothing/Revision.csv"):TEXT("Verification/Refit.csv"))));
    if(!Sculpt&&!Clothing)FFileHelper::SaveStringToFile(Manifest,*(FPaths::ProjectDir()/TEXT("Verification/Apartment.csv")));
    UE_LOG(LogTemp,Display,TEXT("Built %d apartment meshes, %d Nanite"),Built,Nanites);
    const bool SetLounge=FParse::Param(*Params,TEXT("PlaceLounge"));
    if(PatchMap||SetLounge){
        const FString Map=TEXT("/Game/HouseRunner/Apartment");
        UWorld* World=UEditorLoadingAndSavingUtils::LoadMap(FPackageName::LongPackageNameToFilename(Map,FPackageName::GetMapPackageExtension()));
        if(!World)throw std::runtime_error("Could not load apartment");
        if(PatchMap)PlaceClothing(World,Pads);
        if(SetLounge)Lounge::Place(World);
        FStaticMeshCompilingManager::Get().FinishAllCompilation();
        if(!UEditorLoadingAndSavingUtils::SaveMap(World,Map))throw std::runtime_error("Apartment patch save failed");
    }else if(!Clothing&&!FParse::Param(*Params,TEXT("MeshesOnly"))&&Last==4837)Level(Data,Pads);
    for(auto* Material:Materials)Material->RemoveFromRoot();
}
