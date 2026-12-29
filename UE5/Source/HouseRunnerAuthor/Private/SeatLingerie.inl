// The two accessories are independent, editable assets. Local X runs across
// the garment, Y towards its lower hem. One real millimetre = one scene cm.
// The pattern IDs below are used only for authoring and contact reports.
namespace Underthings {
constexpr int Bra=1201, Briefs=1202;
constexpr uint32 Silk=0xb3133c, Wine=0x720e2d, Rose=0xe56b83, Velvet=0x401326;
constexpr uint32 Lace=0x1c1120, Thread=0x542637, Gold=0xfbc585;
const V3 Up(0,0,1);
inline bool IsSeat(int Group){return Group==Bra||Group==Briefs;}
inline TArray<Item> Seats(){
    auto Seat=[](const TCHAR* Name,FVector Center,int Id,int Pad){
        return Item{TEXT("Dining"),Name,FString(TEXT("/Game/HouseRunner/ApartmentMeshes/Dining/"))+Name,Center,Id,0,Pad};
    };
    return {Seat(TEXT("SM_Dining_LaceBra"),{2324,-142,455.5},Bra,2290),
            Seat(TEXT("SM_Dining_LaceBriefs"),{1773,750,455.5},Briefs,2317)};
}

// Bias-cut elastic. The crown and edge stitches follow the bending strap,
// including the small roll as it doubles back through the metal slider.
template<class Path>
void Elastic(Needle& N,Path Axis,float Width,uint32 Tint,float Roll=0.f){
    auto Band=[&](float T,float V){
        const V3 D=Axis(FMath::Min(T+.002f,1.f))-Axis(FMath::Max(0.f,T-.002f));
        const V3 Side=V3(-D.Y,D.X,0).GetSafeNormal();
        float A=2*V-1;
        float Tilt=Roll*Wave(UE_PI*T)*Wave(UE_TWO_PI*T+.3f);
        return Axis(T)+Side*(A*Width*.5f*FMath::Cos(Tilt))+Up*(.62f*(1-A*A)+A*Width*.5f*Wave(Tilt));
    };
    N.Patch(84,6,Tint,Band,Up,1.55f);
    for(float V:{.12f,.88f})
        N.Cord(84,.42f,Tint==Lace?Thread:Rose,[&](float T){return Band(T,V)+Up*.24f;},4,5);
}

inline void Ring(Needle& N,V3 C,float R){
    N.Cord(36,1.42f,Gold,[&](float T){
        return C+V3(R*FMath::Cos(UE_TWO_PI*T),R*Wave(UE_TWO_PI*T),.54f*Wave(UE_TWO_PI*T));
    },5,10);
}
inline void Bow(Needle& N,V3 P){
    for(float S:{-1.f,1.f}){
        // Full return of each loop around a pinched central knot.
        auto Loop=[&](float U,float V){
            const float A=U*UE_TWO_PI,W=2*V-1;
            return P+V3(S*(1.5f+(9.8f+W*1.5f)*(1-FMath::Cos(A))),
                 -(2.1f+S)*(1-FMath::Cos(A))+W*(2.6f+4.8f*Wave(UE_PI*U)),
                 5.1f*Wave(A)+2.5f*Wave(UE_PI*U)+1.45f*W*Wave(A)+1.f-W*W);
        };
        N.Patch(40,8,Lace,Loop,Up,1.15f);
        N.Cord(42,.46f,Wine,[&](float T){return Loop(T,.97f);});
        N.Patch(14,5,Lace,[&](float T,float V){
            return P+V3(S*(1+10*T+3*Wave(4*T+S)*T+8*(V-.5f)),
                T*(18+S*3-3*Wave(UE_PI*V)),1.4f*Wave(V*UE_PI)+3*Wave(T*6)-1.5f);
        },Up,1.3f);
    }
    N.Stud(P+Up*2,Up,4.7f,4.8f,Gold);
    N.Stud(P+Up*6.1f,Up,3.2f,2.6f,0xffe4d7,0);
}

// A continuous embroidered border with a pierced scalloped edge. The
// cut-outs between the loops are real openings. No alpha cards or decals.
template<class Map>
void Border(Needle& N,int Count,Map At){
    auto Edge=[&](float T){return .68f+.32f*Wave(T*UE_PI*Count)*Wave(T*UE_PI*Count);};
    auto Trim=[&](float T,float V){return At(T,V*Edge(T)) + Up*(.75f+.41f*Wave(UE_PI*V));};
    N.Patch(Count*14,7,Lace,Trim,Up,1.05f);
    N.Cord(Count*14,.94f,Velvet,[&](float T){return Trim(T,1);});
    N.Cord(Count*14,.66f,Thread,[&](float T){return Trim(T,0);});
    for(int I=0;I<Count;I++){
        auto Motif=[&](float X,float Y){return At((I+X)/Count,Y)+Up*1.75f;};
        N.Cord(16,.88f,Lace,[&](float T){return Motif(T,-.32f*Wave(UE_PI*T))-Up*.98f;},4,6);
        for(int J=0;J<3;J++){
            // A fan of three petals and a small satin seed.
            N.Cord(16,.58f,J==1?Rose:0xad536b,[&](float T){
                float A=UE_TWO_PI*T;
                float L=.5f-.5f*FMath::Cos(A);
                return Motif(.5f+.304f*(J-1)*L+.091f*Wave(A),
                        .11f+(J==1?.73f:.48f)*L-.12f*(J-1)*Wave(A));
            },4,5);
        }
        N.Cord(10,.6f,Rose,[&](float T){
            return Motif(.5f+.069f*FMath::Cos(T*UE_TWO_PI),.10f+.064f*Wave(T*UE_TWO_PI));
        },4,5);
    }
}

inline void Balconette(Needle& N){
    // Bridge and small joining bow. The wings return underneath the cups.
    N.Patch(28,10,Wine,[](float U,float V){
        float S=2*U-1;
        return V3(S*(15+12*V),40+32*V+8*S*S,7+3*Wave(UE_PI*V)+2*S*S);
    },Up,2.4f);
    for(float S:{-1.f,1.f}){
        auto Mirror=[&](V3 P){
            return V3(P.X*S,P.Y+S*(.047f*P.X+3*Wave(P.X*.041f)),P.Z);
        };
        // Each wing flares at the outer wire, with a relaxed turn under the
        // cup. The shoulder strap returns to the outside of this panel.
        auto Wing=[&](float T,float V){
            V3 P=Rail({{135,23,6},{151,24,4},{156,48,3},{146,77,4},
                       {118,76,2.9f},{84,61,2.4f},{52,55,2.6f}},T);
            P.X+=(V-.5f)*14*Wave(UE_PI*T);
            P.Y+=(V-.5f)*(48-25*T);
            P.Z+=2.2f*Wave(UE_PI*V)+3*Wave(T*9+V)*Wave(UE_PI*T)+8*Bell((T-.4f)/.10f);
            return Mirror(P);
        };
        N.Patch(70,12,Velvet,Wing,Up,1.7f);
        for(float E:{0.f,1.f})N.Cord(80,1.5f,Lace,[&](float T){return Wing(T,E);});
        auto Rim=[&](float T){
            return Rail({{6,48,10},{21,25,16},{49,10,21},{78,-7,18},{111,-38,10},{132,-16,8},{143,14,8}},T);
        };
        auto Wire=[&](float T){
            return Rail({{6,48,10},{15,80,7},{42,103,5},{78,107,4.8f},{114,92,6},{137,61,7},{143,14,8}},T);
        };
        auto Cup=[&](float T,float V){
            V3 P=Rim(T)*(1-V)+Wire(T)*V;
            float Dome=Wave(UE_PI*T)*Wave(UE_PI*V);
            const float Sink=Bell((T-.33f)/.14f)*Bell((V-.36f)/.19f);
            P.Z+=(S<0?42.f:35.f)*Dome+2.3f*Wave(10*T+V*4)*Dome
                -(S>0?12:4)*Sink+Wave(33*T+V*4+S)*4.3f*Bell((V-.81f)/.17f)*Wave(UE_PI*T);
            return Mirror(P);
        };
        N.Patch(84,44,Silk,Cup,Up,2.5f);
        // Scalloped black neckline, satin piping, curved dart and underwire.
        Border(N,9,[&](float T,float V){
            float U=.031f+.94f*T;
            V3 P=Cup(U,FMath::Max(V,0.f)*.243f);
            if(V<0)P.Y+=17*V;
            return P;
        });
        N.Cord(108,3.45f,Lace,[&](float T){return Cup(T,1);});
        N.Cord(108,1.23f,Wine,[&](float T){return Cup(T,.958f)+Up*.61f;});
        N.Stitch(62,.48f,Rose,[&](float T){return Cup(T,.938f)+Up*.63f;});
        auto Dart=[&](float V){return Cup(.51f-.17f*Wave(V*2.87f),V);};
        N.Cord(56,.96f,Wine,[&](float T){return Dart(.23f+.75f*T)+Up*.38f;});
        N.Stitch(32,.38f,Rose,[&](float T){return Dart(.24f+.72f*T)+V3(S*2,0,.9f);});

        const float Reach=S>0?0.f:27.f;
        auto Strap=[&](float T){
            return Mirror(Rail({{111,-35,10},{106,-65,4},{84-Reach,-106+Reach,3.5f},{90-Reach,-132+Reach,4},
                {121-Reach,-137+Reach,4.3f},{145,-122+Reach,9},{147,-91+Reach*.49f,3.5f},
                {142,-58,5},{150,-24,3.7f},{144,23,4}},T));
        };
        Elastic(N,Strap,11,Lace,.73f);
        Ring(N,Strap(.061f),6.7f);
        V3 C=Strap(.71f)+Up*1.9f;
        V3 D=(Strap(.713f)-Strap(.707f)).GetSafeNormal(),X=(D^Up).GetSafeNormal();
        for(float A:{-1.f,1.f}){
            N.Cord(5,1.24f,Gold,[&](float T){return C+X*(A*7)+D*(13*T-6.5f);},5);
            N.Cord(5,1.24f,Gold,[&](float T){return C+D*(A*6.5f)+X*(14*T-7);},5);
        }
        N.Cord(5,.95f,Gold,[&](float T){return C+X*(14*T-7);},5);
    }
    Bow(N,{0,48,14});
}

inline void Bikini(Needle& N){
    auto Panel=[](float U,float V,bool Back){
        float S=2*U-1, A=FMath::Abs(S);
        float W=23.f+(Back?92.f:74.f)*FMath::Pow(1-V,1.8f)+7*Wave(UE_PI*V);
        float Y=-64+175*V-(Back?43.f:26.f)*(1-V)*(1-V)+
            (Back?0.f:21.f)*(1-V)*(1-A*A)+4*Wave(S*4+V*9)*(.3f+.7f*A);
        float X=S*W+Wave(V*5)*6+V*13+4*Wave(11*V+S)*A*S;
        if(Back)X-=8*(1-V);
        float Z=Back?3.5f:7.8f;
        float Fold=Wave(10*S+8*V)+.56f*Wave(17*S-7*V+.6f*Wave(9*V));
        Z+=Back?1.4f*Fold:2.6f*Fold+3.5f*Bell((V-.27f)/.15f)
          +6.5f*Bell((V-.63f+S*.086f)/.047f)+3.4f*Bell((V-.89f-.04f*S)/.06f);
        return V3(X,Y,Z);
    };
    auto Top=[&](float U,float V){return Panel(U,V,false);};
    auto Back=[&](float U,float V){return Panel(U,V,true);};
    N.Patch(66,62,Wine,Back,Up,1.75f);
    N.Cord(96,3,Lace,[&](float T){return Back(T,0);});
    N.Patch(76,80,Silk,Top,Up,1.85f);
    N.Patch(76,6,Wine,[&](float T,float V){
        return Top(T,1)*(1-V)+Back(T,1)*V+V3(0,3*Wave(UE_PI*V),0);
    },V3(0,1,0));
    for(float E:{0.f,1.f}){
        float S=2*E-1;
        N.Cord(80,2.55f,Lace,[&](float T){return Top(E,T);});
        N.Cord(80,1.8f,Velvet,[&](float T){return Back(E,T);});
        N.Stitch(57,.46f,Rose,[&](float T){return Top(E-S*.047f,T)+Up*.6f;});
        // Turn the binding under the folded gusset. Carry the cord around
        // both cut edges so neither end terminates in an open tube.
        N.Cord(12,2.36f,Lace,[&](float V){
            return Top(E,1)*(1-V)+Back(E,1)*V+V3(0,3*Wave(UE_PI*V),0);
        });
        auto Hinge=V3(S*(151+7*S),-84+S*11,4);
        auto Hip=[&](float T){
            return Rail({Top(E,0),{S*122,-84+S*4,5},Hinge,{S*(163+6*S),-104+S*9,5.3f},
                   {S*143,-122+S*7,3.2f},Back(E,0)},T);
        };
        Elastic(N,Hip,12,Lace,.45f);
        auto Second=[&](float T){
            return Rail({Top(E,.157f),{S*103,-54,3},{S*136,-61+S*6,5.2f},Hinge},T);
        };
        Elastic(N,Second,7.7f,Wine,.53f);
        Ring(N,Hinge+Up*2,7.2f);
        Ring(N,Top(E,.015f)+Up*1.5f,5.8f);
        Border(N,8,[&](float T,float V){
            return Top(E-S*.155f*V,.15f+.76f*T);
        });
    }
    Border(N,10,[&](float T,float V){
        return Top(T,.163f*V);
    });
    N.Cord(72,1.7f,Lace,[&](float T){return Top(T,0);});
    N.Stitch(22,.45f,Rose,[&](float T){return Top(T,.86f)+Up*.55f;});
    Bow(N,Top(.5f,.028f)+Up*5.7f);
}

inline void Sew(Needle& N,const Item& Pad){
    const bool IsBra=Pad.Group==Bra;
    if(IsBra)Balconette(N);else Bikini(N);
    const float A=IsBra?.082f:-.17f;
    const V3 Across=IsBra?V3(-Wave(A),FMath::Cos(A),0):V3(-FMath::Cos(A),-Wave(A),0);
    const V3 Down=Up^Across;
    auto Place=[&](Corner& C){
        auto Rotate=[&](V3 V){return Across*V.X+Down*V.Y+Up*V.Z;};
        // Keep the same seam points coincident at the pad. The soft floor
        // compresses the lowest gathers instead of trimming them flat.
        const float H=C.P.Z-.12f;
        C.P.Z=.12f+.5f*(H+FMath::Sqrt(H*H+.24f));
        // Leave clearance for the rake of the spindles at the rear of
        // the seat. Shift the whole pattern so the edging follows the cups.
        if(IsBra)C.P.X+=12.f;
        C.P=V3(Pad.Center)+Rotate(C.P);
        C.N=Rotate(C.N);
    };
    for(auto& Tri:N.Faces){Place(Tri.A);Place(Tri.B);Place(Tri.C);}
}
} // Underthings
