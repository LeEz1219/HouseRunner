// Pantry footwear. The original pivots, shelf heights, pair orientation
// and color families stay with the individual breakable mesh assets.
template<class Emit>
void Footwear(const Item& Info, Emit& Draw)
{
    const int Id = Info.Group;
    if (Id < 833 || Id > 864) return;
    const float Angles[] = {.117f,-.032f,-.032f,.088f,.037f,0,-.044f,-.058f,.018f,.064f,.026f,.045f,
        .099f,.077f,.084f,.097f,-.005f,-.016f,.070f,.054f,-.022f,.076f,.029f,.064f,
        .104f,-.001f,-1.404f,-1.404f,.573f,.573f,-.066f,-.066f};
    const float Angle = Angles[Id-833], Hand = Id%2 ? 1.f : -1.f;
    const V3 X(FMath::Cos(Angle), FMath::Sin(Angle), 0), Y(-X.Y,X.X,0), Z(0,0,1);
    const V3 Base = V3(Info.Center) - Z*51.5f;
    const auto Ink=Dye(0x25272b), Chalk=Dye(0xe9e6db), Trim=Dye(0xadaca4);
    const auto Fabric=Dye(Id<839||Id==859||Id==860?0x51403a:Id<845?0x343638:Id<851?0x717881:
        Id<857?0xdad9d0:Id==861||Id==862?0x88715a:0xbebaae);
    const auto Suede=FMath::Lerp(Fabric,Ink,.32f);
    const auto Accent=Dye(Id<839?0xb78755:Id<845?0xa7a9a5:Id<851?0x324556:0x647069);
    auto World=[&](V3 P){return X*P.X+Y*P.Y+Z*P.Z;};
    // Generate indexed parametric surfaces with derivative normals.
    auto Surface=[&](int K,int M,int N,FLinearColor Tint,auto P,bool Invert=false){
        auto Sample=[&](float U,float V){
            constexpr float H=.0008f;
            V3 A=P(FMath::Min(1.f,U+H),V)-P(FMath::Max(0.f,U-H),V);
            V3 B=P(U,FMath::Min(1.f,V+H))-P(U,FMath::Max(0.f,V-H));
            V3 Normal=(A^B).GetSafeNormal(1.e-16f,Z);
            return Corner{Base+World(P(U,V)),World(Invert?-Normal:Normal),Tint};
        };
        TArray<Corner> Grid;
        Grid.Reserve((M+1)*(N+1));
        for(int I=0;I<=M;++I) for(int J=0;J<=N;++J) Grid.Add(Sample(float(I)/M,float(J)/N));
        for(int I=0;I<M;++I) for(int J=0;J<N;++J){
            int A=I*(N+1)+J, B=A+N+1;
            Draw(K,Grid[A],Grid[B+1],Grid[B]);
            Draw(K,Grid[A],Grid[A+1],Grid[B+1]);
        }
    };
    auto Cord=[&](int K,int Steps,float Radius,FLinearColor Tint,auto Path){
        Surface(K,Steps,8,Tint,[&](float T,float S){
            V3 Tangent=(Path(FMath::Min(1.f,T+.001f))-Path(FMath::Max(0.f,T-.001f))).GetSafeNormal();
            V3 A=((FMath::Abs(Tangent.Z)>.95f?X:Z)^Tangent).GetSafeNormal();
            float W=UE_TWO_PI*S;
            return Path(T)+Radius*(A*FMath::Cos(W)+(Tangent^A)*FMath::Sin(W));
        },true);
    };
    auto Ramp=[](float T){T=FMath::Clamp(T,0.f,1.f);return T*T*(3-2*T);};
    auto Width=[&](float D){
        float Edge=FMath::Max(0.f,FMath::Max((-D-86.f)/44.f,(D-79.f)/51.f));
        return (FMath::Sqrt(FMath::Max(0.f,1.f-Edge*Edge))*
            (41.f-4.5f*Ramp((D+91.f)/55.f)+11.f*Ramp((D+34.f)/96.f)));
    };
    auto Offset=[&](float D){return Hand*(5.f*Ramp((D-15)/104)-2.f*Ramp((-D-10)/90));};
    auto Lift=[&](float D){return 11.f*Ramp((D-75)/60)+2.f*Ramp((-D-100)/35);};
    auto Sole=[&](float D,float L,float H){return V3(D,Offset(D)+Width(D)*L,Lift(D)+H);};
    const float Prof[][2]={{0,4},{.91f,4},{.97f,5},{1,7},{1,9},{.99f,10},
        {1,11},{1.01f,14},{1,18},{.98f,20},{.93f,21},{0,21}};
    for(float Side:{-1.f,1.f}){
        for(int J=0;J<11;++J)Surface(13,94,1,J<4?Ink:J==4?Accent:J==5?Trim:Chalk,[&](float T,float V){
            float D=-130.f*FMath::Cos(UE_PI*T);
            return Sole(D,Side*FMath::Lerp(Prof[J][0],Prof[J+1][0],V),FMath::Lerp(Prof[J][1],Prof[J+1][1],V));
        },Side>0);
        // Angled, individually separated tread blocks with chamfered edges.
        for(int J=0;J<18;++J)Surface(13,16,4,Ink,[&](float T,float V){
            float W=UE_TWO_PI*T;
            auto Sq=[](float C){return FMath::Sign(C)*FMath::Pow(FMath::Abs(C),.34f);};
            float R=V==0?.01f:V<.5f?.86f:1.f;
            float L=.51f+.445f*R*Sq(FMath::Sin(W));
            float D=-119.f+J*13.65f+R*5.3f*Sq(FMath::Cos(W))+4*L;
            return Sole(D,Side*L,5.5f*FMath::Max(0.f,(V-.25f)/.75f));
        },Side<0);
    }
    auto Upper=[&](float D,float S,float Raise=0.f){
        float H=42.f+38.f*Ramp((61-D)/116)-8.f*Ramp((D-60)/60)-6.f*Ramp((-D-85)/40);
        float Edge=FMath::Max(0.f,FMath::Max((-D-102)/26,(D-86)/42));
        H*=FMath::Sqrt(FMath::Max(.0001f,1-Edge*Edge));
        float C=FMath::Cos(1.57f*S);
        float B=FMath::Sin(1.57f*S);
        V3 P=Sole(D,.944f*B,20.f+(H+Raise)*FMath::Pow(FMath::Max(.0001f,C),.68f));
        P.Y+=Raise*B;
        return P;
    };
    // Knit vamp with a genuine recessed heel opening.
    auto Cradle=[&](float D,float S){
        V3 P=Upper(D,S);
        float R=FMath::Square((D+80.f)/34.f)+FMath::Square(S/.45f);
        P.Z-=56.f*Ramp((1.f-R)/.27f);
        return P;
    };
    for(int I=0;I<92;++I)for(int J=0;J<40;++J){
        float D=-128.f+(I+.5f)*256.f/92.f,S=(J+.5f)/20.f-1.f;
        bool Inside=FMath::Square((D+80)/34)+FMath::Square(S/.45f)<.94f;
        Surface(Inside?12:4,1,1,Inside?Ink:Fabric,[&](float T,float V){
            return Cradle(-128.f+(I+T)*256.f/92.f,(J+V)/20.f-1.f);
        });
    }
    Cord(12,88,4.8f,Suede,[&](float T){return Upper(-80+34*FMath::Cos(UE_TWO_PI*T),.45f*FMath::Sin(UE_TWO_PI*T),.65f);});
    // Toe cap, heel counter, tongue and contrasting eyestays.
    Surface(12,14,36,Suede,[&](float T,float V){
        float S=V*2-1;
        return Upper(FMath::Lerp(101.f-32*S*S,128.f,T),S,.92f);
    });
    Cord(4,56,.65f,Trim,[&](float T){float S=2*T-1;return Upper(101-32*S*S,S,1.22f);});
    Surface(12,18,20,Suede,[&](float T,float V){return Upper(-49+109*T,(V-.5f)*.76f,2.7f+4*Ramp((.2f-T)*5));});
    for(float Side:{-1.f,1.f}){
        Surface(12,32,14,Suede,[&](float T,float V){return Upper(-126+73*T,Side*(.54f+.46f*V),1.2f);});
        Surface(12,28,5,Accent,[&](float T,float V){return Upper(-42+101*T,Side*(.30f+.138f*V),3.f);});
        for(int I=0;I<3;++I)Surface(12,12,4,I==1?Trim:Accent,[&](float T,float V){
            return Upper(-48+I*17+27*T+8*V,Side*(.91f-.45f*T),1.7f);
        });
        for(int J=0;J<6;++J){
            float D=-33+16.5f*J;
            Cord(5,14,.85f,Trim,[&](float T){return Upper(D+3.4f*FMath::Cos(UE_TWO_PI*T),
                Side*(.36f+.044f*FMath::Sin(UE_TWO_PI*T)),3.85f);});
            if(J<5)Cord(4,16,1.72f,Chalk,[&](float T){
                return Upper(D+16.5f*T,Side*(.36f-.72f*T),4.5f+(Side>0?5.1f:1.5f)*FMath::Sin(UE_PI*T));
            });
        }
        for(int I=0;I<40;++I)Cord(4,1,.42f,Chalk,[&](float T){return Upper(-116+5.8f*I+3.4f*T,Side*.963f,1.2f);});
    }
}
