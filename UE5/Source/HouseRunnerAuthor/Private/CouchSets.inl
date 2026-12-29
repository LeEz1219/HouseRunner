// Called from RunnerRoom.cpp in namespace Apartment. Use the saved map transforms,
// including any placed mesh edits, to sample the support and accessory surfaces.
namespace CouchSets {
const FString Root=TEXT("/Game/HouseRunner/CouchSets/");
int Number(const AActor* Actor,const FString& Prefix){
    for(auto Name:Actor->Tags){
        const FString S=Name.ToString();
        if(S.StartsWith(Prefix))return FCString::Atoi(*S+Prefix.Len());
    }
    return -1;
}
void Survey(UWorld* World,const FString& Stem){
    const FString Dir=FPaths::ProjectDir()/TEXT("Verification/Wardrobe");
    IFileManager::Get().MakeDirectory(*Dir,true);
    TUniquePtr<FArchive> Out(IFileManager::Get().CreateFileWriter(*(Dir/(Stem+TEXT(".bin")))));
    if(!Out)throw std::runtime_error("Cannot write sectional survey");
    TArray<FString> Inventory;
    int Count=0;
    for(TActorIterator<AStaticMeshActor> It(World);It;++It){
        UStaticMeshComponent* C=It->GetStaticMeshComponent();
        UStaticMesh* Mesh=C->GetStaticMesh();
        if(!Mesh) continue;
        const int Group=Number(*It,TEXT("HRGroup_"));
        const int Lounge=Number(*It,TEXT("HRLounge_"));
        const int Outfit=Number(*It,TEXT("HRSet_"));
        const int Piece=Number(*It,TEXT("HRPiece_"));
        const FTransform Transform=C->GetComponentTransform();
        FString Tags;
        for(auto T:It->Tags)Tags+=T.ToString()+TEXT("|");
        FString Mats;
        for(int M=0;M<C->GetNumMaterials();M++)Mats+=GetPathNameSafe(C->GetMaterial(M))+TEXT("|");
        Inventory.Add(FString::Printf(TEXT("%s\t%s\t%s\t%s\t%s\t%s\t%d%d%d%d%d\t%s"),*It->GetName(),*Tags,*It->GetFolderPath().ToString(),
            *Transform.ToString(),*Mesh->GetPathName(),*Mats,int(C->IsVisible()),int(It->IsHidden()),int(It->GetActorEnableCollision()),
            int(C->CanEverAffectNavigation()),int(C->GetGenerateOverlapEvents()),*C->GetCollisionProfileName().ToString()));
        if(It->IsHidden()||!C->IsVisible())continue;
        const FBox Box=C->Bounds.GetBox();
        if(!Box.Intersect(FBox(FVector(-1180,260,150),FVector(862,1080,810))) && !(Lounge>=1300&&Lounge<=1305))continue;
        int Id=Outfit>=0?Outfit:(Lounge>=0?Lounge:Group);
        if(Id<0)continue;
        const auto* D=Mesh->GetMeshDescription(0);
        if(!D)throw std::runtime_error("Missing sectional source");
        int N=D->Triangles().Num(), PartId=Piece;
        *Out<<Id<<PartId<<N;
        for(auto Triangle:D->Triangles().GetElementIDs())
            for(auto V:D->GetTriangleVertices(Triangle)){
                FVector3f P(Transform.TransformPosition(FVector(D->GetVertexPosition(V))));
                Out->Serialize(&P,sizeof(P));
            }
        Count+=N;
    }
    Inventory.Sort();
    FFileHelper::SaveStringArrayToFile(Inventory,*(Dir/(Stem+TEXT(".tsv"))),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    UE_LOG(LogTemp,Display,TEXT("Wardrobe: exported %d faces, %d placed meshes"),Count,Inventory.Num());
}
struct Garment{
    FString Name;
    FVector Pivot;
    int Id;
    UStaticMesh* Mesh;
};
TArray<Garment> Import(){
    TUniquePtr<FArchive> Source(IFileManager::Get().CreateFileReader(*(FPaths::ProjectDir()/TEXT("Art/Wardrobe/Fitted.bin"))));
    if(!Source)throw std::runtime_error("No fitted patterns");
    auto ReadInt=[&](){int32 Value=0;*Source<<Value;return Value;};
    auto Label=[&](){
        ANSICHAR Data[49]={};
        Source->Serialize(Data,48);
        return FString(ANSI_TO_TCHAR(Data));
    };
    if(ReadInt()!=20261228||ReadInt()!=10)throw std::runtime_error("Unrecognized couch set");
    BuildRunnerCouchMaterials(false);
    TArray<Garment> Out;
    TArray<UStaticMesh*> Pending;
    struct Point {FVector3f P,N;FVector2f UV;};
    static_assert(sizeof(Point)==32);
    for(int K=0;K<10;K++){
        const FString Name=Label();
        const int Id=ReadInt(),Sections=ReadInt();
        if(Id!=1400+K || Sections<1||Sections>10)throw std::runtime_error("Invalid couch set ID");
        const bool Pearl=Id>=1405;
        const FVector Pivot=Pearl?FVector(-830,532,575):FVector(472,740,458);
        const FString ShortName=TEXT("SM_")+Name, Path=Root+ShortName;
        UStaticMesh* Mesh=FPackageName::DoesPackageExist(Path)?
            LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+ShortName)):nullptr;
        const bool Existing=Mesh!=nullptr;
        if(Existing){
            FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
            Mesh->PreEditChange(nullptr);
            Mesh->GetStaticMaterials().Reset();
        }else{
            Mesh=NewObject<UStaticMesh>(CreatePackage(*Path),*ShortName,RF_Public|RF_Standalone|RF_Transactional);
            Mesh->InitResources();
            Mesh->AddSourceModel();
        }
        Mesh->AddToRoot();
        Mesh->SetLightingGuid();
        FMeshDescription D;
        FStaticMeshAttributes A(D); A.Register();
        auto Pos=A.GetVertexPositions();
        auto Norm=A.GetVertexInstanceNormals();
        auto Tan=A.GetVertexInstanceTangents();
        auto Sign=A.GetVertexInstanceBinormalSigns();
        auto Col=A.GetVertexInstanceColors();
        auto UV=A.GetVertexInstanceUVs(); UV.SetNumChannels(1);
        auto Slots=A.GetPolygonGroupMaterialSlotNames();
        for(int J=0;J<Sections;J++){
            const FString Finish=Label();
            const FString M=(Pearl?TEXT("MI_Pearl_"):TEXT("MI_Garnet_"))+Finish;
            auto* Material=LoadObject<UMaterialInterface>(nullptr,*(TEXT("/Game/HouseRunner/Materials/CouchSets/")+M+TEXT(".")+M));
            if(!Material)throw std::runtime_error("Missing couch-set material");
            const FName Slot(*Finish);
            Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,Slot,Slot));
            const FPolygonGroupID Section=D.CreatePolygonGroup(); Slots[Section]=Slot;
            const int Count=ReadInt(),Tris=ReadInt();
            if(Count<=0||Count>100000||Tris<=0||Tris>200000)throw std::runtime_error("Bad panel count");
            TArray<Point> Points;Points.SetNumUninitialized(Count);
            TArray<int32> Indices;Indices.SetNumUninitialized(Tris*3);
            Source->Serialize(Points.GetData(),Count*sizeof(Point));
            Source->Serialize(Indices.GetData(),Indices.Num()*sizeof(int32));
            if(Source->IsError())throw std::runtime_error("Incomplete pattern");
            TArray<FVertexID> Vertices;
            for(auto& Q:Points){
                const auto V=D.CreateVertex();
                Pos[V]=Q.P-FVector3f(Pivot);
                Vertices.Add(V);
            }
            for(int I=0;I<Indices.Num();I+=3){
                int* Order=&Indices[I];
                for(int L=0;L<3;L++)if(!Points.IsValidIndex(Order[L]))throw std::runtime_error("Invalid panel index");
                const auto& P=Points[Order[0]];
                const auto& B=Points[Order[1]];
                const auto& C=Points[Order[2]];
                const V3 E=B.P-P.P,F=C.P-P.P;
                V3 Face=(F^E).GetSafeNormal(1.e-15f);
                if(Face.IsNearlyZero())throw std::runtime_error("Collapsed garment triangle");
                if((Face|(P.N+B.N+C.N))<0){Swap(Order[1],Order[2]);Face=-Face;}
                const FVector2f U=B.UV-P.UV,V=C.UV-P.UV;
                const float Flip=U.X*V.Y-U.Y*V.X>=0?1.f:-1.f;
                const V3 Axis=((E*V.Y-F*U.Y)*Flip).GetSafeNormal(1.e-18f);
                const V3 Weft=((F*U.X-E*V.X)*Flip).GetSafeNormal(1.e-18f);
                TArray<FVertexInstanceID,TInlineAllocator<3>> Corners;
                for(int L=0;L<3;L++){
                    const Point& Q=Points[Order[L]];
                    const auto VI=D.CreateVertexInstance(Vertices[Order[L]]);
                    Corners.Add(VI);
                    V3 N=Q.N.GetSafeNormal(1.e-12f,Face);
                    if((N|Face)<.14f)N=Face;
                    V3 T=(Axis-N*(Axis|N)).GetSafeNormal(1.e-8f);
                    if(T.SizeSquared()<.99f||FMath::Abs(N|T)>.001f){V3 Other;N.FindBestAxisVectors(T,Other);}
                    Norm[VI]=N;Tan[VI]=T;Sign[VI]=((N^T)|Weft)>0?1.f:-1.f;
                    Col[VI]=FVector4f(1,1,1,1);
                    UV.Set(VI,0,Q.UV);
                }
                D.CreateTriangle(Section,Corners);
            }
        }
        auto& Settings=Mesh->GetSourceModel(0).BuildSettings;
        Settings.bRecomputeNormals=false; Settings.bRecomputeTangents=false;
        Settings.bUseHighPrecisionTangentBasis=true; Settings.bUseFullPrecisionUVs=true;
        Settings.bGenerateLightmapUVs=false; Settings.bRemoveDegenerates=true;
        Settings.DistanceFieldResolutionScale=0.f;
        Mesh->CreateMeshDescription(0,MoveTemp(D)); Mesh->CommitMeshDescription(0);
        if(!Existing)Mesh->CreateBodySetup();
        Mesh->GetBodySetup()->CollisionTraceFlag=CTF_UseSimpleAsComplex;
        Mesh->GetBodySetup()->DefaultInstance.SetCollisionProfileName(TEXT("NoCollision"));
        Mesh->MarkAsNotHavingNavigationData();
        if(!Existing)FAssetRegistryModule::AssetCreated(Mesh);
        else Mesh->MarkPackageDirty();
        Out.Add({Name,Pivot,Id,Mesh});
        Pending.Add(Mesh);
    }
    Flush(Pending);
    return Out;
}
void PlaceSets(UWorld* World,const TArray<Garment>& Sets){
    TMap<int,AStaticMeshActor*> Existing;
    TSet<int> Old;
    for(TActorIterator<AStaticMeshActor> It(World);It;++It){
        const int Id=Number(*It,TEXT("HRSet_"));
        if(Id>=0){
            if(Id<1400||Id>=1410||Existing.Contains(Id))throw std::runtime_error("Unexpected couch addition");
            Existing.Add(Id,*It);
        }
        int G=Number(*It,TEXT("HRGroup_"));
        if(G!=64&&G!=65)continue;
        int P=Number(*It,TEXT("HRPiece_"));
        if(Old.Contains(P)||P<1085||P>1127||((P<1097)!=(G==64)))throw std::runtime_error("Unexpected couch garment");
        Old.Add(P);
        auto* C=It->GetStaticMeshComponent();
        C->SetVisibility(false);
        C->SetCollisionProfileName(TEXT("NoCollision"));
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        It->SetActorEnableCollision(false);
        It->SetActorHiddenInGame(true);
    }
    if(Old.Num()!=43||Sets.Num()!=10)throw std::runtime_error("Incomplete couch wardrobe");
    for(auto& E:Sets){
        auto* A=Existing.FindRef(E.Id);
        if(!A){
            A=World->SpawnActor<AStaticMeshActor>(E.Pivot,FRotator::ZeroRotator);
            A->Tags.Add(FName(*FString::Printf(TEXT("HRSet_%d"),E.Id)));
            if(E.Id<1405)A->Tags.Add(TEXT("HRSupport_58"));
            else for(int G:{68,902,63,52,61})A->Tags.Add(FName(*FString::Printf(TEXT("HRSupport_%d"),G)));
            A->SetActorLabel(E.Name);
            A->SetFolderPath(TEXT("Apartment/Sectional/CouchSets"));
        }
        auto* C=A->GetStaticMeshComponent();
        C->SetStaticMesh(E.Mesh);
        C->SetCollisionProfileName(TEXT("NoCollision"));
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        A->SetActorEnableCollision(false);
    }
    UE_LOG(LogTemp,Display,TEXT("Wardrobe: 43 retained inactive pieces, 10 fitted accessories."));
}

TArray<Garment> ExistingSets(){
    const TCHAR* Names[]={TEXT("Garnet_LeftStocking"),TEXT("Garnet_RightStocking"),TEXT("Garnet_Balconette"),
        TEXT("Garnet_Tanga"),TEXT("Garnet_Suspender"),TEXT("Pearl_LeftStocking"),TEXT("Pearl_Plunge"),
        TEXT("Pearl_RightStocking"),TEXT("Pearl_HighCut"),TEXT("Pearl_Suspender")};
    TArray<Garment> Sets;
    for(int I=0;I<10;I++){
        const FString ShortName=FString(TEXT("SM_"))+Names[I];
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Root+ShortName+TEXT(".")+ShortName));
        if(!Mesh)throw std::runtime_error("Couch-set package missing");
        Sets.Add({Names[I],I<5?FVector(472,740,458):FVector(-830,532,575),1400+I,Mesh});
    }
    return Sets;
}
void Run(bool Place){
    const FString Map=TEXT("/Game/HouseRunner/Apartment");
    UWorld* World=UEditorLoadingAndSavingUtils::LoadMap(FPackageName::LongPackageNameToFilename(Map,FPackageName::GetMapPackageExtension()));
    if(!World)throw std::runtime_error("Apartment not loaded");
    if(Place){
        PlaceSets(World,Import());
        FStaticMeshCompilingManager::Get().FinishAllCompilation();
        if(!UEditorLoadingAndSavingUtils::SaveMap(World,Map))throw std::runtime_error("Couch map save failed");
    }
    // A read-only survey of a fitted level must not overwrite the original baseline.
    bool Fitted=Place;
    if(!Fitted)for(TActorIterator<AStaticMeshActor> It(World);It;++It){
        if(Number(*It,TEXT("HRSet_"))>=0){ Fitted=true; break; }
    }
    Survey(World,Fitted?TEXT("After"):TEXT("Before"));
}
}

