// Chair 443. Retain the original pouch-like volume facing the desk,
// the grey trim, and the two dark hanging loops as folded sleeves.
inline void RailJersey(Needle& N){
    constexpr uint32 Fleece=0x333841, Rib=0x22272f, Edge=0x626774, Stitch=0xb4ae9f, Band=0x485365;
    const V3 X(1,0,0),Y(0,1,0),Z(0,0,1);
    auto Axis=[](float T){
        return Rail({{1466,745,383},{1462,749,533},{1467,751,708},{1479,751,850},
                     {1488,751,895},{1517,751,911},{1555,750,895},{1613,743,854},
                     {1690,741,789},{1737,748,710},{1767,750,571},{1794,757,481},
                     {1814,752,463}},T);
    };
    auto Body=[&](float S,float T){
        V3 P=Axis(T);
        const float RailEase=Bell((T-.424f)*12.f);
        const float Ripples=Wave(11*S+T*7)+.47f*Wave(19*S-5*T)+.2f*Wave(36*S+22*T);
        float Pocket=Bell((T-.871f)*11);
        const float Bunch=Wave(16*S+5*T)*Wave(38*T-2*S);
        float W=179-25*Bell((T-.658f)*9)+6*Wave(12*T)+5*T;
        P.Y+=S*W+8*Wave(13*T+3*S);
        P.Z+=(1-RailEase)*(7*Wave(5*S+13*T)+4*Bunch)*Ease(1.f,.92f,T);
        P.X+=(1-RailEase)*(10*Ripples+5*Bunch+7*Wave(34*T+S*6))*(1-.42f*Pocket);
        P.Z+=(2+1.75f*Wave(15*S))*RailEase;
        P.X-=S*S*Ease(.55f,.72f,T)*(44+15*Wave(14*T));
        P.X+=13*Pocket*Wave(4*S+1);
        return P;
    };
    N.Patch(96,124,Fleece,[&](float U,float V){return Body(1-U*2,V);},V3::ZeroVector,5.f);
    auto Normal=[&](float S,float T){
        V3 A=Body(S+.0005f,T)-Body(S-.0005f,T);
        V3 B=Body(S,T+.0005f)-Body(S,T-.0005f);
        return (B^A).GetSafeNormal(1.e-10f,X);
    };
    auto On=[&](float S,float T,float H){return Body(S,T)+Normal(S,T)*H;};
    // Shoulder tape, bottom rib-knit band, and the slumped lining
    // that returns from the bottom seam to the inside of the chair.
    auto Inner=[&](float S,float V){
        const V3 Low=Body(S,1),Top=Body(S,.583f);
        const V3 Bend(1628+5*Wave(11*S),750+S*166,479+3*Wave(21*S));
        return Rail({Top,V3(1609,750+S*155,732),V3(1628,750+S*162,526),Bend,Low},V);
    };
    N.Patch(80,56,0x242831,[&](float U,float V){return Inner(U*2-1,V);},-X,2.2f);
    // Closing fabric at both flanks, pleated where compressed by the seat.
    for(float Side:{-1.f,1.f}){
        N.Patch(24,60,0x313641,[&](float U,float V){
            V3 A=Inner(Side,V),B=Body(Side,.583f+.417f*V);
            float Relax=Wave(UE_PI*U)*Wave(UE_PI*V);
            return A+(B-A)*U+Y*Side*(4*Wave(V*21+7*U)+6*Wave(17*U-3*V)+4)*Relax;
        },Side*Y,2.25f);
        N.Stitch(68,.72f,0x978d7e,[&](float V){return On(.969f*Side,.577f+.423f*V,.81f);});
    }
    for(float T:{.011f,.965f}){
        N.Patch(155,7,Rib,[&](float U,float V){
            return On(2*U-1,T+V*.021f,2+.88f*Wave(U*230.f));},T>.8f?X:-X,2.6f);
        N.Stitch(60,.57f,Stitch,[&](float U){return On(2*U-1,T+.019f,3);});
    }
    for(float Side:{-1.f,1.f}){
        N.Cord(94,1.72f,Edge,[&](float T){return On(Side,T,.55f);});
        // Two inset pockets with bar tacks. The opening follows the torso folds.
        auto Pocket=[&](float S,float T,float Rise=0.f){
            const float U=Side*(.08f+S*(.48f+.34f*Ease(.07f,.98f,T)));
            float V=.776f+.177f*T;
            return On(U,V,3.f+Rise+9*Wave(UE_PI*S)*Wave(UE_PI*T)+6*S*(1-T));
        };
        N.Patch(28,22,0x444952,[&](float U,float V){return Pocket(U,V);},X,3.2f);
        N.Cord(28,3.1f,Rib,[&](float T){return Pocket(1,T,1.f);});
        N.Stitch(21,.61f,Stitch,[&](float T){return Pocket(.93f,T,1.25f);});
        N.Stitch(18,.53f,Stitch,[&](float U){return Pocket(U,.05f,1.2f);});
        N.Stud(Pocket(.94f,.041f,1.f),X,2.64f,1.2f,0xa99376);
        // Zip tape and interleaved metal teeth.
        N.Patch(5,55,Rib,[&](float U,float V){return On(Side*.071f*U,.565f+.425f*V,2.f);},X,1.4f);
        N.Stitch(60,.53f,Edge,[&](float T){return On(Side*.059f,.573f+.408f*T,2.9f);});
        for(int I=0;I<68;++I){
            const float T=.58f+.0059f*(I+(Side<0?.5f:0));
            N.Patch(3,2,0x838589,[&](float U,float V){
                return On(Side*(U*.028f-.004f),T+.0026f*V,3.3f+.55f*Wave(UE_PI*V));},X,1.3f,5);
        }
    }
    auto Slider=On(0,.605f,5);
    N.Stud(Slider,X,7,3.8f,0x87827c);
    N.Cord(20,1.8f,0xb3aea4,[&](float T){
        return Slider+V3(5+Wave(UE_PI*T)*13,Wave(UE_TWO_PI*T)*5,-30*Wave(UE_PI*T));
    },5);
    // Hood drapes down the wall side. Rolled edge frames a recessed throat.
    auto Hood=[&](float U,float V){
        const float A=UE_TWO_PI*U, S=FMath::Cos(A),C=Wave(A);
        const float Width=106-19*V+23*Wave(UE_PI*V);
        V3 Center=Rail({{1584,752,902},{1512,749,959},{1451,743,925},{1423,751,846},{1418,759,754}},V);
        float Roll=Ease(.09f,.76f,V);
        Center.Y+=Width*C*(1-.27f*V)+3*Wave(A*3+V*7);
        float Depth=S*(23+7*Wave(A*4+3*V)+12*Wave(UE_PI*V))+5*Wave(9*A+8*V)+5*Wave(20*V+4*A);
        Center.X-=Depth*Roll;
        Center.Z+=Depth*(1-Roll)+V*V*(42*S+20*C+16*Wave(3*A+.6f));
        return Center;
    };
    N.Patch(68,35,Band,Hood,V3::ZeroVector,4.f);
    N.Cord(90,4.6f,Rib,[&](float T){return Hood(T,1);});
    N.Cord(41,1.1f,Edge,[&](float T){return Hood(0,T);});
    for(float D:{-1.f,1.f}){
        auto Eye=On(D*.385f,.600f,6);
        N.Stud(Eye,X,6.8f,3.4f,0x948c7a);
        auto DrawString=[&](float T){
            return On(D*(.385f-.102f*Wave(T*3.09f)+.041f*T),.6f+T*(D>0?.163f:.193f),12+8*Wave(UE_PI*T));
        };
        N.Cord(39,2.45f,0xc2b5a1,DrawString,4,10);
        N.Cord(5,3.08f,0x8f8171,[&](float T){return DrawString(.936f+.064f*T);},5);
        // Sleeves over the rail. Wide flattened shoulder, gathered elbow
        // and tapered hollow ribbed wrist, with a contrasting double stripe.
        auto Spine=[&](float V){
            return Rail({{1593,746+D*127,856},{1549,748+D*146,940},{1484,751+D*145,942},
                         {1421,754+D*148,832},{1427,754+D*154,674},{1402,749+D*132,546},
                         {1413,742+D*116,413},{1422,729+D*105,293+D*31},{1452,730+D*83,178+D*44}},V);
        };
        auto Sleeve=[&](float U,float V,float H){
            float T=UE_TWO_PI*U+.35f*Wave(5*V+D);
            V3 P=Spine(V),Dir=(Spine(V+.001f)-Spine(V-.001f)).GetSafeNormal();
            V3 B=(Dir^Y).GetSafeNormal(),A=(B^Dir).GetSafeNormal();
            const float Bellows=Bell((V-.61f)*8)+Bell((V-.823f)*16);
            float Roll=Bellows*(5.3f*Wave(59*V+1.7f*Wave(T)+D)+3*Wave(95*V+2.15f*Wave(T+D)));
            float Ribbing=Ease(.89f,.92f,V)*1.3f*Wave(T*28);
            const float Pleat=Wave(3*T+12*V+2*D)+.58f*Wave(5*T-9*V)+.38f*Wave(9*T+12*V);
            float Drag=Bell((V-.31f)*8)*Wave(40*V+3*Wave(T+2*V)-D);
            float W=55.f-17.f*V+4*Wave(7*V+D)+3*Pleat-9*Ease(.84f,.91f,V)+Roll*.81f+H+Ribbing+4*Drag;
            float R=20+5*Ease(.27f,.55f,V)-9*Ease(.84f,.92f,V)+5.5f*Pleat+Roll+H+Ribbing+3*Drag;
            R=FMath::Max(6.f,R);
            float Taper=.17f+.83f*Ease(0,.12f,V);
            return P+(A*FMath::Cos(T)*W+B*Wave(T)*R)*Taper;
        };
        N.Patch(76,115,Fleece,[&](float U,float V){return Sleeve(U,V,0);},V3::ZeroVector,3.f);
        N.Patch(88,14,Rib,[&](float U,float V){return Sleeve(U,.897f+.103f*V,2.9f);},V3::ZeroVector,3.5f);
        for(float T:{.919f,.940f})N.Patch(88,3,0x939aa1,[&](float U,float V){
            return Sleeve(U,T+.009f*V,3.65f);},V3::ZeroVector);
        N.Cord(62,1.45f,Band,[&](float U){return Sleeve(U,.89f,1);});
        // The contrast stripe rolls from the shoulder toward the outer wrist.
        const float Line=D<0?.533f:.863f;
        for(float Q:{Line,Line+.039f}){
            auto Ribbon=[&](float U,float V){
                return Sleeve(Q+.023f*U+.053f*V,.065f+V*.832f,1.42f);
            };
            N.Patch(3,116,Q==Line?0x939da7:0x717b85,Ribbon,V3::ZeroVector,.71f);
        }
        N.Cord(75,1.28f,Edge,[&](float V){return Sleeve(.26f+.044f*V,.15f+V*.74f,1);});
        N.Stitch(88,.57f,0x9b9b92,[&](float V){return Sleeve(.28f+.044f*V,.15f+V*.74f,1.35f);});
    }
    // Limit inner faces at the rounded chair crown while retaining folded
    // thickness. Keep a slight clearance above the rail and roll off on the sides.
    for(auto& Face:N.Faces)for(auto* C:{&Face.A,&Face.B,&Face.C}){
        auto& P=C->P;
        if(P.Z>841 && P.X>1477 && P.X<1580){
            const float D=FMath::Abs(P.X-1520);
            const float Fill=(1.f-Ease(14,49,D))*Ease(841,865,P.Z);
            float Under=FMath::Max(0.f,908-P.Z);
            P.Z+=Fill*Under*.99f;
        }
    }
}
