// Decorations are independent non-blocking actors. All coordinates are in
// apartment units (one centimetre in the game represents a millimetre).
namespace Lounge {
using ClothingAudit::Surface;
struct Entry {
    int Id, Support;
    const TCHAR* Name;
    FVector Pivot;
    float Angle=0;
    V3 Normal=V3::ZeroVector;
    float W=0,H=0;
    const TCHAR* Series=nullptr;
    int Panel=0, Wall=0;
    Item Asset() const {
        FString Mesh=FString(TEXT("SM_"))+Name;
        return {TEXT("Lounge"),Mesh,TEXT("/Game/HouseRunner/Lounge/")+Mesh,Pivot,Id,0,Id};
    }
};
const Entry Layout[]={
    {1300,55,TEXT("PeacockBalconette"),{-201,689,458},2.796f},
    {1301,61,TEXT("PeacockTanga"),{-1101,142,458},1.535f},
    {1302,55,TEXT("OrchidWand"),{6,696,458},1.119f},
    {1303,61,TEXT("CoralBullet"),{-880,-16,458},-.26f},
    {1304,55,TEXT("LeatherFlogger"),{-224,931,458},.118f},
    {1305,55,TEXT("RidingCrop"),{-178,855,458},3.085f},
    {1310,71,TEXT("FanDance"),{-1350,1010,1600},0,{1,0,0},267,493,TEXT("E"),0,4},
    {1311,72,TEXT("VelvetStars"),{-1350,680,1600},0,{1,0,0},267,493,TEXT("E"),1,4},
    {1312,73,TEXT("Crescent"),{-1350,350,1600},0,{1,0,0},267,493,TEXT("E"),2,4},
    {1313,344,TEXT("Footlights"),{1230,-1920,1470},0,{0,1,0},151,221,TEXT("E"),3,5},
    {1314,400,TEXT("Marina"),{1690,-2410,1450},0,{0,1,0},168,308,TEXT("F"),0,8},
    {1315,401,TEXT("SunHat"),{1980,-2410,1450},0,{0,1,0},168,308,TEXT("F"),1,8},
    {1316,402,TEXT("Emerald"),{2250,-2410,1450},0,{0,1,0},168,308,TEXT("F"),2,8},
    {1317,879,TEXT("SunsetPearls"),{1125,1400,1650},0,{0,-1,0},385,564,TEXT("F"),3,3},
    {1318,880,TEXT("Sunburst"),{1510,1400,1715},0,{0,-1,0},246,146,TEXT("D"),3,3},
    {1319,878,TEXT("PeacockFan"),{-240,1400,1385},0,{0,-1,0},732,488,TEXT("D"),0,3},
    {1320,421,TEXT("Parasols"),{3550,-1260,1622},0,{-1,0,0},600,400,TEXT("D"),1,20},
    {1321,343,TEXT("Moonlight"),{742,-1920,1658},0,{0,1,0},423,282,TEXT("D"),2,5},
    {1322,339,TEXT("CherrySundae"),{-465,-1920,1570},0,{0,1,0},352,470,TEXT("H"),1,5},
    {1323,339,TEXT("Rosie"),{180,-1920,1570},0,{0,1,0},352,470,TEXT("H"),2,5},
    {1324,881,TEXT("Spotlight"),{1985,1400,1290},0,{0,-1,0},484,765,TEXT("G"),0,3},
    {1325,882,TEXT("RoseBouquet"),{2680,1400,1475},0,{0,-1,0},381,493,TEXT("G"),1,3},
    {1326,883,TEXT("LilacBoa"),{3230,1400,1440},0,{0,-1,0},333,548,TEXT("G"),2,3},
    {1327,884,TEXT("Espresso"),{3550,340,1605},0,{-1,0,0},192,275,TEXT("H"),0,19},
    {1328,885,TEXT("TorchSong"),{3550,559,1605},0,{-1,0,0},192,275,TEXT("H"),3,19},
    {1329,886,TEXT("GoldLeaf"),{3550,778,1605},0,{-1,0,0},192,275,TEXT("H"),4,19},
    {1330,887,TEXT("Cabaret"),{3550,997,1605},0,{-1,0,0},192,275,TEXT("H"),5,19},
    {1331,888,TEXT("Roadster"),{3550,340,1260},0,{-1,0,0},192,275,TEXT("J"),0,19},
    {1332,889,TEXT("Polka"),{3550,559,1260},0,{-1,0,0},192,275,TEXT("J"),1,19},
    {1333,890,TEXT("BubbleBath"),{3550,778,1260},0,{-1,0,0},192,275,TEXT("J"),2,19},
    {1334,891,TEXT("Sailboat"),{3550,997,1260},0,{-1,0,0},192,275,TEXT("J"),3,19}
};

template<class T>
T* NewPrintAsset(const FString& Path){
    return NewObject<T>(CreatePackage(*Path),*FPackageName::GetShortName(Path),RF_Public|RF_Standalone|RF_Transactional);
}
void SavePrint(UObject* Object){
    Object->PostEditChange();
    FAssetRegistryModule::AssetCreated(Object);
    UPackage* P=Object->GetOutermost();
    Object->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    if(!UPackage::SavePackage(P,Object,*Filename(P->GetName()),Args))
        throw std::runtime_error("Could not save poster asset");
}
UMaterialInterface* Print(const Entry& E,UMaterialInterface* Parent){
    FString Root=TEXT("/Game/HouseRunner/Lounge/");
    const FString Instance=Root+TEXT("MI_")+E.Name;
    const FString Art=Root+TEXT("T_")+E.Name;
    UTexture2D* Tex=nullptr;
    if(FPaths::FileExists(Filename(Art)))Tex=LoadObject<UTexture2D>(nullptr,*(Art+TEXT(".T_")+E.Name));
    else{
        FImage Full;
        const bool Landscape=E.W>E.H;
        const int Columns=(*E.Series=='H'||*E.Series=='J')?3:2;
        if(!FImageUtils::LoadImage(*(FPaths::ProjectDir()/TEXT("Art/WallSweep")/(FString(TEXT("Series"))+E.Series+TEXT(".png"))),Full)
            ||Full.SizeX<1000||Full.SizeY<1000||E.Panel<0||E.Panel>=2*Columns)
            throw std::runtime_error("Missing or invalid original poster sheet");
        Full.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        // Each poster has an independent mip chain. Inset the source panels to
        // prevent bleeding, and crop to the actual paper ratio before import.
        const int CellW=Full.SizeX/Columns,CellH=Full.SizeY/2;
        const int Width=FMath::Min(CellW-10,FMath::RoundToInt((CellH-10)*E.W/E.H));
        const int Height=FMath::Min(CellH-10,FMath::RoundToInt(Width*E.H/E.W));
        const int Left=(E.Panel%Columns)*CellW+(CellW-Width)/2;
        const int TopRow=(E.Panel/Columns)*CellH+5;
        if(Left+Width>Full.SizeX||TopRow+Height>Full.SizeY)
            throw std::runtime_error("Print crop out of range");
        FImage Panel(Width,Height,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        for(int Y=0;Y<Height;Y++)
            FMemory::Memcpy(Panel.AsBGRA8().GetData()+Y*Width,Full.AsBGRA8().GetData()+(Y+TopRow)*Full.SizeX+Left,Width*sizeof(FColor));
        FImage PrintImage;
        Panel.ResizeTo(PrintImage,Landscape?1024:512,Landscape?512:1024,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        Tex=NewPrintAsset<UTexture2D>(Art);
        Tex->Source.Init(PrintImage.SizeX,PrintImage.SizeY,1,1,TSF_BGRA8,PrintImage.RawData.GetData());
        Tex->CompressionSettings=TC_BC7;
        Tex->SRGB=true;
        Tex->VirtualTextureStreaming=false;
        Tex->NeverStream=true;
        Tex->MipGenSettings=TMGS_Sharpen2;
        Tex->AddressX=Tex->AddressY=TA_Clamp;
        SavePrint(Tex);
    }
    if(!Tex)throw std::runtime_error("Cannot load print texture");
    if(FPaths::FileExists(Filename(Instance)))
        return LoadObject<UMaterialInstanceConstant>(nullptr,*(Instance+TEXT(".MI_")+E.Name));
    auto* M=NewPrintAsset<UMaterialInstanceConstant>(Instance);
    M->SetParentEditorOnly(Parent,false);
    M->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Albedo")),Tex);
    // Denser ink for the sunlit display and desk. Do not change room lights.
    const float PaperValue=E.Wall==19?.40f:(E.Wall==3&&E.Support>=881?.52f:1.f);
    M->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("BaseTint")),
        FLinearColor(PaperValue,PaperValue,PaperValue));
    SavePrint(M);
    return M;
}

void Paper(const Entry& E,Needle& N){
    const V3 Right(E.Normal.Y,-E.Normal.X,0);
    auto Point=[&](float U,float V){
        const float Ripple=.22f*(1+Wave(U*7+V*4+E.Id))*Wave(UE_PI*V);
        float Curl=(2.2f+1.6f*Wave(U*5+E.Id))*FMath::Pow(V,19.f);
        return V3(E.Pivot)+Right*(E.W*(U-.5f))+V3(0,0,E.H*(.5f-V))+E.Normal*(.63f+Ripple+Curl);
    };
    N.Patch(32,48,0xfff3d7,Point,E.Normal,.33f,14);
    for(auto& T:N.Faces){
        if((T.A.N|E.Normal)<.5f){T.K=0;continue;}
        for(Corner* C:{&T.A,&T.B,&T.C}){
            const V3 R=C->P-V3(E.Pivot);
            C->Atlas=FVector2f(.5f+(R|Right)/E.W,.5f-R.Z/E.H);
        }
    }
    for(float U:{.041f,.959f})for(float V:{.026f,.974f})
        N.Stud(Point(U,V),E.Normal,E.W*.0105f,1.35f,0xf2cb92);
}

// Vertical first hit on the actual authored cushion, including its rounded lip.
float Top(const Surface& S,float X,float Y,int Node=0){
    const auto& B=S.Tree[Node];
    if(X<B.Box.Min.X||X>B.Box.Max.X||Y<B.Box.Min.Y||Y>B.Box.Max.Y)return -1000;
    if(B.Left>=0)return FMath::Max(Top(S,X,Y,B.Left),Top(S,X,Y,B.Right));
    float Height=-1000;
    for(int I=B.Lo;I<B.Hi;I++){
        const V3* P=S.Faces[I].P;
        const V3 A=P[1]-P[0],D=P[2]-P[0];
        const float Den=A.X*D.Y-A.Y*D.X;
        if(FMath::Abs(Den)<1.e-7f)continue;
        const float U=((X-P[0].X)*D.Y-(Y-P[0].Y)*D.X)/Den;
        const float V=((Y-P[0].Y)*A.X-(X-P[0].X)*A.Y)/Den;
        if(U>=-.0001f&&V>=-.0001f&&U+V<=1.0001f)
            Height=FMath::Max(Height,P[0].Z+U*A.Z+V*D.Z);
    }
    return Height;
}
void Peacock(Corner& C){
    using namespace Underthings;
    auto Recolor=[&](uint32 From,uint32 To){
        const auto Sample=Dye(From);
        float Ratio=C.Tint.R/Sample.R;
        if(!(Sample*Ratio).Equals(C.Tint,.001f))return false;
        C.Tint=Dye(To)*Ratio;
        return true;
    };
    if(Recolor(Silk,0x159eaa)||Recolor(Wine,0x115165)||Recolor(Rose,0x95e7d9))return;
    if(Recolor(Velvet,0x112f45)||Recolor(Thread,0x294e5d))return;
    Recolor(Lace,0x181529);
}
void Arrange(const Entry& E,Needle& N,const Surface& Cushion){
    switch(E.Id){
        case 1300:Underthings::Balconette(N);break;
        case 1301:Underthings::Bikini(N);break;
        case 1302:LoungeWand(N);break;
        case 1303:LoungeBullet(N);break;
        case 1304:LoungeFlogger(N);break;
        case 1305:LoungeCrop(N);break;
    }
    const V3 X(FMath::Cos(E.Angle),Wave(E.Angle),0),Y(-X.Y,X.X,0);
    auto Rotate=[&](V3 V){return X*V.X+Y*V.Y+V3(0,0,V.Z);};
    const bool Rigid=E.Id==1302||E.Id==1303;
    // Pitch the two rigid shells between the padded heel and nose contacts.
    // The final offset is a single translation of the complete rigid body.
    const float Heel=E.Id==1302?-94.f:-53.f, Toe=E.Id==1302?83.f:14.f;
    auto SeatZ=[&](float D){
        return Top(Cushion,E.Pivot.X+D*X.X,E.Pivot.Y+D*X.Y);
    };
    const float Pitch=Rigid?FMath::Atan2(SeatZ(Toe)-SeatZ(Heel),Toe-Heel):0;
    auto Tip=[&](V3 V){
        const float S=Wave(Pitch),C=FMath::Cos(Pitch);
        return V3(V.X*C-V.Z*S,V.Y,V.X*S+V.Z*C);
    };
    float Rest=-1000;
    for(auto& T:N.Faces)for(Corner* C:{&T.A,&T.B,&T.C}){
        auto& P=C->P;
        if(E.Id<=1301){
            Peacock(*C);
            if(E.Id==1301){
                // Draw the high waist in and gather the loose fabric on the sides.
                P.X*=.94f; P.Y*=.62f;
                P.Z+=1.8f*(1+Wave(.138f*P.Y+.06f*P.X))*Bell((P.Y+19)/36);
            }else{
                P.X*=.94f; P.Y*=.94f;
                P.Y+=5.7f*Wave(P.X*.027f);
                P.Z*=.89f;
            }
        }
        P=Rotate(Tip(P))+V3(E.Pivot.X,E.Pivot.Y,0);
        C->N=Rotate(Tip(C->N));
        const float Z=Top(Cushion,P.X,P.Y);
        if(Z<430||Z>470)throw std::runtime_error("Outside upholstery");
        if(Rigid)Rest=FMath::Max(Rest,Z-P.Z);
        else P.Z=Z+.38f+.5f*(P.Z+FMath::Sqrt(P.Z*P.Z+.05f));
    }
    if(Rigid)for(auto& T:N.Faces)for(Corner* C:{&T.A,&T.B,&T.C})C->P.Z+=Rest+.26f;
}

void Build(const TArray<Item>& Data,UMaterialInterface** Materials){
    TMap<int,Surface> Geometry;
    auto Read=[&](int Id)->const Surface&{
        if(auto* Found=Geometry.Find(Id))return *Found;
        Surface& S=Geometry.Add(Id);
        for(const auto& PartInfo:Data)if(PartInfo.Group==Id)S.Read(PartInfo);
        if(!S.Faces.Num())throw std::runtime_error("Missing lounge audit group");
        S.Build(0,S.Faces.Num());
        return S;
    };
    FString Report=TEXT("asset,sourceFaces,authoredFaces,curvedFaces,tufts,delta,modeling\n");
    int32 Nanites=0;
    TArray<UStaticMesh*> Batch;
    for(auto& E:Layout){
        const auto A=E.Asset();
        if(FPaths::FileExists(Filename(A.Path))){
            // A missing source texture can be rebuilt without resaving the paper or its material.
            if(E.Wall&&!FPaths::FileExists(Filename(FString(TEXT("/Game/HouseRunner/Lounge/T_"))+E.Name)))
                Print(E,Materials[14]);
            continue;
        }
        Needle Pattern;
        auto* Parent=Materials[14];
        if(E.Wall){
            Paper(E,Pattern);
            Materials[14]=Print(E,Parent);
            if(!Materials[14])throw std::runtime_error("Missing poster material");
        }else Arrange(E,Pattern,Read(E.Support));
        Wardrobe Parts;
        Parts.Parts.Add(E.Id,MoveTemp(Pattern.Faces));
        Batch.Add(Model(A,Part{},nullptr,nullptr,0,Materials,Nanites,Report,Parts));
        Materials[14]=Parent;
    }
    const FString Base=FPaths::ProjectDir()/TEXT("Verification/WallSweep");
    if(Batch.Num())FFileHelper::SaveStringToFile(Report,*(Base/TEXT("Modeling.csv")));
    Flush(Batch);
    FString Checks=TEXT("subject,other,crossings,insideSamples,closestSampleMM,exampleX,exampleY,exampleZ\n");
    int Count=0;
    for(const auto& E:Layout){
        Surface Object;
        Object.Read(E.Asset());
        Object.Build(0,Object.Faces.Num());
        auto Test=[&](int Other,bool Depth){
            ClothingAudit::Results R;
            R.Evaluate(Object,Read(Other),Depth);
            auto& Hit=R.Summary;
            Count+=Hit.Count;
            Checks+=FString::Printf(TEXT("%d,%d,%d,%d,%.4f,%.3f,%.3f,%.3f\n"),E.Id,Other,Hit.Count,R.InsideCount,
                FMath::Sqrt(R.NearestSquared),Hit.Example.X,Hit.Example.Y,Hit.Example.Z);
        };
        if(E.Wall){
            Test(E.Wall,true);
            for(int G:{78,893,894})Test(G,false);
            if(E.Wall==5)for(int G:{337,340,341,342,345,346})Test(G,false);
            if(E.Wall==20)for(int G:{403,404})Test(G,false);
            if(E.Wall==3&&E.Support>=881)for(int G:{435,436})Test(G,false);
        }else{
            for(int G:{51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,901,902,903,904,905,906,907,908})
                Test(G,G==E.Support);
        }
        for(const auto& Prev:Layout){
            if(Prev.Id==E.Id)break;
            Test(Prev.Id,false);
        }
        Geometry.Add(E.Id,MoveTemp(Object));
    }
    FFileHelper::SaveStringToFile(Checks,*(Base/TEXT("Contacts.csv")));
    UE_LOG(LogTemp,Display,TEXT("Lounge audit: %d crossing pairs"),Count);
}

void Place(UWorld* World){
    TSet<int> Visited;
    int Disabled=0;
    for(const auto& E:Layout){
        const FName Tag(*FString::Printf(TEXT("HRLounge_%d"),E.Id));
        const FName Original(*FString::Printf(TEXT("HRGroup_%d"),E.Support));
        // Two prints flank the lanyards in the old chart location.
        const bool Retire=E.Wall && !Visited.Contains(E.Support);
        if(Retire)Visited.Add(E.Support);
        AStaticMeshActor* Actor=nullptr;
        for(TActorIterator<AStaticMeshActor> It(World);It;++It){
            if(Retire&&It->ActorHasTag(Original)){
                auto* C=It->GetStaticMeshComponent();
                C->SetVisibility(false);
                C->SetCollisionProfileName(TEXT("NoCollision"));
                C->SetCanEverAffectNavigation(false);
                It->SetActorEnableCollision(false);
                It->SetActorHiddenInGame(true);
                Disabled++;
            }
            if(It->ActorHasTag(Tag)){
                if(Actor)throw std::runtime_error("Duplicate lounge decoration");
                Actor=*It;
            }
        }
        const auto A=E.Asset();
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(A.Path+TEXT(".")+A.Name));
        if(!Mesh)throw std::runtime_error("Generate lounge assets first");
        if(!Actor){
            Actor=World->SpawnActor<AStaticMeshActor>(E.Pivot,FRotator::ZeroRotator);
            Actor->Tags.Add(Tag);
            const FString Association=E.Wall?FString::Printf(TEXT("HRPoster_%d"),E.Support)
                                             :FString::Printf(TEXT("HRSupport_%d"),E.Support);
            Actor->Tags.Add(FName(*Association));
            Actor->SetActorLabel(E.Name);
            Actor->SetFolderPath(E.Wall?TEXT("Apartment/Prints"):TEXT("Apartment/Sectional"));
        }else Actor->SetActorLocation(E.Pivot);
        auto* C=Actor->GetStaticMeshComponent();
        C->SetStaticMesh(Mesh);
        C->SetCollisionProfileName(TEXT("NoCollision"));
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        Actor->SetActorEnableCollision(false);
    }
    if(Disabled!=99)throw std::runtime_error("Incomplete wall art selection");
    UE_LOG(LogTemp,Display,TEXT("Lounge: retained and disabled %d original pieces, placed 25 prints and 6 props."),Disabled);
}
} // Lounge
