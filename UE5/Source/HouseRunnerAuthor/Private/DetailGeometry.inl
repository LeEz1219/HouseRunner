// Additional close-range geometry for the miniature camera. Authored directly
// into each editable mesh description, so damage, pivots and repairs agree.
using V3=FVector3f;
struct Corner {
    V3 P,N;
    FLinearColor Tint;
    FVector2f Atlas{},Ambient{.95f,.87f};
    bool DirectUV=false;
};
Corner Mid(const Corner& A,const Corner& B){
    V3 P=(A.P+B.P)*.5f;
    const V3 E=B.P-A.P;
    // Hermite endpoint constraints preserve the silhouette without smoothing
    // over creases, divergent normals or very long panel edges.
    if((A.N|B.N)>.53f&&E.SizeSquared()<64.f*64.f)
        P+=(B.N*(E|B.N)-A.N*(E|A.N))*.125f;
    return {P,(A.N+B.N).GetSafeNormal(1.e-12f,A.N),(A.Tint+B.Tint)*.5f,
        (A.Atlas+B.Atlas)*.5f,(A.Ambient+B.Ambient)*.5f};
}
FLinearColor Dye(uint32 Code){
    return FLinearColor::FromSRGBColor(FColor(uint8(Code>>16),uint8(Code>>8),uint8(Code)));
}
template<class Emit>
void Mill(const Item& Info,Emit& Draw){
    const int Id=Info.Group;
    FRandomStream R(101+Id*71);
    // The lathing coordinates describe the actual shell, rolled lip, glass heel,
    // dark meniscus and turned wood edges. Values in enlarged UE centimetres.
    auto Lathe=[&](int K,V3 O,TArray<FVector2f> Profile,FLinearColor Low,FLinearColor High,int Sides=128){
        auto Point=[&](int Step,int J){
            float T=float(Step)*UE_TWO_PI/Sides;
            V3 Out(FMath::Cos(T),FMath::Sin(T),0);
            const auto Q=Profile[J];
            auto E=(Profile[FMath::Min(J+1,Profile.Num()-1)]-Profile[FMath::Max(0,J-1)]).GetSafeNormal();
            const V3 Z(0,0,1);
            return Corner{O+Q.X*Out+Q.Y*Z,Out*E.Y-Z*E.X,FMath::Lerp(Low,High,float(J)/(Profile.Num()-1))};
        };
        for(int J=0;J<Profile.Num()-1;++J)for(int I=0;I<Sides;++I){
            Corner A=Point(I,J),B=Point(I+1,J),C=Point(I+1,J+1),D=Point(I,J+1);
            Draw(K,A,C,B);Draw(K,A,D,C);
        }
    };
    auto Ring=[&](V3 O,float Radius,float Width,int K,uint32 Color,int Sides=128){
        TArray<FVector2f> Section;
        for(int J=0;J<=8;J++){
            float T=UE_TWO_PI*(J-4)/8;
            Section.Add(FVector2f(Radius+Width*FMath::Cos(T),Width*FMath::Sin(T)));
        }
        Lathe(K,O,Section,Dye(Color),Dye(Color),Sides);
    };
    if(Id==255||Id==256){
        const V3 O(Id==255?190:-120,60,0);
        Lathe(6,O,{{.02f,491.1f},{27,491.1f},{30,491.2f},{31.4f,491.4f},{32.45f,491.95f},{33.21f,492.8f},
            {33.61f,494.1f},{33.9f,496.4f},{34.35f,502},{37.52f,539},{40.95f,580},{44.14f,619},{47.35f,657},
            {47.8f,661.7f},{47.45f,663.4f},{46.54f,664},{45.53f,663.5f},{45.22f,662},{44.97f,659}},
            Dye(0x638696),Dye(0xc9e6ef));
        Lathe(13,O,{{.015f,494.3f},{28,494.3f},{29.95f,494.6f},{31.2f,495.6f},{31.6f,497.3f},
            {31.92f,502},{32.26f,506},{33.7f,521},{35.22f,541},{36.81f,560},{38.19f,577},
            {38.46f,580.25f},{38.35f,581.1f},{37.93f,581.24f},{37.04f,580.52f},{35.8f,580.32f},{.01f,580.32f}},
            Dye(0x652112),Dye(0x1e1012));
        Ring(O+V3(0,0,492.35f),32.22f,.81f,5,0x83acb4);
        Ring(O+V3(0,0,494.7f),33.32f,.38f,13,0x94a4a9);
        Ring(O+V3(0,0,580.92f),38.1f,.23f,13,0x906440);
        for(int I=0;I<92;I++){
            float Angle=R.FRandRange(0.f,UE_TWO_PI);
            float S=R.FRandRange(.13f,.52f);
            Ring(O+V3(FMath::Cos(Angle)*37,FMath::Sin(Angle)*37,580.71f),S,.068f,13,0xbe885f,7);
        }
        Ring(O+V3(0,0,661.8f),47.78f,.26f,13,0xa6bebf);
        for(int I=0;I<112;I++){
            float A=R.FRandRange(0.f,UE_TWO_PI),Z=R.FRandRange(499.f,582.f);
            float Rad=R.FRandRange(.15f,.80f);
            if(I%13==0)Rad*=1.87f;
            V3 Out(FMath::Cos(A),FMath::Sin(A),0);
            V3 Centre=O+Out*(33.93f+(Z-496.f)*.0839f)+V3(0,0,Z);
            Lathe(6,Centre,{{.02f,-Rad},{.75f*Rad,-.79f*Rad},{Rad,0},{.9f*Rad,.6f*Rad},{.54f*Rad,Rad},{.02f,Rad*1.21f}},
                Dye(0x417687),Dye(0xc7eef6),8);
            if(Rad>.45f){
                V3 Side(-Out.Y,Out.X,0),Zed(0,0,1);
                V3 P=Centre+Out*(Rad*.88f)+Zed*(Rad*.50f);
                auto Glint=[&](float X,float Y){return Corner{P+(Side*X+Zed*Y)*Rad,(Out*.71f+Zed*.71f).GetSafeNormal(),Dye(0xd8e9eb)};};
                Draw(13,Glint(-.18f,.0f),Glint(0,.22f),Glint(.14f,-.1f));
            }
        }
    }
    if(Id==909||Id==910){
        V3 O=V3(Info.Center);O.Z=490.87f;
        float Radius=Id==909?100.f:56.f;
        Ring(O,Radius-2,.26f,3,0x502311);
        Ring(O,Radius-4.4f,.18f,3,0x68321a);
        Ring(O,Radius-5.1f,.13f,5,0xc69953);
        O.Z=482.5f;
        Ring(O,Radius-.09f,.46f,3,0x492316);
        O.Z=488.8f;Ring(O,Radius-.1f,.38f,3,0x69331b);
        O.Z=484.7f;Ring(O,Radius-.17f,.41f,5,0xb08244);
    }
    if(Id==262){
        const V3 O(-280,200,0);
        Ring(O+V3(0,0,526.5f),49.f,.63f,5,0xcca45e);
        Ring(O+V3(0,0,525.45f),49.75f,.34f,13,0x709bbc);
        Ring(O+V3(0,0,506),38.1f,.24f,13,0x905833);
        for(int I=0;I<80;++I){
            float Angle=R.FRandRange(0.f,UE_TWO_PI),Rad=R.FRandRange(.18f,.75f);
            auto Centre=O+V3(FMath::Cos(Angle),FMath::Sin(Angle),0)*R.FRandRange(33.f,37.21f);
            Ring(Centre+V3(0,0,506.05f),Rad,.096f,13,0xc5854c,8);
        }
    }
}
