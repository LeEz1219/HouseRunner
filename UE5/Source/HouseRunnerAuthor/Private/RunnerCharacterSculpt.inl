// Joint-level ornaments and skin relief. All detail is committed in the
// editor's MeshDescription and follows the surface's rigid part in play.
FColor Dye(FColor C,double Gain){
    auto Channel=[&](uint8 V){return uint8(FMath::Clamp(FMath::RoundToInt(V*Gain),0,255));};
    return {Channel(C.R),Channel(C.G),Channel(C.B),C.A};
}

FVector SurfaceAxis(const FVector& DirectionHint,const FVector& N){
    const FVector T=DirectionHint-N*(DirectionHint|N);
    if(!T.IsNearlyZero())return T.GetSafeNormal();
    FVector X,Y;
    N.FindBestAxisVectors(X,Y);
    return X;
}

// A keel, two bevels and tapered rim on each scale. Its perimeter lies
// below the supporting surface to keep the edges closed as the actor moves.
void CarveScute(FModel& Out,const FPoint& Root,double Width,double Length,double Lift,
                FVector Along,FColor Edge,bool Iridescent) {
    ++Out.Details.Plates;
    const FVector Axis=SurfaceAxis(Along,Root.Normal);
    const FVector Across=Root.Normal^Axis;
    const int32 Base=Out.Vertices.Num();
    constexpr double Widths[]={.39,.92,1.,.70,.10};
    constexpr double Elevation[]={-.4,.54,1.,.82,-.56};
    constexpr double Falloff[]={-.6,.56,1.,.56,-.6};
    for(int32 Row=0;Row<5;++Row){
        const double T=Row*.25;
        for(int32 Col=0;Col<5;++Col){
            const double S=Col*.50-1.;
            FPoint P=Root;
            P.Position+=Across*(S*Widths[Row]*Width)+Axis*((T-.42-.1*S*S)*Length)
                +Root.Normal*(Lift*FMath::Min(Falloff[Col],Elevation[Row]));
            P.Normal=(Root.Normal+Across*(S*.68)+Axis*((T-.45)*.42)).GetSafeNormal();
            P.Tangent=SurfaceAxis(Across,P.Normal);
            P.UV={Col*.072,Row*.073};
            P.Pigment=Row==3&&Col>=1&&Col<=3?Edge:Dye(Root.Pigment,Col==2?1.29:.87);
            if(Iridescent&&Row==3&&Col==2)P.Pigment.A=232;
            P.Roughness=Root.Roughness*.79f;
            Out.Vertices.Add(P);
            if(Col&&Row){
                const int32 K=Base+Row*5+Col;
                Out.Triangle(K-6,K-5,K);Out.Triangle(K-6,K,K-1);
            }
        }
    }
}

void Bristle(FModel& Out,FPoint Root,const FVector& Flow,double Radius,double Length,
             double Lean,double TipGain);

// Lathe profiles use the same ordered rings to make a countersunk screw,
// fleshy sucker or annular chitin rosette. The throat has its own pigment.
void Socket(FModel& Out,FPoint Root,double Radius,bool Metal,bool Flesh) {
    ++Out.Details.Sockets;
    const int32 Base=Out.Vertices.Num();
    const FVector X=Root.Tangent,Y=Root.Normal^X;
    constexpr double RingRadii[]={1.,.91,.68,.46,.32,.01};
    constexpr double Organic[]={-.22,.13,.42,.32,.07,.035};
    constexpr double Steel[]={-.23,.08,.16,.16,.068,.068};
    constexpr double Slope[]={.84,.53,.21,-.71,-.39,-.03};
    constexpr double Shade[]={.61,.84,1.61,1.13,.37,.24};
    const int32 Steps=Metal?8:10;
    for(int32 R=0;R<6;++R){
        for(int32 Side=0;Side<Steps;++Side){
            const double Phi=UE_TWO_PI*Side/Steps;
            const FVector Radial=X*FMath::Cos(Phi)+Y*FMath::Sin(Phi);
            FPoint P=Root;
            P.Position+=Radius*(Radial*RingRadii[R]+P.Normal*(Metal?Steel[R]:Organic[R]));
            P.Normal=(P.Normal+Slope[R]*Radial).GetSafeNormal();
            P.Tangent=SurfaceAxis(X,P.Normal);
            P.UV+=FVector2D(FMath::Cos(Phi),FMath::Sin(Phi))*RingRadii[R]*.037;
            P.Pigment=Dye(P.Pigment,Shade[R]);
            if(Metal){
                P.Metal=.84f;P.Roughness=.254f;
                if(R==1||R==2)P.Pigment=R==1?FColor(33,46,63):FColor(177,148,86);
            }else if(Flesh){
                P.Roughness=.24f;
                if(R==2||R==3)P.Pigment=FColor(185,64,92,246);
            }else if(R==2){
                P.Pigment=Dye(Root.Pigment,1.65);
                P.Roughness=.22f;
            }
            Out.Vertices.Add(P);
        }
        if(R>0)for(int32 Side=0;Side<Steps;++Side){
            const int32 A=Base+(R-1)*Steps+Side,B=Base+(R-1)*Steps+(Side+1)%Steps;
            Out.Triangle(A,B,B+Steps);Out.Triangle(A,B+Steps,A+Steps);
        }
    }
    for(int32 K=1;K<Steps-1;++K){
        const int32 A=Base+Steps*5;
        Out.Triangle(A,A+K,A+K+1);
    }
}

void Tendril(FModel& Out,FPoint Root,const FVector& Heading,double Radius,double Length,bool Ghost,bool Rust) {
    ++Out.Details.Curls;
    const int32 Base=Out.Vertices.Num();
    const FVector Forward=SurfaceAxis(Heading,Root.Normal);
    const FVector Right=Forward^Root.Normal;
    constexpr int32 Steps=8,Sides=5;
    const double Phase=Root.Position.X*6.+Root.Position.Z*2.;
    const double Curl=Ghost?.27:Rust?.05:.13;
    auto Center=[&](double T){
        const double Rise=Rust?.21*FMath::Sin(T*UE_PI)-.04:.31*FMath::Sin(T*1.5)-.04;
        return Root.Position+Length*(Forward*T+Root.Normal*Rise+Right*(Curl*T*FMath::Sin(T*6.+Phase)));
    };
    for(int32 K=0;K<=Steps;++K){
        const double T=double(K)/Steps;
        const FVector Dir=(Center(T+.01)-Center(T-.01)).GetSafeNormal();
        const FVector A=SurfaceAxis(Right,Dir),B=A^Dir;
        const double Thickness=Radius*(Rust?.9+.08*FMath::Cos(UE_TWO_PI*T*3.):1.-.96*T);
        for(int32 I=0;I<Sides;++I){
            const double Phi=UE_TWO_PI*I/Sides;
            FPoint P=Root;
            P.Normal=A*FMath::Cos(Phi)+B*FMath::Sin(Phi);
            P.Tangent=Dir;
            P.Position=Center(T)+Thickness*P.Normal;
            P.Pigment=Dye(Root.Pigment,.66+.69*T);
            if(Ghost){
                P.Pigment.A=uint8(249.-34.*T);
                if(K>=Steps-1)P.Pigment=FColor(54,174,194,238);
            }
            if(Rust){
                P.Metal=.68f;P.Roughness=.43f;
                P.Pigment=(K%3==0)?FColor(122,40,18):FColor(96,74,49);
            }
            P.UV=FVector2D(T*.23,double(I)*.017);
            Out.Vertices.Add(P);
        }
        if(K>0)for(int32 I=0;I<Sides;++I){
            const int32 C=Base+(K-1)*Sides+I,D=Base+(K-1)*Sides+(I+1)%Sides;
            Out.Triangle(C,D,D+Sides);Out.Triangle(C,D+Sides,C+Sides);
        }
    }
}

void FamilyDetail(FModel& Out,int32 Base,int32 End,const FRunnerJoint& J,int32 Id,
                  double Radius,int32 Index) {
    const bool Robot=MetallicHero(Id),Ghost=Id>=25&&Id<=28;
    const bool Abyssal=Id==6||(Id>=18&&Id<=20);
    const bool Alien=Id>=21&&Id<25;
    const bool Pet=Id>=29;
    const bool Feathered=Id==4||(Id>=12&&Id<=14);
    const bool Kaiju=Id==0||Id==2||Id==3||Id==8||Id==9;
    if(Radius<.67||(Finish(J.Coat)>1.f&&!Ghost))return;
    const double Breadth=FMath::Min3(J.X.Size(),J.Y.Size(),J.Z.Size());
    if(Breadth<.20)return;
    const double Size=FMath::Min(1.36,Breadth);
    int32 Remaining=Pet?115:Ghost?2:Robot?4:Abyssal?6:4;
    const int32 N=End-Base;
    for(int32 Step=0;Step<N&&Remaining>0;++Step){
        // A coprime permutation avoids a bias towards one ring of a profile.
        const int32 I=Base+(Step*(N%29?29:31)+Index*317)%N;
        FPoint Root=Out.Vertices[I];
        if(Root.UV.X>.982||Root.UV.Y<.17||Root.UV.Y>.84)continue;
        const FVector Outward=Root.Position-FVector(0,0,4.5);
        if((Root.Normal|Outward)<.19)continue;
        const FVector Back(0.,.68,-.84);
        if(Pet){
            if(Profile(J.Coat)!=0&&Profile(J.Coat)!=5)break;
            const double Length=Size*(.094+.074*FMath::Sin(I*.38));
            Bristle(Out,Root,Back,.021*Size,Length,1.4,1.31);
        }else if(Ghost){
            if(Root.Normal.Z>.35||Radius<1.)continue;
            Tendril(Out,Root,FVector(0,.21,-1),Size*.051,Size*.83,true,false);
        }else if(Robot){
            const int32 X=FMath::RoundToInt(20*Root.UV.X);
            const int32 Y=FMath::RoundToInt(12*Root.UV.Y);
            if((X%5!=0)||(Y!=4&&Y!=8))continue;
            Socket(Out,Root,Size*.138,true,false);
        }else if(Abyssal){
            if(Root.Normal.Z>.2)continue;
            Socket(Out,Root,Size*.228,false,true);
        }else if(Alien){
            if(Root.Normal.Z<.12)continue;
            CarveScute(Out,Root,.155*Size,.53*Size,.075*Size,Back,FColor(39,201,196,242),true);
        }else if(Feathered){
            if(Root.Normal.Z<-.56)continue;
            CarveScute(Out,Root,.197*Size,.93*Size,.164*Size,Back,Dye(Root.Pigment,1.54),false);
        }else if(Kaiju){
            if(Root.Normal.Z<-.37||Radius>1.55)continue;
            CarveScute(Out,Root,.16*Size,.46*Size,.12*Size,Back,Dye(Root.Pigment,1.43),false);
        }
        --Remaining;
    }
}

void SculptHeroSurface(FModel& Out,int32 Base,int32 FirstFace,const FRunnerJoint& J,
                       int Id,int Index,double Radius) {
    const int32 End=Out.Vertices.Num();
    const int32 Shape=Profile(J.Coat);
    const bool Passive=Finish(J.Coat)<1.f;
    const bool Mech=MetallicHero(Id);
    const bool Crested=Id==0||Id==2||Id==3||Id==8||Id==9;
    const bool Large=Radius>.55&&Passive;
    const bool Fluted=Large&&(Shape==1||Shape==2||Shape==5||Shape==6);
    const bool Plate=Large&&Shape==3;
    const bool Scales=Crested&&Passive&&Shape==0&&Radius>1.05&&
        J.Pigment.B>J.Pigment.R*.94f&&J.Pigment.B>.12f;
    const bool Manta=Id==22&&Index==0;
    const bool Wing=Id==22&&Shape==5&&Radius>1.7;
    const bool Iris=Id==0&&Shape==0&&Finish(J.Coat)>2.f&&J.Pigment.R>J.Pigment.B*1.4f;
    if(!Large&&!Iris)return;
    const double Short=FMath::Min3(J.X.Size(),J.Y.Size(),J.Z.Size());
    const int32 Step=Radius>1.1?2:1;
    for(int32 I=Base;I<End;++I){
        auto& P=Out.Vertices[I];
        const double U=P.UV.X,V=P.UV.Y,Theta=UE_TWO_PI*U;
        const double Belt=FMath::Sin(UE_PI*V);
        double Lift=0,Tone=1.;
        if(Fluted){
            const double Flutes=.5+.5*FMath::Cos(Theta*(Mech?6.:8.)+.94*V);
            const double Spine=FMath::Pow(Flutes,3.);
            const double Rings=.5+.5*FMath::Cos(UE_TWO_PI*(V*5.+.1*FMath::Cos(Theta*3.)));
            const double Groove=FMath::Pow(Rings,5.)*FMath::Clamp(1.4-V*1.6,0.,1.);
            Lift=Short*Belt*(.085*Spine-.058*Groove);
            Tone=1.+Belt*(.27*Spine-.34*Groove+.16*V-.12);
            if(Crested&&V>.32&&V<.82&&Flutes>.98)
                P.Pigment=FLinearColor::LerpUsingHSV(FLinearColor::FromSRGBColor(P.Pigment),FLinearColor(.045f,.39f,.47f),.16f).ToFColorSRGB();
        }else if(Plate||Mech){
            const double Y=FMath::Abs(V-.5);
            const double Seam=FMath::Exp(-FMath::Square((Y-.25)*35.));
            Lift=-Short*Seam*.04;
            Tone=1.-.37*Seam+.12*Belt;
        }
        if(Manta&&P.Normal.Z>-.23){
            const double Curve=FMath::Sin(3.*Theta+.38);
            const double Ripple=FMath::Cos(UE_TWO_PI*(V*3.+Curve*.31));
            Tone*=1.+.16*Curve;
            if(Ripple>.82)P.Pigment=FColor(8,112,165,246);
            if(Ripple<-.95&&FMath::Cos(18.*Theta+.3)>.67)
                P.Pigment=FColor(54,231,204,232);
            Lift+=.035*Ripple*Belt;
        }
        if(Wing&&P.Normal.Z>-.2&&V>.43){
            const double Crest=FMath::Cos(UE_TWO_PI*V*3.+.25*FMath::Sin(Theta*3.));
            Tone*=1.+.22*Crest;
            if(Crest>.95&&V>.52&&Index%2)P.Pigment=FColor(20,150,189,238);
        }
        if(Iris){
            const double Rays=.5+.5*FMath::Cos(Theta*10.+2.*V);
            Tone*=.55+.66*Rays;
            if(Rays>.85)P.Pigment.G=FMath::Max<uint8>(P.Pigment.G,159);
            P.Roughness=.098f;
        }
        P.Pigment=Dye(P.Pigment,Tone);
        P.Position+=P.Normal*Lift;
    }
    if(Fluted||Plate||Mech||Manta){
        TArray<FVector> Smooth;
        Smooth.Init(FVector::ZeroVector,End-Base);
        for(int32 K=FirstFace;K<Out.Indices.Num();K+=3){
            const int32 A=Out.Indices[K],B=Out.Indices[K+1],C=Out.Indices[K+2];
            const FVector N=(Out.Vertices[C].Position-Out.Vertices[A].Position)^
                            (Out.Vertices[B].Position-Out.Vertices[A].Position);
            Smooth[A-Base]+=N;Smooth[B-Base]+=N;Smooth[C-Base]+=N;
        }
        for(int32 I=Base;I<End;++I){
            auto& P=Out.Vertices[I];
            const FVector N=Smooth[I-Base].GetSafeNormal(1.e-16,P.Normal);
            P.Normal=(P.Normal+N*1.7).GetSafeNormal();
            P.Tangent=SurfaceAxis(P.Tangent,P.Normal);
        }
    }
    if(!Scales&&!Manta)return;
    for(int32 I=Base;I<End;++I){
        const FPoint Root=Out.Vertices[I];
        const int32 Col=FMath::RoundToInt(Root.UV.X*20*Step);
        const int32 Row=FMath::RoundToInt(Root.UV.Y*12*Step);
        if(Col>=20*Step||Row%Step||Col%Step)continue;
        const int32 X=Col/Step,Y=Row/Step;
        if(Manta){
            if(Root.Normal.Z<.19||X%2!=0||Y<7||Y>10)continue;
            const FVector Flow=FVector(0,1,-.11)+Root.Normal*.24;
            CarveScute(Out,Root,.18,.54,.047,Flow,FColor(29,174,192,245),true);
        }else{
            if(Y<3||Y>9||Y%2==0||(X+(Y/2))%2!=0)continue;
            const FVector Outward=Root.Position-FVector(0.,0.,4.9);
            if((Root.Normal|Outward)<.32||Root.Normal.Z<-.60)continue;
            const FVector Flow(0,.38,-1.);
            const double Size=FMath::Clamp(Short,.54,1.85);
            const FColor Tipped=Root.Pigment.B>75?FColor(29,133,153):FColor(16,85,97);
            CarveScute(Out,Root,Size*.208,Size*.56,Size*.118,Flow,Tipped,false);
        }
    }
}


// Tapered triangular fibres, short chitin spurs and segmented claws are
// actual lit mesh features. Every blade has the UVs and joint of its root.
void Bristle(FModel& Out,FPoint Root,const FVector& Flow,double Radius,double Length,
             double Lean,double TipGain) {
    const int32 Base=Out.Vertices.Num();
    ++Out.Details.Brushes;
    const FVector X=SurfaceAxis(Flow,Root.Normal),Y=Root.Normal^X;
    auto Vertex=[&](double T,int Corner) {
        const double A=UE_TWO_PI*(Corner/3.);
        const FVector Side=X*FMath::Cos(A)+Y*FMath::Sin(A);
        FPoint P=Root;
        P.Position+=Root.Normal*(Length*(T-.12)) + X*(T*T*Length*Lean)
                    +Side*(Radius*(1.-T));
        P.Normal=(Root.Normal+Side*(.72-.32*T)).GetSafeNormal();
        P.Tangent=SurfaceAxis(X,P.Normal);
        P.Pigment=Dye(Root.Pigment,.68+(TipGain-.68)*T);
        P.UV+=FVector2D(T*.03,.01*Corner);
        Out.Vertices.Add(P);
    };
    for(int32 C=0;C<3;++C)Vertex(0.,C);
    for(int32 C=0;C<3;++C)Vertex(.54,C);
    Vertex(1.,0);
    for(int32 C=0;C<3;++C){
        const int32 A=Base+C,B=Base+(C+1)%3;
        Out.Triangle(A,B,B+3);Out.Triangle(A,B+3,A+3);Out.Triangle(A+3,B+3,Base+6);
    }
}

void SculptCreatureSurface(FModel& Out,const URunnerRigData& Data,int32 Id,double Span) {
    const int32 Species=Id-FirstAnimal;
    const bool Scare=Id>=FirstScare;
    const bool Mammal=Species==16||Species==17||Species==19||Species==38||Species==39;
    const bool Moth=Species==14||Species==35||Species==36;
    const bool Fuzzy=Moth||Mammal||Species==6||Species==8||Species==26||Species==34;
    TArray<int32> Mask;
    for(const auto& J:Data.BindPose){
        const FString Key=J.Label.ToString();
        int32 Type=0;
        if(Scare&&(Key.Contains(TEXT("Cranium"))||Key.Contains(TEXT("Mandible"))||Key.Contains(TEXT("Carapace"))))Type=5;
        else if(Id==99&&(Key.Contains(TEXT("Coffer"))||Key.Contains(TEXT("Hinged lid"))))Type=6;
        else if(Id==102&&(Key.Contains(TEXT("Orrery"))||Key.Contains(TEXT("Solar thorn"))))Type=7;
        else if(Key.Contains(TEXT("Shin")))Type=1;
        else if(Key.Contains(TEXT("Wing")))Type=2;
        else if(Key.Contains(TEXT("Head"))||Key.Contains(TEXT("Skull")))Type=3;
        else if(Key.Contains(TEXT("Thorax"))||Key.Contains(TEXT("Abdomen"))||Key.Contains(TEXT("Body"))||Key.Contains(TEXT("Mantle")))Type=4;
        Mask.Add(Type);
    }
    const int32 End=Out.Vertices.Num(),FaceEnd=Out.Indices.Num();
    for(int32 I=0;I<End;++I){
        FPoint& P=Out.Vertices[I];
        const FVector V=P.Position/Span;
        const int32 JointType=Mask[P.Joint];
        const double Stripe=FMath::Sin(V.X*126.+FMath::Sin(V.Y*44.)*.85);
        const double Blotch=FMath::Sin(V.X*49.+1.9*FMath::Sin(V.Z*42.))*FMath::Sin(V.Y*35.-.71*Stripe);
        const int32 Level=FMath::Max3(P.Pigment.R,P.Pigment.G,P.Pigment.B);
        if(Scare){
            const double Pit=FMath::Max(0.,Blotch-.45);
            P.Pigment=Dye(P.Pigment,1.+.115*Stripe-.62*Pit);
            P.Roughness=FMath::Clamp(float(.45-.23*Blotch),.18f,.84f);
            if(JointType==5&&Level>40&&P.Pigment.A>244){
                const double Vein=FMath::Exp(-FMath::Square(7.*Blotch));
                P.Position-=P.Normal*(Span*.00081*Vein);
                P.Pigment=Dye(P.Pigment,1.-.22*Vein);
            }
        }else if(JointType==3&&Level<49){
            P.Roughness=.09f;
            P.Metal=.12f;
            P.Pigment=Dye(P.Pigment,1.22+.16*Stripe);
        }else if(JointType==2&&Moth){
            P.Pigment=Dye(P.Pigment,.91+.15*Blotch+.13*Stripe);
        }else{
            const double Groove=JointType==1?.22:.08;
            P.Pigment=Dye(P.Pigment,.95+Groove*Stripe+.08*Blotch);
        }
    }
    // Reserve broad skin patches for larger silhouette features. Sparse
    // roots keep the eyes, emissive lures and collision-facing sole clear.
    int32 Patches=0;
    const int32 Target=Scare?32:Species==18?86:20;
    for(int32 I=0;I<End&&Patches<Target;++I){
        const int32 Index=(I*(End%127?127:131)+Id*937)%End;
        FPoint Root=Out.Vertices[Index];
        const int32 Type=Mask[Root.Joint];
        const int32 Level=FMath::Max3(Root.Pigment.R,Root.Pigment.G,Root.Pigment.B);
        if(Scare){
            if(Type==6||Type==7){
                // The coffer has a dark metal body and no exposed skin.
                // The orrery is luminous, with its own articulated rings.
                if(Root.Normal.Y<-.42)continue;
                if(Type==6)Socket(Out,Root,Span*.012,true,false);
                else{
                    Root.Pigment=FColor(185,87,17,215);
                    Root.Metal=.53f;
                    CarveScute(Out,Root,.0078*Span,.033*Span,.0083*Span,FVector(.22,0,1),FColor(251,201,49,206),true);
                }
                ++Patches;
                continue;
            }
            if(Type!=5||Root.Pigment.A<229||Level<14||Root.Normal.Z<-.37)continue;
            if(Id<83){
                const FVector Flow(0,.26,-1.);
                if(Root.Normal.Z<.12)continue;
                Tendril(Out,Root,Flow,Span*.0027,Span*(.074+.039*FMath::Sin(I*.61)),true,false);
            }else if(Id<93){
                const FVector Across(1,0,.22*FMath::Cos(I*.41));
                Tendril(Out,Root,Across,Span*.0027,Span*.029,false,true);
            }else{
                const FVector Back(0,-1.,.65);
                if(Patches%4==0)Socket(Out,Root,Span*.012,false,true);
                else CarveScute(Out,Root,Span*.016,Span*.049,Span*.013,Back,Dye(Root.Pigment,1.46),true);
            }
        }else{
            if(Type!=4&&Type!=3)continue;
            if(Root.Normal.Z<.12||Level<14)continue;
            if(Mammal||Fuzzy){
                Bristle(Out,Root,FVector(-1.,.23,-.19),Span*.0016,Span*.02,.94,1.33);
            }else if(Species==30||Species==31){
                Socket(Out,Root,Span*.0085,false,false);
            }else{
                const bool Reptile=Species==18;
                const double Scale=Span*(Reptile?.0095:.014);
                CarveScute(Out,Root,Scale,Scale*2.84,Scale*.64,FVector(-1.,0.,-.24),Dye(Root.Pigment,1.34),false);
            }
        }
        ++Patches;
    }
    if(Scare)return;
    // Choose roots in proportion to triangle area, independent of source
    // tessellation. The stable seed preserves identical grooms on rebuild.
    FRandomStream Random(41441+Id);
    int32 Fibres=0;
    for(int32 K=0;K<FaceEnd&&Fibres<4200;K+=3){
        const FPoint A=Out.Vertices[Out.Indices[K]],B=Out.Vertices[Out.Indices[K+1]],C=Out.Vertices[Out.Indices[K+2]];
        if(A.Joint!=B.Joint||B.Joint!=C.Joint)continue;
        const int32 Type=Mask[A.Joint];
        const bool Limb=Type==1;
        const bool Wing=Type==2&&Moth;
        const bool Coat=(Type==3||Type==4)&&Fuzzy;
        if(!Limb&&!Wing&&!Coat)continue;
        const int32 Level=FMath::Max3(A.Pigment.R,A.Pigment.G,A.Pigment.B);
        if(!Limb&&Level<27)continue;
        const double Area=((B.Position-A.Position)^(C.Position-A.Position)).Size()*.5;
        const double Density=Limb?2400.:Wing?1700.:Mammal?2900.:13500.;
        const int32 Count=FMath::Min(14,FMath::FloorToInt(Area*Density/(Span*Span)+Random.FRand()));
        for(int32 Sample=0;Sample<Count;++Sample){
            double S=Random.FRand(),T=Random.FRand();if(S+T>1.){S=1.-S;T=1.-T;}
            FPoint Root=A;
            Root.Position+=S*(B.Position-A.Position)+T*(C.Position-A.Position);
            Root.Normal=(A.Normal*(1.-S-T)+B.Normal*S+C.Normal*T).GetSafeNormal(1.e-16,A.Normal);
            Root.UV+=(B.UV-A.UV)*S+(C.UV-A.UV)*T;
            Root.Pigment=Dye(Root.Pigment,.81+.39*Random.FRand());
            Root.Roughness=Limb?.38f:.76f;
            const double Jitter=.63+.58*Random.FRand();
            const double Size=Span*Jitter;
            const FVector Flow=Limb?FVector(0.,0.,-1.):FVector(-1.,Random.FRand()*.64-.32,-.14);
            if(Wing)Bristle(Out,Root,Flow,Size*.0017,Size*.0034,2.8,1.35);
            else if(Limb)Bristle(Out,Root,Flow,Size*.0014,Size*.009,.94,1.43);
            else Bristle(Out,Root,Flow,Size*(Mammal?.002:.0028),Size*(Mammal?.009:.013),1.12,1.41);
            ++Fibres;
        }
    }
}

