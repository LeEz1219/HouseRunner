// Brushed charcoal chore coat draped over the top rail of chair 442.
// Positions use the room's UE axes. The pack on the seat remains separate.
// The front and the facing share a shoulder line. Raised tailoring follows
// the same drape function as the underlying shell, even at the pleats.
inline void ChairCoat(Needle& N)
{
    constexpr float TauC=6.28318530718f;
    constexpr uint32 Wool=0x474950,Inset=0x393b43,Edge=0x686b74,Thread=0x938f88;
    const V3 Face(0,-1,0),Rear(0,1,0);
    auto Across=[](float Q){return 2.f*Q-1.f;};
    auto Blend=[](float A,float B,float F){return A+F*(B-A);};
    auto Width=[](float T){return 226.f-24.f*Bell((T-.47f)*4.f)+13.f*Ease(.57f,.98f,T);};
    auto Shell=[&](float S,float T){
        const float Yoke=Bell(T*4.f);
        const float Hem=Ease(.68f,1.f,T);
        const float U=S+.028f*Wave(5.f*T+3.f*S)+.021f*T;
        const float Pull=Wave(U*12.3f+1.26f*Wave(T*4.f))+ .53f*Wave(26.f*U+5.f*T+.8f);
        const float Valley=Bell((U-.74f-.045f*Wave(T*7.f))*11.f)
                         +Bell((U+.71f+.047f*Wave(T*6.f))*9.f);
        const float Diagonal=T+.118f*FMath::Abs(S)+.015f*Wave(9.f*S);
        const float Gather=Bell((Diagonal-.44f)*41.f)-.60f*Bell((Diagonal-.408f)*53.f)
                          +.58f*Bell((Diagonal-.513f)*40.f)-.34f*Bell((Diagonal-.482f)*64.f);
        const float Ruck=Bell((T-.92f+.045f*S)*46.f)*Wave(9.f*S);
        const float X=2330.f+Width(T)*S+4.4f*Wave(T*6.f)-8.f*T*T
                    +2.7f*S*S*Wave(11.f*T+S*3.f);
        const float Depth=448.f+6.f*Wave(T*5.f)+15.f*Hem-9.f*S*S
                    +(4.f+7.8f*T)*Pull-12.f*Valley
                    +(4.f+6.f*FMath::Abs(S))*Gather+Ruck*4.f
                    +1.95f*Wave(48.f*U-2.f*T)*Hem;
        const float Height=866.f-664.f*T-21.f*S*S*Yoke
                       +Hem*(10.f*Wave(U*6.4f)+6.f*Wave(U*12.3f+.7f)+8.f*S+10.f*Bell(9.f*S));
        return V3(X,-Depth,Height);
    };
    // The outer front extends below the seat. A shorter inner lining ends
    // on the chair side of the rail, with clearance above the seat cushion.
    N.Patch(108,94,Wool,[&](float U,float V){return Shell(Across(U),V);},Face,4.1f);
    auto Roll=[&](float S,float T){
        const V3 Start=Shell(S,0.f);
        const float X=Start.X;
        const float Pleat=Wave(12.3f*S)+.48f*Wave(25.f*S);
        const float Drop=S*S;
        const float B=3.8f*Pleat;
        return Rail({ Start,
            V3(X,-435.f-B,896.f-12.f*Drop),
            V3(X-.6f*S,-414.f-B*.45f,902.8f-2.2f*Drop),
            V3(X-2.f*S,-390.f,904.95f+.41f*Pleat*Pleat+.48f*Drop),
            V3(X-3.f*S,-365.f+B*.45f,902.3f-2.5f*Drop),
            V3(X-5.f*S,-349.f+B,889.f-9.f*Drop),
            V3(X-7.f*S,-338.f+B,855.f-14.f*Drop),
            V3(X-11.f*S,-328.f+1.6f*B,805.f-18.f*Drop),
            V3(X-15.f*S,-321.f+1.8f*B,743.f-14.f*Drop),
            V3(X-18.f*S,-303.f+2.f*B,669.f-16.f*Drop),
            V3(X-17.f*S,-285.f+2.4f*B,590.f-12.f*Drop+6.f*Pleat)
        },T);
    };
    N.Patch(84,40,Wool,[&](float U,float V){return Roll(Across(U),V);},V3::ZeroVector,4.1f);
    N.Cord(84,1.9f,Edge,[&](float T){return Roll(Across(T),1.f)+Rear*.6f;});
    N.Stitch(55,.53f,Thread,[&](float T){return Roll(.97f*Across(T),.989f)+Rear*.94f;});
    // Continuous raised bottom facing with twin lines of edge stitching.
    auto HemBand=[&](float U,float V){
        return Shell(Across(U),1.f-.033f*V)+Face*(1.1f+1.6f*Wave(3.14159f*V));
    };
    N.Patch(106,5,0x3d3e45,HemBand,Face,1.65f);
    N.Cord(90,1.42f,Inset,[&](float T){return HemBand(T,0.f);});
    N.Stitch(72,.57f,Thread,[&](float T){return HemBand(T,.79f)+Face*.64f;});
    for(float Hand:{-1.f,1.f}){
        N.Cord(72,1.55f,Inset,[&](float T){return Shell(Hand*.99f,T)+Face*.33f;});
        N.Cord(56,1.24f,Edge,[&](float T){return Roll(Hand*.99f,T);});
        N.Stitch(76,.54f,Thread,[&](float T){return Shell(Hand*.958f,T)+Face*.87f;});
        N.Cord(52,1.35f,Inset,[&](float T){
            return Shell(Hand*(.89f-.15f*Wave(3.14f*T)),.074f+.91f*T)+Face*.3f;
        });
    }

    // Front placket, overlapping return and horn buttons. A small contrasting
    // shank and a recessed darker centre catch light as the camera passes.
    auto Placket=[&](float U,float V){
        const float T=.165f+.831f*V;
        const float S=(-14.f+34.f*U+5.f*Wave(4.f*V))/Width(T);
        return Shell(S,T)+Face*(5.9f+1.9f*Wave(3.14159f*U)+.8f*Wave(6.28f*V));
    };
    auto Button=[&](V3 P,float R){
        N.Stud(P,Face,R,2.9f,0x24252b,0);
        N.Stud(P+Face*2.75f,Face,R*.79f,1.45f,0xa48259,5);
        N.Stud(P+Face*4.10f,Face,R*.57f,1.f,0x342e29,0);
        for(float D:{-1.f,1.f})
            N.Stud(P+Face*5.05f+V3(D*R*.21f,0.f,0.f),Face,R*.119f,.66f,0xcdb58d,5);
    };
    N.Patch(8,70,0x585961,Placket,Face,6.7f);
    N.Cord(62,1.28f,Edge,[&](float T){return Placket(1.f,T);});
    for(float S:{.11f,.89f})
        N.Stitch(65,.55f,Thread,[&](float T){return Placket(S,T)+Face*.67f;});
    for(int32 I=0;I<5;++I){
        const float V=.108f+.188f*I;
        const V3 P=Placket(.55f,V);
        N.Cord(5,1.2f,0x292a30,[&](float T){return P+Face*.78f+V3(0,0,-13.f+26.f*T);});
        Button(P,10.25f);
    }

    // V-neck facing, folded lapels and a curved stand collar that sits over
    // the wood. The two sides are cut independently for a natural overlap.
    N.Patch(28,31,0x24262e,[&](float U,float V){
        return Shell(Across(U)*(.375f-.359f*V),.221f*V)+Face*(3.8f+Wave(3.14f*V));
    },Face,4.8f);
    auto Collar=[&](float U,float V){
        const float A=(U-.5f)*3.66f;
        const float X=2330.f+(97.f+16.f*V)*Wave(A);
        const float Y=-428.f+(69.f+8.f*V)*Wave(A+1.5707963f);
        const float BaseY=428.f-69.f*Wave(A+1.5707963f);
        // The rail has radius 15 and its highest point is z=900.
        const float Foot=889.f+14.f*Bell((BaseY-390.f)*.026f)
                        -37.f*Ease(411.f,447.f,BaseY);
        const float Top=956.f-39.f*FMath::Pow(FMath::Abs(A/1.83f),3.f)
                       +2.4f*Wave(A*3.f)-2.f*Wave(A);
        const float Z=Blend(Foot,Top,V);
        return V3(X,Y,Z);
    };
    N.Patch(52,10,Inset,Collar,Rear,5.1f);
    N.Cord(64,2.52f,Edge,[&](float U){return Collar(U,1.f);});
    N.Stitch(46,.55f,Thread,[&](float U){return Collar(U,.86f)+Rear*1.25f;});
    for(float S:{-1.f,1.f}){
        auto Revers=[&](float U,float V){
            const float Fold=(.345f-.336f*V);
            const float Span=.22f*(1.f-.86f*V)+.073f*Bell((V-.31f)*5.2f);
            const float T=.028f+.217f*V-.014f*U+.006f*S;
            const float B=S*(Fold+Span*U);
            V3 P=Shell(B,T);
            P.Y-=11.f+7.f*Wave(3.14159f*U)*(1.f-.38f*V)+3.8f*U*Bell((V-.28f)*5.f);
            P.Z+=5.f*Wave(3.14f*U)*(1.f-V);
            return P;
        };
        N.Patch(14,28,0x575860,Revers,Face,6.f);
        N.Cord(28,1.45f,Edge,[&](float T){return Revers(1.f,T);});
        N.Stitch(22,.61f,Thread,[&](float T){return Revers(.87f,T)+Face*.72f;});
        auto Leaf=[&](float U,float V){
            const V3 A=Collar(S>0?1.f-.20f*U:.20f*U,1.f);
            const V3 B=Revers(U,.085f+.18f*U)+Face*4.f;
            const V3 M=(A+B)*.5f+V3(20.f*S*U,-33.f,9.f*U);
            return Rail({A,M,B},V);
        };
        N.Patch(14,18,0x50525b,Leaf,Face,5.7f);
        N.Cord(15,1.65f,Edge,[&](float T){return Leaf(T,1.f);});
        N.Cord(22,1.56f,Edge,[&](float T){return Leaf(1.f,T);});
        N.Cord(32,1.45f,Edge,[&](float T){return Revers(0.f,T);});
        N.Stitch(12,.62f,Thread,[&](float T){return Leaf(T,.953f)+Face*.78f;});
        // Contour the high yoke seam from each lapel to the sleeve crown.
        N.Cord(24,1.15f,Inset,[&](float U){
            return Shell(S*(.50f+.45f*U),.12f-.065f*U+.021f*Wave(3.14f*U))+Face*.41f;
        });
    }

    // Rounded patch pockets have a real rolled top edge and a lifted flap.
    for(float S:{-1.f,1.f}){
        auto Pocket=[&](float U,float V){
            const float Q=Across(U),K=Ease(.83f,1.f,V);
            const float B=S*(.459f+.249f*Q*(1.f-.17f*K*K));
            const float T=.509f+.245f*V-.026f*Q-.016f*Q*Q*K;
            V3 P=Shell(B,T);
            P.Y-=2.4f+(10.f+3.4f*Wave(7.2f*U))*(1.f-Q*Q)*(1.f-K);
            return P;
        };
        N.Patch(28,26,0x44454d,Pocket,Face,3.4f);
        N.Cord(24,2.37f,Inset,[&](float T){return Pocket(T,.045f)+Face*.64f;});
        for(float U:{.04f,.96f})
            N.Stitch(20,.67f,Thread,[&](float T){return Pocket(U,T)+Face*.67f;});
        N.Stitch(18,.62f,Thread,[&](float T){return Pocket(T,.963f)+Face*.68f;});
        auto Flap=[&](float U,float V){
            const float Q=Across(U);
            const float B=S*(.459f+.273f*Q*(1.f-.055f*V));
            const float T=.472f-.026f*Q+(.066f+.022f*(1.f-FMath::Abs(Q)))*V;
            V3 P=Shell(B,T);
            P.Y-=6.f+13.f*Ease(0.f,.55f,V)*(1.f-Q*Q)+2.1f*Wave(3.14f*V);
            return P;
        };
        N.Patch(24,10,0x585b65,Flap,Face,5.2f);
        N.Cord(24,1.56f,Edge,[&](float U){return Flap(U,1.f);});
        N.Stitch(18,.57f,Thread,[&](float U){return Flap(U,.89f)+Face*.71f;});
        Button(Flap(.5f,.58f),8.5f);
    }

    // A slanted welt pocket over the upper chest.
    auto Welt=[&](float U,float V){
        V3 P=Shell(-.706f+.493f*U,.282f+.024f*U+.025f*V);
        P.Y-=4.7f+2.7f*Wave(V*3.14f);
        return P;
    };
    N.Patch(24,5,0x51535c,Welt,Face,5.f);
    N.Cord(22,2.1f,Inset,[&](float T){return Welt(T,0.f);});
    N.Stitch(15,.61f,Thread,[&](float T){return Welt(T,.77f)+Face*.68f;});

    for(float S:{-1.f,1.f}){
        // Unequal hangs and bent elbows. The sleeve bends outwards around
        // each post before dropping under its own weight beside the seat.
        auto Arm=[&](float T){
            return Rail({
                V3(2330.f+118.f*S,-433.f,817.f),
                V3(2330.f+226.f*S,-451.f-4.f*S,827.f+4.f*S),
                V3(2330.f+272.f*S,-450.f-3.f*S,754.f+7.f*S),
                V3(2333.f+285.f*S,-450.f+6.f*S,668.f+9.f*S),
                V3(2335.f+288.f*S,-457.f+9.f*S,588.f+12.f*S),
                V3(2338.f+291.f*S,-471.f+12.f*S,508.f+12.f*S),
                V3(2342.f+289.f*S,-483.f+17.f*S,431.f+15.f*S),
                V3(2346.f+286.f*S,-493.f+18.f*S,355.f+17.f*S),
                V3(2349.f+285.f*S,-499.f+21.f*S,275.f+20.f*S)
            },T);
        };
        auto Sleeve=[&](float U,float T,float Lift=0.f,float Collapse=1.f){
            const V3 D=(Arm(FMath::Min(T+.001f,1.f))-Arm(FMath::Max(0.f,T-.001f))).GetSafeNormal();
            const V3 L=V3(-D.Z,0.f,D.X).GetSafeNormal();
            const V3 F=D^L;
            const float A=TauC*U+.17f*Wave(T*4.6f+S)+.10f*S;
            const float Ca=Wave(A+1.5707963f),Sa=Wave(A);
            const float Taper=Ease(.13f,.88f,T);
            const float SetIn=.13f+.87f*Ease(0.f,.143f,T);
            const float Elbow=Bell((T-.606f+.026f*S)*7.8f);
            const float Shoulder=Bell((T-.224f)*10.f);
            const float Gather=Bell((T-.865f)*23.f);
            const float Bias=T+.028f*Wave(A+.87f*S+T*5.4f)+.012f*Wave(2.f*A+T*8.f)+.009f*S*Wave(13.f*T+2.4f);
            const float Depth=(.68f+.29f*Wave(A+.71f*S));
            const float Fold=Elbow*Depth*(5.4f*Wave(Bias*78.f+S)+2.6f*Wave(Bias*106.f-1.9f*S))
                           +Shoulder*Depth*(2.8f*Wave(66.f*Bias)+1.64f*Wave(Bias*97.f))
                           +Gather*(2.8f*Wave(A*6.f+S)+2.4f*Wave(Bias*129.f));
            const float LongFold=(2.9f*Wave(5.f*A+T*4.1f)+1.72f*Wave(8.f*A+6.f*T+S)
                                +1.2f*Wave(13.f*A-3.4f*T))*(1.f-.83f*Ease(.84f,.94f,T));
            const float Pinch=4.5f*Bell((Bias-.64f)*50.f)+4.1f*Bell((Bias-.544f)*45.f);
            const float R=Lift+Fold+LongFold-Pinch;
            const float RX=Blend(66.f,46.f,Taper)+R;
            const float RY=Blend(49.f,43.f,Taper)+R;
            return Arm(T)+(Collapse*SetIn)*(L*(Ca*RX)+F*(Sa*RY));
        };
        auto Wrap=[&](float U,float V){return Sleeve(U,V*.917f);};
        N.Patch(60,108,Wool,Wrap,V3::ZeroVector,3.8f);
        // Close the sleeve crown inside the shoulder. The seam falls over
        // the armhole rather than ending at two exposed transverse cuts.
        N.Patch(60,6,Wool,[&](float U,float V){
            return Sleeve(U,0.f,0.f,.015f+.985f*V)+V3(-S*6.f,2.f,-2.f)*(1.f-V*V);
        },V3::ZeroVector);
        auto Armhole=[&](float U){return .159f+.024f*Wave(TauC*U+.33f*S);};
        N.Cord(60,1.71f,Edge,[&](float U){return Sleeve(U,Armhole(U),.63f);});
        N.Stitch(50,.62f,Thread,[&](float U){return Sleeve(U,Armhole(U)+.010f,1.1f);});
        const float Seam=S>0?.052f:.448f;
        N.Cord(92,1.13f,Edge,[&](float V){return Sleeve(Seam,.17f+.735f*V,.83f);});
        N.Stitch(70,.56f,Thread,[&](float V){return Sleeve(Seam+.014f*S,.17f+.735f*V,1.16f);});
        // Rib-knit tubes, a contrasting interior and two bound cuff rims.
        auto Cuff=[&](float U,float V){
            const float T=.902f+.098f*V;
            const float Rib=1.14f*Wave(TauC*U*25.f);
            return Sleeve(U,T,3.f+Rib-1.8f*Wave(3.14159f*V));
        };
        N.Patch(100,9,0x34353d,Cuff,V3::ZeroVector,4.75f);
        N.Patch(60,7,0x1f2027,[&](float U,float V){
            return Sleeve(1.f-U,.83f+.17f*V,-3.95f);
        },V3::ZeroVector);
        N.Patch(60,5,0x17181d,[&](float U,float V){
            return Sleeve(U,.832f,-3.95f,1.f-.992f*V)+V3(0,0,9.f)*V;
        },V3::ZeroVector);
        for(float V:{0.f,1.f})
            N.Cord(64,2.48f,Edge,[&](float U){return Sleeve(U,.902f+.098f*V,2.2f);});
        N.Stitch(43,.61f,Thread,[&](float U){return Sleeve(U,.914f,4.8f);});
        // Cuff fastening tabs are mirrored, with an inset horn stud.
        auto Tab=[&](float U,float V){
            const float Angle=.25f+S*(.254f*U-.108f);
            return Sleeve(Angle,.936f+.039f*V,6.1f+1.7f*Wave(U*3.14f));
        };
        N.Patch(18,5,0x494950,Tab,Face,5.4f);
        N.Stitch(11,.53f,Thread,[&](float T){return Tab(T,.82f)+Face*.8f;});
        Button(Tab(.34f,.5f),7.4f);
    }
}

