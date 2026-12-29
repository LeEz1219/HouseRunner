// A folded shirt and two layers beneath it. The trimmed front, folds, collar,
// button band and cuffs share a material-space pattern before being draped.
inline void SofaKnit(Needle& N, int G)
{
    if (G != 64 && G != 68 && G != 902)
        return;
    const V3 Up(0.f, 0.f, 1.f);
    constexpr float Pi = 3.14159265359f;
    constexpr int Royal = 0x224490, Denim = 0x193675, ShadowBlue = 0x101f45;
    constexpr int Pearl = 0xeee8d6, Twill = 0x4465a4, Ink = 0x142858;

    // Use the same broad folds as the cream support in Throw.inl. Ease out
    // the relief away from the support, where the lower layer meets the seat.
    auto Bed = [&](float X, float Y)
    {
        float S = (X + 1100.f) / 520.f, T = (Y - 396.f) / 398.f;
        float W = T + .039f * Wave(5*S + 3*T) + .037f * S * Wave(5.7f*T + .52f);
        float L = S - .095f - .062f * Wave(6*T + .37f);
        float Drape = Ease(-.09f, .62f, L);
        float Pleat = Wave(22*W + 1.6f*S) + .33f*Wave(41*W - 3.4f*S) + .125f*Wave(74*W + S);
        float Z = 665.f - 185.f*Drape + 25.f*Bell(L/.144f)
                + 14.f*Wave(6.25f*T + .3f)*(1.f-Drape)
                + (7.f + 13.f*Bell((L-.32f)/.224f))*Pleat + 4.f*Wave(31*S + 11*T)
                + 15.f*Bell((L-.51f)/.098f) + 6.f*Wave(12*S - 9*W);
        float Rest = 457.f + 3.5f*Wave(T*13.f + S*4.f);
        float D = Z - Rest;
        float Z0 = .5f*(Z + Rest + FMath::Sqrt(D*D + 40.f));
        float Base = Z0 + Ease(-780.f,-531.f,X)*(Rest + Pleat*6.f - Z0);
        float Seat = 459.f;
        return .5f*(Base + Seat + FMath::Sqrt((Base-Seat)*(Base-Seat)+15.f));
    };
    // Limit each layer in height above the shared support. A fixed offset
    // along the surface normal alone is unreliable on steep pleats. The soft
    // limits keep the small rolled edges rounded on the underside too.
    auto Settle = [&]()
    {
        auto Place = [&](Corner& C)
        {
            V3& P=C.P;
            const float Base=Bed(P.X,P.Y);
            const float Low=G==902 ? 8.7f : G==68 ? 23.f : 9.f+28.f*Ease(-1108.f,-1072.f,P.X);
            const float High=G==902 ? 17.7f : 32.f;
            const float D=P.Z-Base-Low;
            float Rise=Low+.5f*(D+FMath::Sqrt(D*D+6.25f));
            if(G!=64)
            {
                const float Excess=Rise-High;
                Rise-=.5f*(Excess+FMath::Sqrt(Excess*Excess+3.f));
            }
            P.Z=Base+Rise;
        };
        for(auto& Tri:N.Faces)
        {
            Place(Tri.A);
            Place(Tri.B);
            Place(Tri.C);
        }
    };
    if (G != 64)
    {
        // Offset the corners and rolled edges so each underlying colour
        // remains legible at the seat. Leave the cable run along +Y clear.
        const bool White = G == 902;
        auto Layer = [&](float U, float V)
        {
            float Phase = White ? 1.75f : 0.f;
            float X = (White ? -1014.f : -1052.f) + (White ? 476.f : 482.f)*U
                    + 13.f*Wave(7*V + 2*U + Phase) + 5.f*Wave(20*V + U)
                    - 12.f*V*U + 10.f*U*Bell((V-.72f)/.105f);
            float Y = (White ? 331.f : 349.f) + (White ? 356.f : 347.f)*V
                    + 14.f*Wave(6*U + 2*V + Phase) + 7.f*Wave(14*U + V)
                    + (White ? 53.f : 34.f)*(1-V)*(1-Ease(.0f,.51f,U))
                    - 12.f*V*Ease(.56f,.94f,U) + 8.f*Wave(23*U+Phase)*Bell((V-.08f)/.23f);
            float Z = Bed(X,Y) + (White ? 14.f : 28.5f)
                    + 1.4f*Wave(19*V + U*8.f) + 2.8f*Bell((U-.982f)/.021f)
                    + 2.5f*Bell((V-.031f)/.036f) - 4.f*Ease(.956f,1.f,U)
                    + 5.7f*Bell((U+.047f*Wave(5*V)-.911f)/.031f)
                    + 3.6f*Wave(U*21.f+Phase)*Bell((V-.061f)/.14f);
            return V3(X,Y,Z);
        };
        N.Patch(98,88,White ? 0xe5dfd4 : 0x182e63,Layer,Up);
        N.Patch(98,88,White ? 0xbcb7ac : 0x0f2044,
                [&](float U,float V){return Layer(U,V)-Up*6.f;},-Up);
        // Turn the two side edges and the back into the supporting folds.
        for (int Edge=0; Edge<4; ++Edge)
        {
            V3 Out = Edge<2 ? V3(0.f,Edge ? 1.f : -1.f,0.f)
                            : V3(Edge==3 ? 1.f : -1.f,0.f,0.f);
            N.Patch(Edge<2 ? 98 : 88,6,White ? 0xd0cabe : 0x132955,[&](float T,float V)
            {
                V3 P = Edge<2 ? Layer(T,float(Edge)) : Layer(float(Edge-2),T);
                return P + Out*(2.7f*Wave(Pi*V)) - Up*(6.f*V);
            },Out);
        }
        auto Lip = [&](float T){return Layer(.986f,T) + Up*.35f;};
        N.Cord(94,1.6f,White ? 0xbab6ac : 0x0e214d,Lip);
        N.Stitch(64,.42f,White ? 0xb3aea1 : 0x727f99,
                 [&](float T){return Layer(.968f,T) + Up*.87f;});
        N.Cord(98,1.2f,White ? 0xeee9dc : 0x344679,
               [&](float T){return Layer(T,.016f) + Up*.64f;});
        Settle();
        return;
    }

    // A follows the length down the front. B measures distance from the
    // placket, positive toward the black bag. Units are source millimetres.
    auto Yoke = [&](float A)
    {
        return 531.f + 12.f*Wave(.013f*A+.38f) + 7.f*Wave(.029f*A+.5f)
             + 6.f*Wave(.007f*A);
    };
    auto Front = [&](float A, float B)
    {
        float X = -1103.f + A, Y = Yoke(A) + B;
        float Z = Bed(X,Y);
        // Hold a little volume over the shoulders, tapering to the flat
        // hem. The band has less stretch than the fabric either side.
        float Loft = Bell((A-109.f)/136.f);
        float Ridge = 7.5f*Wave(.046f*B + .012f*A + .65f*Wave(.025f*A))
                    + 4.f*Wave(.105f*B - .024f*A);
        float Tuck = A + 24.f*Wave(.014f*B+.45f) - 13.f*Wave(.035f*B);
        float Fold = 16.f*Bell((Tuck-326.f)/17.f) + 13.f*Bell((Tuck-387.f)/18.f)
                   + 7.f*Bell((Tuck-272.f)/15.f)
                   + 14.f*Bell((A-.48f*B-192.f)/16.f)*Bell((B-67.f)/54.f);
        float H = 48.f + 13.f*Loft + 2.f*Wave(.063f*A + .011f*B)
                + Ridge*(.23f + .62f*Ease(4.f,88.f,FMath::Abs(B))) + Fold;
        float Structure = (1.f - Ease(98.f,340.f,A))*(1.f - Ease(21.f,106.f,FMath::Abs(B)));
        float Support = 685.f - 179.f*Ease(61.f,335.f,A) + 3.5f*Wave(.045f*A);
        float Delta = Support - Z;
        float Lift = .5f*(Delta+FMath::Sqrt(Delta*Delta+16.f));
        Z += Lift*Structure;
        H -= 6.f*Ease(425.f,454.f,A);
        return V3(X,Y,Z+H);
    };
    auto Cut = [&](float B)
    {
        float D = B/60.f;
        return 94.f*FMath::Pow(FMath::Max(0.f,1.f-D*D),.68f)
             + 23.f*Ease(65.f,138.f,FMath::Abs(B));
    };
    auto Bottom = [&](float B){return 452.f+6.f*Wave(.038f*B+.8f)+5.f*Wave(.016f*B);};
    auto Panel = [&](float U,float V)
    {
        float B = 128.f*(V*2.f-1.f);
        float A = Cut(B) + U*(Bottom(B)-Cut(B));
        float Lateral = B*(1.f-.094f*Bell((U-.406f)/.196f)+.051f*Wave(U*9.f));
        return Front(A,Lateral) + Up*(2.1f*Bell((U-.978f)/.021f));
    };
    N.Patch(130,100,Royal,Panel,Up,5.3f);
    // The front and back meet under rolled side seams. Close the open
    // shoulders over the cushion without bridging the neck opening.
    for (float Sign : {-1.f,1.f})
    {
        float Side = Sign>0.f ? 1.f : 0.f;
        N.Patch(104,9,Denim,[&](float T,float V)
        {
            V3 P = Panel(T,Side);
            float Z = Bed(P.X,P.Y) + 16.f*Ease(-1050.f,-1020.f,P.X);
            P.Z += (Z-P.Z)*V;
            P.Y += Sign*(6.f*Wave(Pi*V)-6.f*V*V);
            return P;
        },V3(0.f,Sign,0.f));
        N.Patch(32,9,Denim,[&](float T,float V)
        {
            V3 P = Panel(0.f,.5f+Sign*(.227f+.273f*T));
            P.Z += (Bed(P.X,P.Y)+1.5f-P.Z)*V;
            P.X -= 6.f*Wave(Pi*V);
            return P;
        },V3(-1.f,0.f,0.f));
    }
    N.Patch(100,8,Denim,[&](float T,float V)
    {
        V3 P = Panel(1.f,T);
        P.Z += (Bed(P.X,P.Y)+19.f-P.Z)*V;
        P.X += 1.8f*Wave(Pi*V)-6.f*V*V;
        return P;
    },V3(1.f,0.f,0.f));
    N.Cord(112,1.55f,Denim,[&](float T){return Panel(.992f,T);});
    N.Stitch(63,.47f,Twill,[&](float T){return Panel(.971f,T)+Up*.74f;});
    N.Stitch(63,.41f,Denim,[&](float T){return Panel(.962f,T)+Up*.68f;});

    // Shadowed back yoke beneath the neck opening.
    N.Patch(26,36,ShadowBlue,[&](float U,float V)
    {
        float B = (V-.5f)*134.f;
        float A = -14.f+U*119.f;
        return Front(A,B) - Up*(10.f+9.f*Wave(Pi*U)*Wave(Pi*V));
    },Up,3.6f);
    // Full button band. Keep the buttonholes and topstitching aligned
    // with the curved cloth even around the deeper compression folds.
    auto Band = [&](float U,float V)
    {
        float A = 90.f + U*(Bottom(0.f)-92.f);
        float B = (V-.5f)*29.f;
        return Front(A,B)+Up*(3.3f+1.6f*Wave(Pi*V)+1.8f*Bell((U-.976f)/.022f));
    };
    N.Patch(130,8,0x294d9e,Band,Up,3.6f);
    N.Cord(116,1.3f,Ink,[&](float T){return Band(T,.005f);});
    for (float V : {.091f,.91f})
        N.Stitch(76,.49f,0x8195bd,[&](float T){return Band(T,V)+Up*.56f;});
    for (int I=0; I<7; ++I)
    {
        float U = .061f + I*.145f;
        V3 P = Band(U,.5f);
        V3 Along = (Band(U+.005f,.5f)-Band(U-.005f,.5f)).GetSafeNormal();
        V3 Side = (Band(U,.6f)-Band(U,.4f)).GetSafeNormal();
        V3 Face = (Along^Side).GetSafeNormal();
        N.Cord(5,1.24f,ShadowBlue,[&](float T){return P+Along*((T-.5f)*19.f)+Face*.6f;},4,6);
        N.Stud(P+Face*1.62f,Face,7.3f,2.9f,Pearl,0);
        for (float J : {-1.f,1.f})
            N.Stud(P + Face*4.43f + Along*(J*2.1f),Face,.91f,.36f,Ink,0);
    }

    for (float Sign : {-1.f,1.f})
    {
        // The stand curves behind the neck. Each pointed leaf folds down
        // and outward from its raised top edge.
        auto Neck = [&](float T,float V)
        {
            float Angle = .124f + T*(Pi-.124f);
            float S = Wave(Angle), C = FMath::Cos(Angle);
            float A = (C>=0.f ? 94.f*FMath::Pow(C,1.36f) : C*12.f);
            V3 P = Front(A,Sign*60.f*S) - Up*9.f;
            float Height = 16.f+27.f*Ease(0.f,.53f,T);
            return P + V3(-9.f,Sign*(3.f*S+4.f*(1.f-T)),Height)*V;
        };
        N.Patch(56,7,0x18336f,Neck,V3(1.f,-Sign,.3f),3.6f);
        N.Cord(58,1.8f,0xc4c7c8,[&](float T){return Neck(T,1.f);});
        auto Collar = [&](float T,float V)
        {
            V3 Top = Neck(T,1.f);
            float F = Ease(0.f,.55f,T);
            float A = 135.f-105.f*F-41.f*Ease(.55f,1.f,T);
            float B = 52.f+35.f*Wave(Pi*T)-52.f*Ease(.65f,1.f,T);
            V3 Point = Front(A,Sign*B)+Up*(13.f+10.f*F);
            return Top*(1.f-V)+Point*V+Up*((10.f+5.f*F)*Wave(Pi*V));
        };
        N.Patch(46,16,0x2e55a4,Collar,Up,3.1f);
        N.Cord(62,1.75f,0xd6d3c5,[&](float T){return Collar(T,.983f)+Up*1.11f;});
        N.Cord(18,1.55f,0xd6d3c5,[&](float T){return Collar(.003f,T)+Up*1.09f;});
        N.Stitch(30,.39f,0x94abd3,[&](float T){return Collar(T,.915f)+Up*.6f;});
        // Tuck the sleeves inwards at different lengths, gathering the
        // fabric into a softly rounded roll before each folded cuff.
        auto Sleeve = [&](float U,float V)
        {
            float Across = 2.f*V-1.f;
            float Fold = Ease(.38f,.98f,U);
            float A = 25.f + (Sign<0.f ? 340.f : 263.f)*U
                    + Across*((Sign<0.f ? 9.f : 27.f)*Fold + 13.f*(1.f-Ease(.0f,.26f,U)));
            float Width = 40.f + 11.f*Wave(Pi*U) - 5.f*Fold;
            float B = 102.f + 32.f*Wave(Pi*U) - (Sign<0.f ? 15.f : 50.f)*Fold + Width*Across
                    + 6.f*Wave(U*16.f+Sign)*Wave(Pi*U);
            float Round = FMath::Sqrt(FMath::Max(0.f,1.f-Across*Across));
            float Roll = U + .04f*Across + .021f*Wave(5.f*Across+8.f*U);
            float Cuff = Ease(.76f,.84f,U);
            float Draping = (10.f*Wave(23.f*Roll+Sign)+6.f*Wave(38.f*Roll+.7f))*(1.f-Cuff);
            float Height = 5.8f + (28.f+11.f*Wave(Pi*U)+Draping-10.f*Cuff)*Round
                         + 6.f*Bell((Roll-.753f)/.048f);
            return Front(A,Sign*B)+Up*Height;
        };
        N.Patch(76,28,Royal,Sleeve,Up,5.9f);
        N.Patch(76,24,Denim,[&](float U,float V)
        {
            V3 P=Sleeve(U,V);
            float Z=Bed(P.X,P.Y)+17.f*Ease(-1050.f,-1010.f,P.X);
            P.Z+=(Z-P.Z)*FMath::Min(1.f,.1f+1.1f*Wave(Pi*V));
            return P;
        },-Up);
        N.Patch(30,8,ShadowBlue,[&](float T,float V)
        {
            V3 P=Sleeve(1.f,T);
            P.Z-=(5.8f+15.f*Wave(Pi*T))*V;
            P.X-=4.f*V;
            return P;
        },V3(1.f,0.f,0.f));
        N.Cord(40,1.5f,Denim,[&](float T){return Sleeve(.105f,T)+Up*.46f;});
        N.Stitch(25,.47f,Twill,[&](float T){return Sleeve(.12f,T)+Up*.68f;});
        auto Cuff = [&](float U,float V)
        {
            return Sleeve(.833f+U*.166f,V) + Up*(3.85f+1.2f*Wave(Pi*U));
        };
        N.Patch(14,30,0x1a397d,Cuff,Up,4.f);
        N.Cord(40,1.9f,Pearl,[&](float T){return Cuff(.8f,T)+Up*.4f;});
        N.Cord(40,1.32f,0x91a8c3,[&](float T){return Cuff(.69f,T)+Up*.48f;});
        N.Stitch(22,.48f,Twill,[&](float T){return Cuff(.075f,T)+Up*.7f;});
        V3 Fastener=Cuff(.42f,.37f);
        V3 FastenerNormal=((Cuff(.45f,.37f)-Fastener)^(Cuff(.42f,.40f)-Fastener)).GetSafeNormal()*Sign;
        N.Stud(Fastener+FastenerNormal*1.6f,FastenerNormal,5.8f,2.4f,Pearl,0);
    }
    Settle();
}
