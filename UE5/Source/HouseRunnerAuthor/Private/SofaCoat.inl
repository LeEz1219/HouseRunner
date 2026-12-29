// The coat hangs from the top of the right-hand cushion. V runs from the
// low front hem up to the nape. S runs across the coat from -1 to +1.
// Keep the button rail in world space so all panels share its folds.
inline void SofaCoat(Needle& N)
{
    constexpr uint32 Wool=0x393b40, Facing=0x484a50, Serge=0x34363b,
        Shadow=0x22242a, Inside=0x1a1d23, Piping=0x53565b, Thread=0x96958b;
    const V3 X(1,0,0), Z(0,0,1), Out(0,-1,0);
    const V3 Front(0,-.67f,.74f);
    auto Mix=[](float A,float B,float T){return A+(B-A)*T;};
    auto BodyLine=[](float V){
        return Rail({{312,378,204},{323,399,301},{338,424,395},{356,470,475},
            {370,546,498},{390,622,529},{407,704,587},{430,776,636},
            {462,866,679},{480,963,750},{454,1012,791},{415,1071,834},{382,1156,850}},V);
    };
    auto BackLine=[](float V){
        return Rail({{312,391,204},{323,412,301},{338,439,394},{356,482,454},
            {370,550,467},{390,630,467},{407,711,469},{430,799,473},
            {462,891,486},{480,1008,540},{454,1050,674},{415,1094,791},{382,1159,841}},V);
    };
    auto Placket=[](float V){return .145f+.163f*Ease(.31f,.735f,V)-.308f*Ease(.75f,1.f,V);};
    auto Radius=[](float V){
        return 180.f+41.f*Ease(.06f,.38f,V)-39.f*Ease(.48f,.68f,V)
            +23.f*Ease(.67f,.85f,V)-32.f*Ease(.88f,1.f,V);
    };
    auto Along=[&](float V){
        return (BodyLine(FMath::Min(1.f,V+.001f))-BodyLine(FMath::Max(0.f,V-.001f))).GetSafeNormal();
    };
    auto Rise=[&](float V){return (X^Along(V)).GetSafeNormal();};
    auto Cloth=[&](float S,float V,bool Lining=false){
        const float A=FMath::Abs(S), Q=S-Placket(V);
        const float U=V-.076f*A*A*A*Ease(.77f,1.f,V);
        const float H=Ease(.0f,.35f,FMath::Abs(Q));
        V3 Top=BodyLine(U), Bottom=BackLine(U);
        const float Tuck=Ease(.28f,.53f,V)*(1-Ease(.674f,.834f,V));
        const float Sag=Ease(.26f,.97f,A)*(.08f+.79f*Tuck);
        V3 P=Lining?Bottom:Top+(Bottom-Top)*Sag;
        P.X+=Radius(V)*Q+H*(6*Wave(V*19+S)+9*Wave(6*V+S*2)-24*Bell((V-.748f)/.126f)*Ease(.34f,.98f,-S));
        // One skirt corner has slipped further over the lip than the other.
        const float Drop=1-Ease(0,.27f,V);
        P.X+=Drop*(9*Wave(2.8f*S+9*V)-12);
        P.Z+=Drop*(H*(4.8f*Wave(S*6+V*4)+6.f*Wave(S*10))+21*S-14*Bell((S+.6f)/.22f));
        const float W=S+.079f*Wave(7*V+S)+.036f*Wave(18*V-2*S);
        const float Pull=.044f*Wave(7*S+.4f)+.045f*S;
        const float Across=Wave(12*W)+.43f*Wave(21*W+6*V)+.24f*Wave(29*W+S);
        const float Folds=14*Bell((V-.446f-Pull)/.042f)-6*Bell((V-.49f-Pull)/.02f)
            +16*Bell((V-.567f+.036f*Wave(6*S))/ .04f)
            +10*Bell((V-.332f-.023f*Wave(7*S))/.028f)
            -7*Bell((V-.69f+.19f*A)/.026f);
        // Pocket backing and collar interfacing suppress the sharpest gathers.
        const float Structure=1-.68f*Bell((V-.492f-.12f*(A-.52f))/.076f)-.38f*Ease(.73f,.9f,V);
        const float Lift=((6+6*Tuck)*Across+Folds+2.1f*Wave(26*W-32*V)+1.3f*Wave(36*S+51*V))*Structure
            +Drop*(7*Wave(9*W+.52f)+4*Wave(17*W-2*V));
        P+=Rise(U)*(H*(Lining?Lift*.18f:Lift*(1-.45f*Sag)));
        if(V>.30f && V<.9f) P.Z=FMath::Max(P.Z,462.5f);
        return P;
    };
    auto At=[&](float S,float V,float H=0.f){return Cloth(S,V)+Rise(V)*H;};
    N.Patch(116,142,Wool,[&](float U,float V){return Cloth(2*U-1,V);},Front);
    N.Patch(64,76,Serge,[&](float U,float V){return Cloth(2*U-1,V,true);},-Front);
    // Compressed side gussets and a rolled lower hem enclose the body.
    for(float Side:{-1.f,1.f}){
        N.Patch(14,85,Serge,[&](float U,float V){
            const V3 A=Cloth(Side,V), B=Cloth(Side,V,true);
            return A+(B-A)*U+X*(Side*Wave(UE_PI*U)*(4.f+2.f*Wave(V*24)));
        },X*Side);
        N.Cord(108,1.18f,Piping,[&](float T){return At(Side,T,.4f);});
        N.Stitch(90,.36f,Thread,[&](float T){return At(.967f*Side,T,.72f);});
    }
    for(float End:{0.f,1.f}){
        N.Patch(86,5,Serge,[&](float U,float V){
            V3 A=Cloth(2*U-1,End), B=Cloth(2*U-1,End,true);
            return A+(B-A)*V+Along(End)*((2*End-1)*1.9f*Wave(UE_PI*V));
        },Along(End)*(2*End-1));
    }
    N.Cord(100,1.55f,Facing,[&](float T){return At(2*T-1,0,.1f);});
    N.Stitch(62,.52f,Thread,[&](float T){return At(1.95f*T-.975f,.012f,.85f);});
    N.Stitch(62,.32f,Piping,[&](float T){return At(1.95f*T-.975f,.019f,.72f);});

    // A slightly skewed overlap follows the three original metal fasteners.
    auto Band=[&](float U,float V){
        const float T=V*.769f;
        return At(Placket(T)+Mix(-.154f,.085f,U),T,2.6f+.9f*Wave(UE_PI*U));
    };
    N.Patch(10,96,Facing,Band,Front,2.9f);
    N.Cord(96,1.08f,Shadow,[&](float T){return Band(1,T);});
    for(float A:{.1f,.89f})
        N.Stitch(112,.41f,Thread,[&](float T){return Band(A,T)+Rise(.769f*T)*.55f;});
    for(int I=7;I<=9;++I){
        float V=I/12.f;
        V3 P=At(Placket(V),V,3.9f), Normal=Rise(V);
        N.Cord(14,1.34f,Inside,[&](float T){return P+X*(T*20-10);},12);
        N.Stud(P,Normal,7.25f,1.45f,0x1d2026,13);
        N.Stud(P+Normal*1.35f,Normal,6.15f,3.65f,0x92979b);
        N.Stud(P+Normal*4.89f,Normal,4.25f,.51f,0x505763);
        N.Stud(P+Normal*5.27f,Normal,2.9f,.36f,0x969997);
    }

    // Satin lining inside the open V, with the neck tape and hanging loop.
    auto Neck=[&](float U,float V){
        const float T=.757f+.24f*V;
        return At(Placket(T)+(.04f+.52f*V)*(2*U-1),T,1.5f);
    };
    N.Patch(32,36,Inside,Neck,Front,1.75f,12);
    N.Patch(19,7,0x373943,[&](float U,float V){
        return Neck(.18f+.64f*U,.795f+.06f*V)+Rise(.95f)*1.15f;
    },Front,1.45f,12);
    N.Patch(10,6,0xb2a587,[&](float U,float V){
        return Neck(.356f+.288f*U,.774f+.081f*V)+Rise(.94f)*2.9f;
    },Front,1.2f);
    N.Cord(35,2.8f,Piping,[&](float T){
        return Neck(.407f+.186f*T,.868f+.058f*Wave(UE_PI*T))+Z*(5+15*Wave(UE_PI*T));
    });
    // The raised collar curves around the nape and rolls back on itself.
    auto Collar=[&](float U,float V){
        float S=2*U-1;
        float T=.986f-.099f*S*S;
        V3 A=At(.645f*S,T,2.2f);
        float L=1-.52f*S*S;
        return A+V3(S*(7+20*V),-V*(13+33*S*S),V*(65*L+5*Wave(4*S)))
            +Rise(T)*(4*Wave(UE_PI*V));
    };
    N.Patch(76,12,Shadow,Collar,Out,4.f,12);
    N.Cord(88,1.65f,Piping,[&](float T){return Collar(T,1);});
    N.Stitch(55,.49f,Thread,[&](float T){return Collar(T,.906f)+Out*.75f;});
    for(float Side:{-1.f,1.f}){
        // Wide lapels break into distinct lower and upper points at the gorge.
        auto Lapel=[&](float U,float V){
            const float V0=.754f+.158f*V;
            const float Spread=(.006f+.43f*V+.058f*Wave(UE_PI*V))*Side;
            const float Width=.038f+.381f*V+.053f*Wave(UE_PI*V);
            const float T=V0-.046f*U*V+.024f*U*Ease(.84f,1.f,V);
            // The placket leans toward the right armhole. Turn that lapel
            // back a little further to clear the crown of the sleeve.
            const float S=Placket(V0)+(Spread+Side*U*Width)*(Side>0?.82f:1.f);
            const float Roll=(4.4f+10.f*Wave(2.84f*U)+4.f*U)*(.36f+.64f*V);
            return At(S,T,Roll+3.2f+1.7f*Wave(8*V)*U+(Side>0?U*V*9:0));
        };
        N.Patch(24,38,Facing,Lapel,Front,4.4f,12);
        N.Cord(48,1.18f,Piping,[&](float T){return Lapel(1,T);});
        N.Cord(28,1.29f,Piping,[&](float T){return Lapel(T,1);});
        N.Stitch(27,.49f,Thread,[&](float T){return Lapel(.93f,T)+Front*.84f;});
        N.Stitch(14,.42f,Thread,[&](float T){return Lapel(T,.96f)+Front*.82f;});
        auto Wing=[&](float U,float V){
            V3 A=Lapel(U*.78f,1)+Front*(4.9f+6*U)+Along(.91f)*(2+13*U*U);
            V3 B=Collar(.5f+Side*(.23f+.27f*U),1);
            return A+(B-A)*V+Front*(13*Wave(UE_PI*V));
        };
        N.Patch(23,18,Serge,Wing,Front,4.8f,12);
        N.Cord(32,1.36f,Piping,[&](float T){return Wing(T,0);});
        N.Stitch(16,.55f,Thread,[&](float T){return Wing(T,.075f)+Front*.86f;});
        // Split-jet pockets. Narrow openings sit between two rolled welts.
        auto Pocket=[&](float U,float V,float H){
            const float T=.445f+.073f*U+.026f*V+(Side<0?.028f:0.f);
            return At(Side*(.354f+.403f*U-.033f*V),T,H);
        };
        N.Patch(31,9,Inside,[&](float U,float V){return Pocket(U,V,3.f);},Front,3.2f,12);
        for(int J=0;J<2;++J){
            N.Patch(29,8,Facing,[&](float U,float V){
                return Pocket(U,.56f*J+.44f*V,5.2f+1.9f*Wave(UE_PI*V));
            },Front,2.45f);
            N.Stitch(21,.41f,Thread,[&](float T){return Pocket(T,.11f+.78f*J,7.16f);});
        }
        for(float A:{0.f,1.f})
            N.Cord(8,1.35f,Piping,[&](float T){return Pocket(A,T,6.6f);});

        // Tapered sleeves turn at different elbows and settle across the lap.
        auto Axis=[&](float T){
            if(Side<0)return Rail({{222,1051,802},{184,1003,746},{163,956,653},{168,894,564},
                {149,800,539},{123,705,535},{126,631,545},{163,572,536},
                {228,551,550},{302,571,559}},T);
            return Rail({{565,1049,785},{588,1003,728},{590,926,666},{584,856,596},
                {582,779,549},{579,697,532},{575,620,530},{566,539,528},
                {534,465,513},{490,409,458}},T);
        };
        auto Sleeve=[&](float T,float A,float Extra=0.f){
            const V3 Tangent=(Axis(FMath::Min(1.f,T+.001f))-Axis(FMath::Max(0.f,T-.001f))).GetSafeNormal();
            const V3 Across=(Z^Tangent).GetSafeNormal();
            const V3 Up=Tangent^Across;
            const float B=A+.045f*Wave(12*T);
            const float L=T+.03f*Wave(A+T*6);
            const float Crease=7*Bell((L-.544f)/.037f)-5*Bell((L-.58f)/.023f)
                +8*Bell((L-.611f)/.032f)-4*Bell((L-.65f)/.022f)+6.5f*Bell((L-.731f)/.033f)
                +5.4f*Bell((L-.838f)/.021f);
            const float Flute=(2.1f*Wave(4*B+7*T)+1.28f*Wave(9*B-5*T))*(1-Ease(.83f,.93f,T));
            float R=Extra+Flute+.79f*Crease+1.46f*Wave(19*T+3*A);
            const float Shoulder=Ease(.0f,.135f,T);
            float Width=43+16*Shoulder-18*Ease(.22f,.9f,T)+R;
            float Depth=32+20*Shoulder-24*Ease(.22f,.89f,T)+R*.79f;
            V3 P=Axis(T)+Across*(Width*Wave(B))+Up*(Depth*FMath::Cos(B));
            if(P.Y>508)P.Z=FMath::Max(461.f,P.Z);
            return P;
        };
        // A closed tube has no single facing direction. Keep U x V pointing
        // out around the arm and wind the lining the opposite way.
        N.Patch(94,48,Wool,[&](float U,float V){return Sleeve(U,UE_TWO_PI*V);},V3::ZeroVector);
        N.Patch(9,42,Serge,[&](float U,float V){
            const V3 A=Sleeve(0,UE_TWO_PI*(1-V));
            return A+(Axis(0)-A)*U+Along(.91f)*(U*(2-U)*22);
        },V3::ZeroVector);
        N.Cord(46,1.45f,Piping,[&](float T){return Sleeve(.081f,UE_TWO_PI*T,1);});
        N.Stitch(49,.45f,Thread,[&](float T){return Sleeve(.091f,UE_TWO_PI*T,1);});
        N.Cord(94,1.24f,Serge,[&](float T){return Sleeve(.06f+.84f*T,Side*1.03f,.82f);});
        N.Stitch(90,.42f,Thread,[&](float T){return Sleeve(.059f+.841f*T,Side*.948f,.82f);});
        N.Patch(15,112,Serge,[&](float U,float V){
            return Sleeve(.886f+.114f*U,UE_TWO_PI*V,4.6f+.64f*Wave(56*UE_PI*V));
        },V3::ZeroVector,4.7f,12);
        N.Patch(8,36,Inside,[&](float U,float V){
            return Sleeve(.938f+.061f*U,UE_TWO_PI*(1-V),-.9f);
        },V3::ZeroVector);
        N.Patch(4,36,Inside,[&](float U,float V){
            return Axis(.94f)+(Sleeve(.94f,UE_TWO_PI*(1-V),-.7f)-Axis(.94f))*U;
        },V3::ZeroVector);
        for(float J:{.89f,.993f}){
            N.Cord(50,1.21f,Piping,[&](float T){return Sleeve(J,UE_TWO_PI*T,4.95f);});
            N.Stitch(41,.48f,Thread,[&](float T){return Sleeve(J+(J<.9f?.011f:-.012f),UE_TWO_PI*T,5.77f);});
        }
    }
}

