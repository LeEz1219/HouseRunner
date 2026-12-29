// Lay the two throws over the back rest and down onto the seat. Segments
// share a parameter domain so they can tear away without pre-existing seams.
template<class Emit>
void Tailor(const Item& Info,Emit& Draw){
    const int G=Info.Group;
    const bool Blue=G==64||G==68;
    const bool Cream=G==63;
    const int Part=Info.Index-(Cream?1073:G==64?1085:G==68?1130:4153);
    const int Columns=Cream?4:G==64?6:2, Rows=G==64||G==902?2:3;
    const int Col=Cream?(Part%4==0?0:Part%4==1?1:Part%4==2?3:2):
                    G==64?(Part/4)*2+(1-Part%2):G==68?Part%2:Part/2;
    const int Row=Cream?2-Part/4:G==64?1-(Part/2)%2:G==68?2-Part/2:1-Part%2;
    auto Wave=[](float X){return FMath::Sin(X);};
    auto Bell=[](float X){return FMath::Exp(-X*X);};
    auto Cloth=[&](float U,float V){
        // Rounded shoulders under the top edge, compression folds in the
        // pooling fabric, then a falling selvage over the front of the seat.
        // All four surfaces use a common support and warp field. This keeps
        // the underfolds just beneath the top cloth as the fall changes slope.
        float Sag=Wave(V*6.2f+.74f)+.42f*Wave(13*V);
        float X,Y;
        if(Cream){
            X=-1247+424*U-23*Wave(5*U+V)+10*Sag;
            Y=356+593*V+19*Wave(7*U+V*1.6f);
        }else if(G==64){
            X=-1117+521*U+17*Sag+10*Wave(14*V+5*U);
            Y=396+398*V+15*Wave(8*U+4*V)+8*U*Wave(18*V+3*U);
        }else if(G==68){
            X=-971+426*U+13*Sag;
            Y=373+451*V+14*Wave(11*U+3*V);
        }else{
            X=-1013+518*U+14*Sag;
            Y=345+492*V+12*Wave(9*U+4*V);
        }
        float S=(X+1100)/520.f,T=(Y-396)/398.f;
        float W=T+.039f*Wave(5*S+3*T)+.037f*S*Wave(5.7f*T+.52f);
        float Ridge=.095f+.062f*Wave(6*T+.37f);
        float L=S-Ridge;
        float Drape=FMath::SmoothStep(-.09f,.62f,L);
        float Pleat=Wave(22*W+1.6f*S)+.33f*Wave(41*W-3.4f*S)+.125f*Wave(74*W+S);
        float Spread=Bell((L-.32f)/.224f);
        float Z=652-185*Drape+25*Bell(L/.144f)
            +14*Wave(6.25f*T+.3f)*(1-Drape)
            +(7+13*Spread)*Pleat+4*Wave(31*S+11*T)
            +15*Bell((L-.51f)/.098f)+6*Wave(12*S-9*W)
            -62*FMath::SmoothStep(1.01f,1.157f,S);
        // Staggered hems, curled selvedge, and compressed tucks on the seat.
        float Layer=G==64?31.f:G==68?16.f:Cream?13.f:0.f;
        if(G==64)Layer+=4.5f*Bell((U-.979f)/.032f)+1.8f*Wave(21*T+5*S);
        if(Cream)Layer-=27*FMath::SmoothStep(.80f,1.f,V);
        return V3(X,Y,Z+Layer);
    };
    const float Length=G==64?.558f:.51f,Width=Cream?.63f:.47f;
    const FLinearColor Base=Dye(Cream?0xeee8dd:Blue?(G==64?0x244b94:0x162f66):0xe1dad1);
    const FLinearColor Binding=Dye(Blue?0x94b1ca:0x384659);
    struct Thread { Corner A,B; };
    auto Make=[&](float U,float V){
        const float H=.0004f;
        V3 P=Cloth(U,V);
        V3 A=Cloth(U+H,V)-Cloth(U-H,V),B=Cloth(U,V+H)-Cloth(U,V-H);
        V3 N=(A^B).GetSafeNormal(1.e-11f,V3(0,0,1));
        float D=FMath::Min(FMath::Min(U,1-U)*Length,FMath::Min(V,1-V)*Width)*1000.f;
        float Seam=Bell((D-9.f)*.42f)+.82f*Bell((D-17.f)*.47f);
        float Rolled=2.f*Bell(D*.146f);
        FLinearColor Yarn=FMath::Lerp(Base,Binding,Seam*(Blue?.55f:.83f));
        Yarn*=1.f+.04f*Wave(124*V+2*Wave(72*U));
        FVector2f UVs(U*Length,V*Width);
        return Thread{Corner{P+N*(2.3f+Rolled),N,Yarn,UVs,{1,1}},
                      Corner{P-N*(2.3f+Rolled),-N,Yarn*.83f,UVs,{.9f,1}}};
    };
    auto Quad=[&](Corner P,Corner Q,Corner R,Corner S){
        Draw(4,P,Q,R);Draw(4,P,R,S);
    };
    auto Hem=[&](Thread A,Thread B){
        V3 Normal=((B.A.P-A.A.P)^(A.B.P-A.A.P)).GetSafeNormal();
        A.A.N=A.B.N=B.A.N=B.B.N=Normal;
        FVector2f Dir=(A.A.Atlas-B.A.Atlas).GetSafeNormal();
        FVector2f Shift(-Dir.Y*.006f,Dir.X*.006f);
        A.B.Atlas+=Shift;B.B.Atlas+=Shift;
        Quad(A.A,B.A,B.B,A.B);
    };
    const int NX=144/Columns,NY=156/Rows;
    for(int Y=0;Y<NY;Y++)for(int X=0;X<NX;X++){
        const int I=Col*NX+X,J=Row*NY+Y;
        Thread A=Make(I/144.f,J/156.f),B=Make((I+1)/144.f,J/156.f),
            C=Make((I+1)/144.f,(J+1)/156.f),D=Make(I/144.f,(J+1)/156.f);
        Quad(A.A,B.A,C.A,D.A);Quad(A.B,D.B,C.B,B.B);
        if(I==0)Hem(A,D);if(I==143)Hem(C,B);
        if(J==0)Hem(B,A);if(J==155)Hem(D,C);
    }
}
