// Companion to Art/Wardrobe/fit.py. Independent parent graphs and instances
// avoid changing any shared apartment shader, texture or parameter.
void BuildRunnerCouchMaterials(bool Update)
{
    using namespace RunnerMaterials;
    TUniquePtr<FArchive> Source(IFileManager::Get().CreateFileReader(*(FPaths::ProjectDir()/TEXT("Art/Wardrobe/Swatches.bin"))));
    if(!Source)throw std::runtime_error("Missing couch swatches");
    auto Number=[&](){int32 N=0;*Source<<N;return N;};
    auto Label=[&](){
        ANSICHAR Data[49]={};
        Source->Serialize(Data,48);
        return FString(ANSI_TO_TCHAR(Data));
    };
    if(Number()!=20261228||Number()!=7)throw std::runtime_error("Unknown swatch format");
    const FString Folder=TEXT("CouchSets/");
    TArray<UTexture2D*> Textures;
    for(int Index=0;Index<7;++Index){
        const FString Name=Folder+TEXT("T_")+Label();
        const int W=Number(),H=Number();
        if(W<=0||W>2048||H<=0||H>2048)throw std::runtime_error("Bad fabric dimensions");
        TArray<uint8> Pixels;
        Pixels.SetNumUninitialized(W*H*4);
        Source->Serialize(Pixels.GetData(),Pixels.Num());
        if(Source->IsError())throw std::runtime_error("Short fabric map");
        UTexture2D* Tex=Existing<UTexture2D>(Name);
        if(!Tex||Update){
            if(!Tex)Tex=Create<UTexture2D>(Name);
            else Tex->PreEditChange(nullptr);
            Tex->Source.Init(W,H,1,1,TSF_BGRA8,Pixels.GetData());
            Tex->SRGB=true;
            Tex->CompressionSettings=TC_BC7;
            Tex->NeverStream=true;
            Tex->VirtualTextureStreaming=false;
            Tex->MipGenSettings=TMGS_Sharpen2;
            Tex->AddressX=TA_Wrap;
            Tex->AddressY=W>H?TA_Clamp:TA_Wrap;
            Tex->PostEditChange();
            Save(Tex);
        }
        Textures.Add(Tex);
    }
    UMaterial* Parents[2]={};
    for(int Air=0;Air<2;Air++){
        const FString Key=Folder+(Air?TEXT("M_FineNylon"):TEXT("M_SatinAndFindings"));
        Parents[Air]=Existing<UMaterial>(Key);
        if(Parents[Air]&&!Update)continue;
        UMaterial* M=Parents[Air]=WorkingParent(*Key);
        M->TwoSided=true;
        M->SetShadingModel(MSM_DefaultLit);
        if(Air){
            M->BlendMode=BLEND_Translucent;
            M->TranslucencyLightingMode=TLM_SurfacePerPixelLighting;
            M->TranslucencyPass=MTP_BeforeDOF;
            M->RefractionMethod=RM_None;
        }
        FGraph G{M};
        auto* Weave=G.Sample(TEXT("Textile"),Textures[1],G.UV(0,-1640,-520),-1330,-520);
        Expr* Tint=G.Color(TEXT("Dye"),FLinearColor::White,-970,-800);
        Expr* Color=G.Product(Tint,Weave,-950,-290);
        G.Output(MP_Specular,G.Scalar(TEXT("Specular"),Air?.62f:.50f,-560,0,1));
        G.Output(MP_Roughness,G.Scalar(TEXT("Roughness"),.4f,-560,-175,1));
        if(Air){
            auto* Strand=G.Node<UMaterialExpressionMultiply>(-945,300);
            Strand->A.Connect(4,Weave);
            Strand->B.Connect(0,G.Scalar(TEXT("Coverage"),.35f,-1340,260,1));
            // An oblique view crosses more threads. Keep the lace cutouts open.
            auto* Edge=G.Node<UMaterialExpressionFresnel>(-1660,690);
            Edge->Exponent=1.18f;
            Edge->BaseReflectFraction=0.f;
            auto* Gain=G.Product(Edge,G.Scalar(TEXT("EdgeDensity"),1.05f,-1650,915,2),-1270,755);
            auto* Factor=G.Node<UMaterialExpressionAdd>(-930,690);
            Factor->A.Connect(0,Gain);
            Factor->ConstB=1.f;
            G.Output(MP_Opacity,G.Product(Strand,Factor,-520,410));
            // Grazing angles show the pale fibre surface above the dye. This
            // contribution is lit by the room and disappears in darkness.
            auto* Fibre=G.Product(Edge,G.Scalar(TEXT("FilamentSheen"),.24f,-1770,-1180,1),-1410,-1120);
            Color=G.Sum(Color,G.Product(Fibre,Weave,-910,-1050),-455,-775);
        }else G.Output(MP_Metallic,G.Scalar(TEXT("Metal"),0,-560,200,1));
        G.Output(MP_BaseColor,Color);
        G.Finish();
    }
    for(int K=0;K<20;K++){
        const FString Name=Folder+TEXT("MI_")+Label();
        const int Tex=Number(),Air=Number();
        float P[6];
        Source->Serialize(P,sizeof(P));
        if(Source->IsError()||!Textures.IsValidIndex(Tex)||Air<0||Air>1)throw std::runtime_error("Invalid fabric swatch");
        auto* MI=Existing<UMaterialInstanceConstant>(Name);
        if(MI&&!Update)continue;
        if(!MI)MI=Create<UMaterialInstanceConstant>(Name);
        else MI->PreEditChange(nullptr);
        if(Name.EndsWith(TEXT("Garnet_Embroidery"))){P[0]=.82f;P[1]=.037f;P[2]=.115f;}
        MI->SetParentEditorOnly(Parents[Air],false);
        MI->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Dye")),FLinearColor(P[0],P[1],P[2],1));
        MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Textile")),Textures[Tex]);
        MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Roughness")),P[3]);
        MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(Air?TEXT("Coverage"):TEXT("Metal")),Air?P[4]:P[5]);
        if(Air){
            const bool DarkHose=Name.EndsWith(TEXT("Garnet_Nylon"));
            MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("FilamentSheen")),DarkHose?.76f:.135f);
            MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(TEXT("EdgeDensity")),DarkHose?1.45f:.81f);
        }
        MI->PostEditChange();
        Save(MI);
    }
}
