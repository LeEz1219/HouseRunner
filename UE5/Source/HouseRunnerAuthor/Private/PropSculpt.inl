// Source-fitted turned vessels, joinery, bindings, growing media and foliage.
// All dimensions are source millimetres expressed in the apartment's UE units.
namespace PropSculpt
{
static bool Between(int G,int A,int B){return G>=A&&G<=B;}
static const TCHAR* Family(int G){
    if(G==588)return TEXT("open propagation cover");
    if(Between(G,599,604))return TEXT("propagation glass and water");
    if(Between(G,605,617))return TEXT("rolled planter and leaves");
    if(G==307)return TEXT("case-side foliage");
    if(G==747||G==790||G==791)return TEXT("printed gusset bag");
    if(Between(G,785,788))return TEXT("printed curved bottle");
    if(Between(G,956,958))return TEXT("slipcase");
    if(Between(G,1081,1083))return TEXT("stacked soft packet");
    if(Between(G,1086,1088))return TEXT("stacked porcelain");
    if(Between(G,79,251))return TEXT("nursery bell and lid");
    if(Between(G,283,306)||Between(G,308,310)||Between(G,473,536)||Between(G,540,587))
        return TEXT("veined leaves and substrate");
    if(Between(G,324,331))return TEXT("bookbinding");
    if(Between(G,437,438))return TEXT("cup and sleeve");
    if(Between(G,633,642)||Between(G,1017,1024))return TEXT("cabinet joinery");
    if(Between(G,1028,1033)||Between(G,1035,1055)||G==1091)return TEXT("shelf lip");
    if(Between(G,681,688)||(Between(G,690,696)&&G%2==0))return TEXT("stemware");
    if(Between(G,661,666)||Between(G,781,784)||G==789||Between(G,797,818))return TEXT("shouldered bottle");
    if(Between(G,675,680)||Between(G,759,780)||Between(G,794,796)||Between(G,356,359)||Between(G,591,593))
        return TEXT("lidded container");
    if(Between(G,699,739)||Between(G,741,742))return TEXT("folded carton");
    if(G==996)return TEXT("pen holder");
    if(Between(G,824,826)||Between(G,1067,1071))return TEXT("pantry silverware");
    if(Between(G,997,1005))return TEXT("writing instrument");
    if(Between(G,1058,1066))return TEXT("nested bowl");
    if(G==1089)return TEXT("green pantry carton");
    return nullptr;
}
static uint32 Pigment(const Packed& S){return uint32(S.R)<<16|uint32(S.G)<<8|S.B;}
// Repack intact assemblies uniformly, including tags, glass, growing medium
// and generated leaves. The trays stop 60 mm short of each rack shelf edge.
static V3 PackNursery(int G,int K,V3 P){
    if(Between(G,79,132))P.Z-=1.37f*((G-79)%3);
    if(Between(G,133,168))P.Z-=2.37f*((G-133)%3);
    if(Between(G,169,192))P.Z-=2.37f*((G-169)%2);
    if(Between(G,193,222))P.Z-=.97f;
    // The nursery marker uses Finish_00. Keep it inside the pot and
    // clear of the neighboring canopy without moving the glass shell.
    if(G==195&&K==0)P.X-=15.f;
    if(Between(G,473,536))P.Z+=.03f;
    if(Between(G,614,617))P.Y-=43.f; // Clear the rolled edge of floor textile 405.
    if(Between(G,540,587))P.Z-=1.97f;
    if(Between(G,229,244))P.Z-=.22f+2.37f*((G-229)%2);
    if(Between(G,223,225)){
        // Two marker strips in the lower jar group originally projected
        // through the base or the next lid. Fit them along opposite sides.
        if(G==223&&K==0)return V3(-821.4f,-895,973)+.46f*(P-V3(-820,-798,1045));
        if(G==223&&K==3)return V3(-864,-895,973)+.34f*(P-V3(-868.8f,-789.95f,1100));
        return V3(-843,-895,950.03f+(G-223)*47.532f)+.54f*(P-V3(-840,-820,1020+(G-223)*90));
    }
    if(Between(G,226,228))
        return V3(-861,-895,1340.03f+(G-226)*41.916f)+.54f*(P-V3(-860,-820,1350+(G-226)*80));
    if(Between(G,245,247)){
        float X0=G==245?-820.f:G==246?-720.f:-600.f;
        return V3(-812+(G-245)*100,-1602,516.79f)+.56f*(P-V3(X0,-1578,517));
    }
    if(Between(G,248,251)){
        V3 Base(620+(G-248)*70,-1810,725.5f);
        return Base+.976f*(P-Base)-V3(0,0,.47f);
    }
    return P;
}
// Apply the same shelf fit to the skin, print, top flaps and glue seams.
static V3 FitCarton(int G,V3 P){
    if(G==699)P.Z=1790.016f+(P.Z-1790.f)*(289.f/290.f);
    if(G==701){
        // Clear the bag at the back, keeping the tin above on the folded lid.
        P.Y=1130.f+(P.Y-1130.f)*(178.f/280.f);
        P.Z=1790.016f+(P.Z-1790.f)*(139.6f/150.f);
    }
    if(G==704||G==705)P.Z-=(G-703)*9.53f;
    if(Between(G,706,710)){
        P.Z-=9.98f;
        P.Y-=44.f;
    }
    if(G==715)P.Z-=7.53f;
    return P;
}
using Brush=TFunctionRef<void(int,const Corner&,const Corner&,const Corner&)>;
struct Studio {
    int G;
    const Packed* V;
    int Count;
    Brush Draw;
    FBox3f Box;
    V3 O,X{1,0,0},Y{0,1,0},Z{0,0,1};
    Studio(int Group,const Packed* Source,int N,Brush Emit)
        :G(Group),V(Source),Count(N),Draw(Emit),Box(ForceInit) {
        for(int I=0;I<Count;++I)Box+=V[I].P();
        O=Box.GetCenter();O.Z=Box.Min.Z;
    }
    const Packed& Nearest(V3 Q)const{
        int Best=0;
        for(int J=1;J<Count;++J)if((V[J].P()-Q).SizeSquared()<(V[Best].P()-Q).SizeSquared())Best=J;
        return V[Best];
    }
    void Tile(int K,Corner A,Corner B,Corner C,Corner D){
        Draw(K,A,B,C);Draw(K,C,D,A);
    }
    // A full profile may double back on itself to form a hollow vessel. The
    // explicit tangent to the section maintains a different inner wall normal.
    struct Curve {float R,H,Gain=1.f,Flute=0.f;};
    void Turn(int K,FLinearColor Ink,std::initializer_list<Curve> Profile,int Sides=96){
        const int N=int(Profile.size());
        const Curve* Path=Profile.begin();
        auto Node=[&](int J,int I){
            const auto& Q=Path[J];
            const auto& A=Path[FMath::Max(0,J-1)];
            const auto& B=Path[FMath::Min(N-1,J+1)];
            const float Angle=(I%Sides)*UE_TWO_PI/Sides;
            const float Phase=(I%4)*UE_HALF_PI;
            V3 Radial=X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
            V3 Circum=X*(-FMath::Sin(Angle))+Y*FMath::Cos(Angle);
            float R=Q.R+Q.Flute*FMath::Cos(Phase);
            V3 Normal=(Radial+Circum*(Q.Flute*.25f*Sides*FMath::Sin(Phase)/FMath::Max(.1f,R)))*(B.H-A.H)-Z*((B.R-A.R)+(B.Flute-A.Flute)*FMath::Cos(Phase));
            return Corner{O+Radial*R+Z*Q.H,Normal.GetSafeNormal(1.e-10f,Radial),Ink*Q.Gain,FVector2f(.001f*Q.R*I*UE_TWO_PI/Sides,.001f*Q.H),{.95f,.87f},true};
        };
        for(int J=0;J<N-1;++J)for(int I=0;I<Sides;++I)
            Tile(K,Node(J,I),Node(J,I+1),Node(J+1,I+1),Node(J+1,I));
    }
    void Ring(int K,FLinearColor Ink,float R,float H,float W,int Sides=96){
        Turn(K,Ink,{{R-W,H},{R-.7f*W,H-.7f*W},{R,H-W},{R+.7f*W,H-.7f*W},{R+W,H},
            {R+.7f*W,H+.7f*W},{R,H+W},{R-.7f*W,H+.7f*W},{R-W,H}},Sides);
    }
    // Transparent propagation hood, one quarter in each of the four original
    // damage pieces. The lower sealing bead sits on the tray's flange. An
    // open underside leaves room for plants rooted on the lower tray floor.
    void PropagationCover(){
        float SX=O.X>1148?1.f:-1.f,SY=O.Y>1100?1.f:-1.f;
        FLinearColor Ink=Dye(0xa2b5ba);
        const V3 Center(1148,1100,0);
        struct Sample {float R,H,N,W;};
        const Sample Path[]={
            {7,699,0,1},{12.18f,698.32f,.259f,.966f},{17,696.32f,.5f,.866f},
            {21.14f,693.14f,.707f,.707f},{24.32f,689,.866f,.5f},{26.32f,684.18f,.966f,.259f},
            {27,679,1,0},{27,492,1,0},{27.25f,490.55f,.92f,.38f},
            {28.1f,489.34f,.58f,.81f},{29.53f,488.79f,.23f,.97f},
            {31.2f,488.53f,.21f,.978f},{32.36f,488.12f,.68f,.73f},
            {32.9f,487.26f,.97f,.25f},{32.96f,485.74f,1,0},{32.65f,484.91f,.77f,-.64f},
            {31.79f,484.53f,0,-1},{29.85f,484.53f,0,-1},{29.03f,484.83f,-.54f,-.84f},
            {25.86f,487.61f,-.66f,-.75f},{25.28f,488.7f,-.96f,-.29f},
            {25.16f,492,-1,0},{25.16f,679,-1,0},{24.54f,683.7f,-.966f,-.259f},
            {22.73f,688.08f,-.866f,-.5f},{19.84f,691.84f,-.707f,-.707f},
            {16.08f,694.73f,-.5f,-.866f},{11.7f,696.54f,-.259f,-.966f},{7,697.16f,0,-1}
        };
        auto At=[&](int I,int J){
            const auto& Q=Path[J];
            float T=FMath::Clamp(I-1,0,24)*(UE_HALF_PI/24.f);
            V3 D(SX*FMath::Cos(T),SY*FMath::Sin(T),0);
            V3 P=Center+V3(145.5f*SX,155*SY,Q.H)+D*Q.R;
            if(I==0)P.Y=Center.Y;
            if(I==26)P.X=Center.X;
            return Corner{P,(D*Q.N+Z*Q.W).GetSafeNormal(),Ink};
        };
        constexpr int Last=UE_ARRAY_COUNT(Path)-1;
        for(int I=0;I<26;++I){
            for(int J=0;J<Last;++J)Tile(6,At(I,J),At(I+1,J),At(I+1,J+1),At(I,J+1));
            Draw(6,At(I,0),At(I+1,0),Corner{Center+Z*Path[0].H,Z,Ink});
            Draw(6,At(I,Last),At(I+1,Last),Corner{Center+Z*Path[Last].H,-Z,Ink});
        }
    }
    void PropagationGlass(){
        // The old glass and water shared a closed cylinder silhouette. Keep
        // the original fill height, with a meniscus below the returned rim.
        O.Y=-1824;O.Z=735.03f;
        Turn(6,Dye(0xa2b5ba),{{0,1.44f},{25,1.35f},{29,.72f},{30,.16f},{31,0},{33,0},
            {34,.37f},{34.84f,1.52f},{35,3.25f},{35,8},{36.45f,132.7f},
            {36.5f,133.69f},{36.31f,134.37f},{35.68f,134.87f},{35.15f,134.83f},
            {34.6f,134.31f},{34.5f,133.5f},{33,8},{32.45f,6.27f},
            {31.08f,5.51f},{27,5.13f},{0,5.08f}});
        Turn(6,Dye(0xa5b4b4),{{0,5.17f},{27,5.22f},{30.86f,5.58f},{32.33f,6.43f},
            {32.9f,8.2f},{33.4f,52.5f},{33.25f,52.93f},{32.98f,52.84f},
            {32.67f,52.16f},{32.23f,51.97f},{0,51.94f}});
    }
    void Planter(){
        bool Floor=G>=614;
        int K=Floor?5:12;
        FBox3f Body(ForceInit);
        for(int I=0;I<Count;++I)if(V[I].Kind==K)Body+=V[I].P();
        if(!Body.IsValid)throw std::runtime_error("Missing planter body");
        O=Body.GetCenter();O.Z=Floor?.03f:190.53f;
        // 126 mm shelf pitch. Preserve the plants' centres and clear the
        // adjacent rims, which overlapped by 8 mm in each set of three.
        float R=Floor?80.5f:61.5f,B=R-16.f;
        Turn(K,Dye(Floor?0x92979b:0x333338),{{0,3.2f},{B-7,3.1f},{B-5,2.5f},{B-4,1},
            {B-3.3f,0},{B-.9f,0},{B,.47f},{B+.56f,1.7f},{B+.66f,4},
            {B+.51f,5,.75f},{B+.64f,6},{R-5.15f,139},{R-5,141.23f,.82f},
            {R-3,142.13f},{R-2.37f,143},{R-2.32f,145.3f},{R-3,146.2f,.78f},
            {R-3.1f,151.8f},{R-1.23f,152.7f},{R-.32f,153.31f},{R,154.8f},
            {R,157},{R-.6f,158.93f},{R-2.58f,160},{R-4.06f,159.63f},
            {R-5.36f,158.3f},{R-5.84f,155.2f},{R-6.58f,148},{0,148}});
        FLinearColor Earth=Dye(0x41342e);
        // Growing medium stays above the cut ends of the retained stems.
        Turn(11,Earth,{{0,148.04f},{R-6.62f,148.04f},{R-5.94f,154.18f},
            {R-6.35f,155.73f,.85f},{R-15,156.47f},{0,157.4f}});
        V3 Base=O;
        FRandomStream Rng(G*227+112);
        for(int I=0;I<119;++I){
            float A=UE_TWO_PI*I*.618034f,D=FMath::Sqrt((I+1)/119.f);
            O=Base+V3(FMath::Cos(A),FMath::Sin(A),0)*((R-10)*D)+Z*(157.39f-D*1.12f);
            float S=Rng.FRandRange(.79f,2.34f);
            Turn(11,Dye(I%13==0?0xcebd9b:0x674939)*Rng.FRandRange(.56f,1.27f),
                {{S*.78f,-.73f*S},{S,0},{S*.69f,.52f*S},{0,.85f*S}},6);
        }
    }
    void Goblet(){
        const bool Inverted=G>688;
        const int K=G==681?5:6;
        FLinearColor Glass=Dye(G==681?0xc7a55d:0xa2b5ba);
        // The source upright bowls ran 95.94 mm into the hanging row. Fit two
        // 135 mm glasses into the 276.1 mm shelf-to-rail opening instead.
        // Foot thickness at the rail centre differs from its rolled edge.
        if(Inverted){O.Z=1819.64f; Z=-Z;Y=-Y;}
        float B=Inverted?36.f:33.f;
        Turn(K,Glass,{{0,.96f},{14,.86f},{B-4,.35f},{B-2,0},{B-.7f,0},{B,.65f},{B,2.1f},
            {B-.28f,2.82f},{B-1.2f,3.2f},{B-7,3.35f},{19,3.8f},{10,4.82f},{7.3f,5.76f},
            {5.8f,6.92f},{4.57f,8.95f},{3.78f,12.48f},{3.45f,18},{3.22f,37},{3.47f,48},
            {3.94f,53.1f},{4.7f,56.3f},{6,58.4f},{8.7f,60.25f},{13,61.55f},{19.6f,64.15f},
            {25.41f,67.44f},{30.32f,71.13f},{34.5f,76.2f},{37.24f,82.3f},{38.56f,89.6f},
            {38.33f,98.45f},{37.01f,107.6f},{34.9f,117.06f},{32.41f,126.53f},{30.1f,134.2f},
            {29.8f,134.76f},{29.39f,135},{28.76f,134.92f},{28.35f,134.6f},{28.3f,134.16f},
            {30.65f,126.27f},{33.12f,116.65f},{35.21f,107.32f},{36.48f,98.25f},
            {36.58f,89.92f},{35.3f,82.99f},{32.55f,77.15f},{28.63f,72.6f},{24,69.15f},
            {18.64f,66.35f},{12.6f,64.4f},{6.8f,63.2f},{0,62.9f}});
        if(!Inverted){
            Ring(5,Dye(0xbfc4ca),30.53f,132.1f,.38f);
            Ring(5,Dye(0xbfc4ca),31.18f,130.f,.23f);
        }
    }
    void Bowls(){
        bool Wide=G<=1063;
        float H=Wide?50.f:80.f,R=Wide?90.f:66.f,B=Wide?57.f:35.f;
        if(Wide)O.Y=1203;else O.X=4022;
        const auto C=Dye(Pigment(V[0]));
        const int K=V[0].Kind;
        // Nested stoneware and steel sets need a hollow reverse, an actual
        // rolled lip, a stable annular foot and a recess under the heel.
        Turn(K,C,{{0,2.3f},{B-6,2.1f},{B-5,1.7f},{B-4,.48f},{B-3.5f,0},{B-1.1f,0},{B,.74f},
            {B+.32f,2.3f},{B+1.2f,4.58f},{B+4,6.8f},{B+(R-B)*.32f,H*.19f},{B+(R-B)*.63f,H*.4f},
            {R-5.38f,.67f*H},{R-2.6f,H-7},{R-2.22f,H-4.83f},{R-.7f,H-4},{R,H-2.7f},
            {R-.15f,H-1.2f},{R-.93f,H-.38f},{R-2,H},{R-3.53f,H-.23f},{R-(Wide?7.84f:4.4f),H-1.4f},{R-(Wide?8.21f:4.9f),H-5},
            {R-8.5f,.67f*H},{B+(R-B)*.63f-4,H*.4f},{B+(R-B)*.32f-5,H*.19f+1.55f},
            {B-1.8f,7.2f},{B-7,6.1f},{B-12,5.9f},{0,5.9f}});
        Ring(K,C*.53f,R-2.24f,H-5.45f,.32f);
    }
    void Lid(int K,FLinearColor C,float H,float R,float D){
        float B=H-D;
        Turn(K,C,{{0,B+.4f},{R-2,B+.4f},{R-1.5f,B,.54f},{R-.73f,B,.71f},{R-.29f,B+.4f},
            {R-.21f,B+.88f},{R-.21f,B+1.35f,.88f,.21f},{R-.21f,H-1.42f,1.f,.21f},
            {R-.21f,H-1},{R-.44f,H-.32f},{R-1.27f,H},{R-2.53f,H},{R-3.1f,H-.24f},
            {R-3.58f,H-.78f,.86f},{R-4.14f,H-.93f,.89f},{0,H-.93f}},160);
    }
    // Botanical motifs are ink in the wrap itself. Sampling at each corner
    // prevents a flat decal floating in front of a curved bottle or tube.
    void Wrap(int K,FLinearColor C,float Low,float High,float R,float Taper=0){
        float View=O.X>5000?UE_PI:O.X>4100?-UE_HALF_PI:O.X<0?UE_HALF_PI:O.X<3000?UE_PI:0;
        const float H=High-Low;
        const int CountU=160,CountV=44;
        const FLinearColor Foil=C.GetLuminance()>.35f?Dye(0x62432c):Dye(0xf6dc99);
        auto Node=[&](int I,int J){
            float S=2.f*I/CountU-1.f,T=float(J)/CountV;
            float A=View+S*UE_PI, L=R+T*Taper;
            V3 N=X*FMath::Cos(A)+Y*FMath::Sin(A);
            float U=S*UE_PI*L/FMath::Min(H*.57f,R),W=(T-.50f)*1.75f;
            const float Radius=FMath::Sqrt(U*U+W*W);
            float Factor=.72f;
            bool Raised=J==2||J==CountV-2;
            bool Paint=(J==5||J==CountV-5||Raised||FMath::Abs(Radius-.59f)<.025f);
            if(G%3==0){
                // Leaves alternate along a bowed stem.
                float B=U-.15f*FMath::Sin(W*4.6f+.5f);
                if(FMath::Abs(B)<.05f&&FMath::Abs(W)<.47f)Paint=true;
                for(int Row=-2;Row<=2;++Row){
                    float Lateral=B*(Row%2==0?1.f:-1.f);
                    float D=(Lateral-.195f)*5.0f,E=(W-.155f*Row-Lateral*.48f+.05f)*13.f;
                    if(D*D+E*E<1)Paint=true;
                }
            }else if(G%3==1){
                float Angle=FMath::Atan2(W,U);
                Paint|=Radius<.115f||(Radius>.155f&&Radius<.37f+.15f*FMath::Cos(Angle*7.f));
            }else{
                Paint|=(Radius>.135f&&Radius<.47f&&FMath::Abs(FMath::Cos(4.f*FMath::Atan2(W,U)))>.24f);
                Paint|=Radius<.075f;
            }
            if(FMath::Abs(S)>.985f)Factor=.35f;
            FLinearColor Ink=Paint?FMath::Lerp(C,Foil,Factor):FMath::Lerp(C,Foil,.038f);
            if(Radius<.55f&&!Paint)Ink=C*.82f;
            if(J==0||J==CountV)Ink=C*.63f;
            return Corner{O+N*(L+(Raised?.115f:0.f))+Z*(Low+H*T),(N-Z*Taper/H).GetSafeNormal(),Ink,FVector2f(.001f*S*UE_PI*R,.001f*H*T),{.95f,.87f},true};
        };
        for(int J=0;J<CountV;++J)for(int I=0;I<CountU;++I)
            Tile(K,Node(I,J),Node(I+1,J),Node(I+1,J+1),Node(I,J+1));
    }
    void Vessel(bool Bottle){
        float R=Box.GetExtent().X,H=Box.GetSize().Z;
        const auto& Body=Nearest(O+X*R);
        int Top=0;for(int I=1;I<Count;++I)if(V[I].Z>V[Top].Z)Top=I;
        const auto& Cap=V[Top];
        FLinearColor C=Dye(Pigment(Body));
        int K=Body.Kind;
        if(Bottle){
            const auto& Band=Nearest(O+Z*(.205f*H)+X*R);
            // Source arranges some bottles on 78 mm centres but their original
            // diameter was 87.2 mm. Leave a gap for neck and label relief.
            if(Between(G,810,816))R=38.45f;
            if(Between(G,797,800)){O.Y=400.f;O.Z=947.012f;}
            if(G==817){O.X=4221.f;O.Z=944.518f;}
            if(G==818)O.Z=944.518f;
            R-=.5f;
            float L=.68f*H,N=.46f*R;
            Turn(K,C,{{0,3},{R*.45f,2.8f},{R*.66f,.61f},{R*.76f,0},{R*.83f,0},{R*.89f,.8f},{R*.95f,2.4f},
                {R-.4f,5},{R,8},{R,L-3},{R-.61f,L},{R-.055f*R,.72f*H},{R*.85f,.751f*H},
                {R*.6f,.79f*H},{N+.6f,.814f*H},{N,.835f*H},{N,.867f*H},{N+.77f,.878f*H},
                {N+.72f,.891f*H},{N,.895f*H},{N,.925f*H},{0,.925f*H}});
            Wrap(Band.Kind,Dye(Pigment(Band)),.205f*H,.595f*H,R+.36f);
            Lid(Cap.Kind,Dye(Pigment(Cap)),H,.50f*R,H*.10f);
        }else{
            bool Small=Between(G,591,593),Food=Between(G,356,359);
            if(Between(G,675,680))R=29.5f;
            if(Between(G,764,770))R=49.5f;
            if(Between(G,771,780))R=35.f;
            if(Between(G,760,763))R=34.5f;
            // Rear packets, folded towels and appliance sides set the usable
            // widths of the adjacent shelf runs. Keep their footprints clear.
            if(G==759){R=39.5f;O.X=4701.f;O.Y=1156.f;}
            if(G==760){R=30.f;O.X=4275.f;}
            if(G==761){R=21.f;O.Y=1408.f;}
            if(G==762){R=29.f;O.X=4519.f;}
            if(G==763){O.X=4569.f;R=19.f;}
            if(Between(G,767,770)){R=45.f;O.X=4920.f+95.f*(G-767);}
            if(Small){
                O.X=1326.f;O.Z=819.44f;R=15.5f;
            }
            if(Food){
                // A screw-on cap supports each jar from the underside of
                // the glass cabinet top. Clear the canopy below the left jar.
                O.Z=719.f;R=30.f;H=62.f;
                if(G==356)O.X+=6.f; // Clear the top frame's underside bevel.
                Turn(Cap.Kind,Dye(Pigment(Cap)),{{0,61.5f},{22,61.5f},{22,63.1f},
                    {24,63.5f},{24,65.5f},{23.6f,65.98f},{0,65.98f}},64);
            }
            if(Between(G,794,796)){
                // The sill's usable depth runs from X=5821.5 to 5865.
                // Move the innermost jar past the extractor guard at Y=-391.8.
                O.X=5842.f;O.Z=1604.518f;
                if(G==794)O.Y=-421.f;
                R=20.25f;H=92.f;
            }
            float D=Small?12.f:Food?8.f:11.f,B=R-(Small?1.f:Food?1.6f:2.2f);
            Turn(K,C,{{0,1.5f},{B*.67f,1.4f},{B-3,.36f},{B-2.2f,0},{B-.86f,0},{B-.34f,.34f},
                {B,1.34f},{B,2.57f},{B-.34f,3.25f,.77f},{B-.26f,4},{B-.26f,H-D-4.25f},
                {B-.58f,H-D-3.67f,.83f},{B-.58f,H-D-2.6f},{B,H-D-2.26f},{B,H-D+.8f},{0,H-D+.8f}},80);
            if(K!=6)Wrap(K,C,9,H-D-7,B-.05f);
            Lid(Cap.Kind,Dye(Pigment(Cap)),H,R,D);
        }
    }
    void Cup(){
        FLinearColor C=Dye(0xedece5);
        Turn(0,C,{{0,3.2f},{26,3.2f},{27,2.8f},{27.4f,.44f},{28,0},{29.4f,0},{30,.68f},
            {30.2f,1.61f},{30.2f,3.1f},{37.6f,119},{39.07f,119.72f},{39.77f,121.3f},{39.61f,122.73f},
            {38.77f,123.78f},{37.35f,124},{36.07f,123.39f},{35.73f,121.87f},{36.27f,119},
            {29,4.83f},{28.5f,4.43f},{0,4.43f}});
        Wrap(12,Dye(0xb08666),30,80,32.22f,3.13f);
    }
    void Nursery(){
        FBox3f B(ForceInit);
        for(int I=0;I<Count;++I)if(V[I].Kind==6)B+=V[I].P();
        O=B.GetCenter(); O.Z=B.Min.Z;
        float R=B.GetExtent().X-.7f,H=B.GetSize().Z-3.6f;
        Turn(6,Dye(0xa2b5ba),{{0,1.1f},{.73f*R,1},{.78f*R,0},{.805f*R,0},{.838f*R,.94f},
            {.85f*R,3},{R-1.8f,H-7},{R-.61f,H-6.2f},{R,H-5.4f},{R-.2f,H-4.47f},
            {R-1.26f,H-4},{R-1.22f,H-.9f},{R-1.75f,H},{R-2.4f,H},{R-2.9f,H-.65f},
            {R-3.08f,H-6.44f},{.85f*R-1.6f,4.53f},{.8f*R,3},{0,3}},56);
        Turn(6,Dye(0xd5d6d2),{{R-1.26f,H-3.5f},{R,H-3.6f},{R+.64f,H-3.12f},{R+.7f,H-1.94f},
            {R+.48f,H-1.34f},{R+.48f,H+2},{R+.2f,H+3.1f},{R-.6f,H+3.6f},
            {R-2.2f,H+3.6f},{R-3.2f,H+3.3f},{R-4.5f,H+2},
            // Annular seating bead at the radius of the next jar's foot.
            {R*.858f,H+2},{R*.826f,H+3.6f},{R*.766f,H+3.6f},{R*.73f,H+2},{0,H+2}},56);
    }
    // Position in an orthonormal local frame. A rounded box uses a shared
    // boundary on its six patches, including the spherical corner eighths.
    void RoundBox(int K,FLinearColor Tint,V3 P,V3 E,float Radius){
        auto Transform=[&](V3 Q){return Q.X*X+Q.Y*Y+Q.Z*Z;};
        float W=FMath::Min(Radius,E.GetMin()*.94f);
        if(W<=.001f)return;
        V3 Inner=E-V3(W);
        auto Sample=[&](float Extent,int I){
            return I<3?-Extent+W*I*.5f:Extent-W*(5-I)*.5f;
        };
        for(int A=0;A<3;++A)for(float S:{-1.f,1.f}){
            int B=(A+1)%3,C=(A+2)%3;
            auto Point=[&](int I,int J){
                V3 Q;Q[A]=S*E[A];Q[B]=Sample(E[B],I);Q[C]=Sample(E[C],J);
                V3 L=Q.BoundToBox(-Inner,Inner);
                V3 N=(Q-L).GetSafeNormal();
                return Corner{O+Transform(P+L+W*N),Transform(N),Tint};
            };
            for(int I=0;I<5;++I)for(int J=0;J<5;++J)
                Tile(K,Point(I,J),Point(I+1,J),Point(I+1,J+1),Point(I,J+1));
        }
    }
    void Slipcase(){
        const FLinearColor C=Dye(Pigment(V[0])),Card=Dye(0xe5ddc8),Ink=Dye(0x423e42);
        O.Y=-1558;O.Z=130.03f;
        RoundBox(0,C,V3(0,-1.1f,60),V3(16.86f,10.9f,60),1.5f);
        // Window cut through the front board with a dark, inset finger grip.
        RoundBox(0,C*.28f,V3(0,9.84f,96),V3(7,.24f,9),.16f);
        for(float S:{-1.f,1.f}){
            RoundBox(0,C,V3(11.38f*S,10.78f,96),V3(5.41f,1.18f,8.44f),.81f);
            RoundBox(0,C*1.34f,V3(6.12f*S,11.87f,96),V3(.53f,.31f,8.27f),.3f);
            RoundBox(0,C*1.34f,V3(0,11.87f,96+S*8.28f),V3(6.44f,.31f,.55f),.3f);
        }
        RoundBox(0,C,V3(0,10.78f,44.02f),V3(16.8f,1.18f,43.68f),.62f);
        RoundBox(0,C,V3(0,10.78f,111.92f),V3(16.8f,1.18f,7.76f),.62f);
        RoundBox(0,Card,V3(0,11.97f,51),V3(12,.17f,23),.16f);
        RoundBox(0,C*.72f,V3(0,12.14f,67),V3(10,.12f,5),.09f);
        for(int J=0;J<=G-956;++J)
            RoundBox(0,Card,V3(3.f*(G-956)-J*6,12.26f,67),V3(1.28f,.13f,3),.11f);
        for(int J=0;J<6;++J)
            RoundBox(0,Ink,V3(J==0?-3.f:0,12.14f,57-J*4.6f),V3(J==0?6.f:9.f,.13f,J==0?.8f:.22f),.1f);
    }
    struct PrintRange{
        FVector2f Min{1,1},Max{0,0};
        FLinearColor Ink{};
        FVector2f UV(float U,float W)const{return Min+(Max-Min)*FVector2f(U,W);}
    };
    PrintRange Print()const{
        PrintRange A;
        for(int I=0;I<Count;++I)if(V[I].Kind==14){
            float U=V[I].U/65535.f,W=V[I].V/65535.f;
            A.Min.X=FMath::Min(A.Min.X,U);A.Min.Y=FMath::Min(A.Min.Y,W);
            A.Max.X=FMath::Max(A.Max.X,U);A.Max.Y=FMath::Max(A.Max.Y,W);
            A.Ink=Dye(Pigment(V[I]));
        }
        if(A.Max.X<=A.Min.X||A.Max.Y<=A.Min.Y)throw std::runtime_error("Missing print bounds");
        return A;
    }
    void PrintedBottle(){
        auto A=Print();
        O.Y=1230;O.Z=450.02f;
        FLinearColor C=Dye(Pigment(Nearest(O-X*72.f+Z*8.f)));
        FLinearColor Cap=Dye(Pigment(Nearest(O+Z*279.f+X*36.f)));
        Turn(0,C,{{0,2},{49,1},{56,.3f},{59,0},{62,0},{66,1.2f},{70,4},{72.4f,9},
            {72.4f,194},{71.8f,200},{70,205},{66,210},{59,214},{43,220},{35,226},
            {34,231},{34,245},{35,246},{35,249},{34,251},{34,255},{0,255}},144);
        Lid(0,Cap,279.98f,36.2f,28.f);
        Ring(0,C*.75f,71.98f,20,.57f,144);
        // A subdivided paper band follows the cylindrical outer wall.
        auto Point=[&](int I,float H){
            float U=I/48.f,Theta=(.5f-U)*105.f/72.56f;
            V3 N=X*FMath::Sin(Theta)-Y*FMath::Cos(Theta);
            return Corner{O+N*72.56f+Z*(26+158*H),N,A.Ink,A.UV(U,1-H),{.95f,.87f},true};
        };
        for(int I=0;I<48;++I)Tile(14,Point(I,0),Point(I+1,0),Point(I+1,1),Point(I,1));
    }
    void GussetBag(){
        const auto A=Print();
        const int K=G==790?3:0;
        FLinearColor C{};
        for(int I=0;I<Count;++I)if(V[I].Kind==K){C=Dye(Pigment(V[I]));break;}
        bool Pantry=G==747;
        float S=Pantry?-1.f:1.f;
        float H=Pantry?222.f:G==790?295.f:265.f;
        float R=Pantry?78.f:G==790?103.f:126.f;
        float D=Pantry?40.f:G==790?49.f:65.f;
        O=Pantry?V3(4338,1167,1540.02f):G==790?V3(4050,-896,944.52f):V3(4230,-1462,944.52f);
        // The graphic is a material region on the pouch skin itself. There
        // is no separate overlay for wrinkles in the paper to cut through.
        auto Position=[&](float T,float U){
            float L=FMath::Sin(T),M=FMath::Cos(T);
            float Edge=FMath::Clamp((U-.51f)*2.05f,0.f,1.f);
            Edge=Edge*Edge*(3-2*Edge);
            float Flute=FMath::Sin(17*T+21*U+.3f*G)*.013f+FMath::Sin(31*T-13*U)*.008f;
            float Fold=FMath::Sin(28*U+7*T)*FMath::Sin(6*T+12*U)*.023f;
            float Foot=FMath::Clamp(U*15.f,0.f,1.f);
            float W=.92f+.045f*Foot-.07f*Edge+(Flute+Fold)*Foot*(1-Edge);
            float Thick=.74f+.20f*Foot+.6f*Flute+Fold;
            float F=FMath::Pow(L*L*L*L+M*M*M*M,-.25f);
            float Pinch=1-.22f*FMath::Pow(FMath::Abs(L),16.f)*(1-Edge);
            return O+V3(S*R*L*F*W*Pinch,S*D*M*F*FMath::Lerp(Thick,.088f,Edge),U*H);
        };
        constexpr int Seg=160,Rows=60;
        auto Node=[&](int I,int J,bool Ink){
            float T=UE_TWO_PI*((I%Seg)-Seg/2)/Seg,U=J/float(Rows);
            V3 P=Position(T,U);
            V3 L=Position(T+.002f,U)-Position(T-.002f,U);
            V3 N=((Position(T,U+.003f)-Position(T,U-.003f))^L).GetSafeNormal(1.e-12f,Y*S);
            FVector2f UV=Ink?A.UV((I-53)/54.f,(56-J)/53.f):FVector2f(I/160.f,1-U);
            return Corner{P,N,Ink?A.Ink:C,UV,{.95f,.87f},true};
        };
        for(int I=0;I<Seg;++I){
            for(int J=0;J<Rows;++J){
                bool B=I>=53&&I<107&&J>=3&&J<56;
                Tile(B?14:K,Node(I,J,B),Node(I+1,J,B),Node(I+1,J+1,B),Node(I,J+1,B));
            }
            for(int Cap:{0,Rows}){
                auto V0=Node(I,Cap,false),V1=Node(I+1,Cap,false);
                V0.N=V1.N=Cap?Z:-Z;V0.DirectUV=V1.DirectUV=false;
                Draw(K,V0,V1,Corner{Cap?O+Z*H:O,V0.N,C});
            }
        }
        RoundBox(K,C,V3(0,0,H+1),V3(R*.935f,6,3.6f),1.2f);
        for(float Side:{-1.f,1.f})
            RoundBox(K,C*.73f,V3(0,5.95f*Side,H+1.4f),V3(R*.913f,.26f,.29f),.19f);
    }
    void Cushion(){
        O=V3(4547,1175,1563.02f+(G-1081)*46.02f);
        int K=V[0].Kind;
        FLinearColor C=Dye(Pigment(V[0]));
        // Seal the side seam halfway up each packet, leaving the center
        // of the broad top and bottom faces flat for the next layer.
        const V3 Ext(96,61,23),Core(78,43,5);
        constexpr int N=80;
        auto Shape=[&](V3 P){
            V3 Q=P;
            for(int I=0;I<3;++I)Q[I]=FMath::Clamp(P[I],-Core[I],Core[I]);
            V3 D=(P-Q).GetSafeNormal();
            float M=FMath::Min(FMath::Abs(D.Z),1.f);
            float F=1.f-M;
            float Wave=FMath::Sin(.37f*P.X+.47f*P.Y+.15f*P.Z+G)
                +.66f*FMath::Cos(.29f*P.X-.19f*P.Y+.09f*P.Z);
            return Q+D*(18.f+.54f*F*Wave);
        };
        for(int A=0;A<3;++A)for(float S:{-1.f,1.f}){
            int B=(A+1)%3,E=(A+2)%3;
            auto Node=[&](int I,int J){
                V3 P,DX(0,0,0),DY(0,0,0);
                P[A]=Ext[A]*S;P[B]=Ext[B]*(2.f*I/N-1.f);P[E]=Ext[E]*(2.f*J/N-1.f);
                DX[B]=.1f;DY[E]=.1f;
                V3 Q=Shape(P);
                V3 Normal=((Shape(P+DX)-Shape(P-DX))^(Shape(P+DY)-Shape(P-DY))).GetSafeNormal()*S;
                float Seam=FMath::Abs(Q.Z)<1.8f?.76f:1.f;
                return Corner{O+Q,Normal,C*Seam};
            };
            for(int I=0;I<N;++I)for(int J=0;J<N;++J)
                Tile(K,Node(I,J),Node(I+1,J),Node(I+1,J+1),Node(I,J+1));
        }
        for(float Side:{-1.f,1.f}){
            RoundBox(K,C*.92f,V3(96*Side,0,0),V3(3.24f,45,.76f),.52f);
            RoundBox(K,C*.74f,V3(0,61*Side,0),V3(78,1.58f,.61f),.45f);
        }
    }
    void Tray(){
        // Flat porcelain trays above the three soft packets.
        O=V3(4547,1175,1678.08f+(G-1086)*13.02f);
        const FLinearColor C=Dye(Pigment(V[0]));
        RoundBox(4,C,V3(0,0,6.5f),V3(98,63,6.5f),4.f);
        for(float Sign:{-1.f,1.f}){
            RoundBox(4,C*.74f,V3(0,Sign*62.97f,6.5f),V3(93,.21f,.57f),.16f);
            RoundBox(4,C*.74f,V3(Sign*97.97f,0,6.5f),V3(.21f,58,.57f),.16f);
        }
    }
    void Binding(){
        const auto& Cover=Nearest(O+X*16.f+Y*(-89.f));
        FLinearColor C=Dye(Pigment(Cover)),Gold=Dye(0xc59642);
        int K=Cover.Kind;
        float H=Box.GetSize().Z;
        // The small slipcases in front of the first four books previously
        // occupied the same space over a 5 mm strip. Keep the rear aligned.
        float Depth=G<=327?157.f:180.f;
        O.Y=Box.Min.Y;
        for(float Side:{-1.f,1.f})
            RoundBox(K,C,V3(14.91f*Side,Depth*.5f,H*.5f),V3(1.08f,Depth*.5f,H*.5f),.76f);
        RoundBox(0,Dye(0xe4d1aa),V3(0,Depth*.5f,H*.5f),V3(13.78f,Depth*.5f-2.3f,H*.5f-2.36f),.56f);
        for(int J=0;J<27;++J){
            float U=(J-13)*.987f;
            FLinearColor Paper=Dye(0xe2cca0)*(.72f+.22f*FMath::Sin(31.15f*J+G));
            RoundBox(0,Paper,V3(U,Depth*.5f,H-2.34f),V3(.09f,Depth*.5f-3,.11f),.08f);
        }
        RoundBox(K,C,V3(0,Depth-1.65f,H*.5f),V3(14.8f,2,H*.5f-.3f),1.55f);
        for(float Mark:{12.f,19.f,H-24.f,H-20.f,H-10.f}){
            RoundBox(0,Gold,V3(0,Depth+.37f,Mark),V3(13.12f,.41f,.59f),.27f);
        }
        RoundBox(K,C*.55f,V3(0,Depth+.45f,H*.62f),V3(12.32f,.31f,20.13f),.23f);
        for(int J=0;J<32;++J){
            float A=UE_TWO_PI*J/32.f;
            RoundBox(0,Gold,V3(8.5f*FMath::Sin(A),Depth+.78f,H*.62f+8.5f*FMath::Cos(A)),V3(.45f,.18f,.45f),.15f);
        }
        for(int J=-1;J<=1;++J)
            RoundBox(0,Gold,V3(J*3.3f,Depth+.83f,H*.62f),V3(.65f,.19f,(J==0?6.f:3.25f)),.14f);
    }
    void Stationery(){
        if(G==996){
            FLinearColor C=Dye(0x676b71);
            RoundBox(0,C,V3(0,0,3.25f),V3(46,40,3.25f),2.f);
            for(float Side:{-1.f,1.f}){
                RoundBox(0,C,V3(44.f*Side,0,65.2f),V3(2,40,59.8f),1.23f);
                RoundBox(0,C,V3(0,38.f*Side,65.2f),V3(42,2,59.8f),1.23f);
                for(int I=0;I<13;++I){
                    RoundBox(0,C*1.21f,V3(46.f*Side,(I-6)*5.5f,65.2f),V3(.44f,.95f,53.f),.39f);
                    RoundBox(0,C*1.21f,V3((I-6)*6.2f,40.f*Side,65.2f),V3(.95f,.44f,53.f),.39f);
                }
            }
            return;
        }
        // Separate nine embedded rods. Place pen points on the new internal
        // floor and tilt each cap towards its own part of the rolled lip.
        int J=G-997;
        float A=J*UE_TWO_PI/9;
        V3 Out(FMath::Cos(A),FMath::Sin(A),0);
        O=V3(2239,1174,761)+Out*18.f;
        float Edge=FMath::Min(36.f/FMath::Max(.02f,FMath::Abs(Out.X)),30.f/FMath::Max(.02f,FMath::Abs(Out.Y)));
        Z=(V3(0,0,118.5f)+Out*(Edge-18)).GetSafeNormal();
        X=(Out^Z).GetSafeNormal();Y=Z^X;
        FLinearColor C=Dye(Pigment(V[0]));
        FLinearColor Chrome=Dye(0xa6aeb3);
        float H=(Box.Max.Z-761)/Z.Z;
        Turn(0,Chrome,{{0,0},{.46f,.24f},{.61f,2.3f},{1.31f,2.66f},{4.56f,15},{4.56f,16}},32);
        Turn(0,C,{{4.56f,16},{4.88f,16.25f},{4.8f,19.67f},{4.78f,48},{4.5f,49},{4.51f,H-44},
            {5.51f,H-43},{5.51f,H-41.8f},{5.29f,H-41.3f},{5.25f,H-9},{5,H-7},{4,H-6},{2,H-5.9f}},48);
        Turn(0,Chrome,{{2.48f,H-6.35f},{2.48f,H-.8f},{1.8f,H},{0,H}},32);
        Ring(0,Chrome,5.31f,H-41.5f,.41f,40);
        Ring(0,Chrome,4.64f,H-44.8f,.33f,40);
        RoundBox(0,Chrome,V3(0,5.65f,H-12),V3(1.7f,1.46f,2.3f),.82f);
        RoundBox(0,Chrome,V3(0,6.93f,H-27.21f),V3(1.62f,.56f,16.32f),.48f);
        RoundBox(0,Chrome,V3(0,6,H-42.5f),V3(1.35f,.88f,1.34f),.68f);
    }
    void GreenCarton(){
        // Group 1089 was a tilted 50 x 40 x 160 mm beveled parcel poking
        // through the shelf and microwave. Retain its single green finish.
        O=V3(4600,1174,1310.02f);
        FLinearColor C=Dye(Pigment(V[0]));
        RoundBox(11,C,V3(0,0,0),V3(25,20,80),1.47f);
        for(float S:{-1.f,1.f}){
            RoundBox(11,C*(S>0?1.08f:.93f),V3(0,S*9.72f,80.04f),V3(23.7f,9.58f,.25f),.18f);
            RoundBox(11,C*.79f,V3(S*24.96f,14,0),V3(.24f,3.15f,78.75f),.15f);
            RoundBox(11,C*.60f,V3(0,-19.96f,S*65.f),V3(23.58f,.24f,.36f),.18f);
        }
        for(int J=-5;J<=5;++J)
            RoundBox(11,C*.49f,V3(J*4,-14,80.31f),V3(1.3f,.17f,.08f),.05f);
    }
    void Carton(){
        FBox3f Body(ForceInit);const Packed* First=nullptr;
        for(int I=0;I<Count;++I)if(V[I].Kind!=14){Body+=FitCarton(G,V[I].P());First=V+I;}
        if(!First)throw std::runtime_error("Missing carton");
        FLinearColor C=Dye(Pigment(*First));
        const int K=First->Kind;
        O=Body.GetCenter();
        bool West=G>=722;
        if(West){X=V3(0,1,0);Y=V3(-1,0,0);}
        const V3 Size=Body.GetExtent();
        float W=West?Size.Y:Size.X,D=West?Size.X:Size.Y,H=Size.Z;
        // Overlapping dust flaps and folded corners on the top, with a seam
        // along the glue tab on the side opposite the retained print layer.
        for(float Sign:{-1.f,1.f}){
            RoundBox(K,C*(Sign>0?1.04f:.92f),V3(0,Sign*(D*.5f-.38f),H+.056f),V3(W-1.25f,D*.5f-.77f,.23f),.16f);
            RoundBox(K,C*.55f,V3(Sign*(W-3),0,H+.32f),V3(.32f,D-2.5f,.13f),.06f);
            RoundBox(K,C*.8f,V3(Sign*W,D-8.7f,0),V3(.19f,6.43f,H-1.82f),.15f);
        }
        RoundBox(K,C*.36f,V3(0,0,H+.045f),V3(W-1.81f,.35f,.16f),.11f);
        // A shallow die-cut tear strip follows the actual lid edge.
        for(int J=0;J<15;++J){
            float Pitch=(W-5.f)/7.5f;
            RoundBox(K,C*.56f,V3((J-7)*Pitch,-D+6.73f,H+.31f),V3(Pitch*.29f,.17f,.08f),.05f);
        }
    }
    void Cabinet(const FBox3f& Frame){
        FBox3f Panel(ForceInit),Hinge(ForceInit);
        for(int I=0;I<Count;++I){
            if(V[I].Kind==3)Panel+=V[I].P();
            if(V[I].Kind==5)Hinge+=V[I].P();
        }
        if(!Panel.IsValid)throw std::runtime_error("Missing panel");
        bool Drawer=G>1000;
        float Side=Panel.GetCenter().X<4800.f?1.f:-1.f;
        float Face=Side>0?Frame.Max.X:Frame.Min.X;
        O=V3(Face,Frame.GetCenter().Y,Frame.GetCenter().Z);
        float W=Frame.GetExtent().Y,H=Frame.GetExtent().Z;
        if(G==641||G==642){O.Z+=28;H-=28;}
        auto Lo=Panel.Min-O,Hi=Panel.Max-O;
        const FLinearColor C=Dye(0x8f5434);
        // Mill a single bead around the cabinet, then trim each course at
        // the original damage-plane boundaries. Adjacent pieces still break
        // independently. Leave the factory label and its fasteners clear.
        auto Line=[&](float A,float B,float D,float E,float Bright,float Depth){
            A=FMath::Max(A,Lo.Y);B=FMath::Min(B,Hi.Y);
            D=FMath::Max(D,Lo.Z);E=FMath::Min(E,Hi.Z);
            if(A+.1f>=B||D+.1f>=E)return;
            RoundBox(3,C*Bright,V3((Depth*.5f-.15f)*Side,(B+A)*.5f,(D+E)*.5f),
                V3(Depth*.5f+.15f,(B-A)*.5f,(E-D)*.5f),1.65f);
        };
        auto Border=[&](float Inset,float Width,float Gain,float Height){
            float U=W-Inset,T=H-Inset;
            Line(-U,U,-T,-T+Width,Gain,Height);Line(-U,U,T-Width,T,Gain,Height);
            Line(-U,-U+Width,-T+Width,T-Width,Gain,Height);Line(U-Width,U,-T+Width,T-Width,Gain,Height);
        };
        float In=Drawer?14.f:40.f;
        Border(In,1.3f,.46f,.34f);
        Border(In+1.3f,5.4f,1.17f,2.56f);
        Border(In+6.7f,2.16f,.61f,.54f);
        Border(In+8.86f,2.48f,1.06f,1.14f);
        if(Hinge.IsValid){
            const float Front=Side>0?Hinge.Max.X:Hinge.Min.X;
            X=V3(0,1,0);Y=V3(0,0,Side);Z=V3(Side,0,0);
            for(float End:{-1.f,1.f}){
                O=V3(Front,Hinge.GetCenter().Y,Hinge.GetCenter().Z+End*12.4f);
                Turn(5,Dye(0xbfc4ca),{{3.5f,-.21f},{3.42f,.37f},{2.37f,.84f},{1.42f,.93f},{0,.97f}},24);
                RoundBox(5,Dye(0x494849),V3(0,0,.97f),V3(2.21f,.34f,.13f),.1f);
            }
        }
    }
    void Shelf(){
        const bool West=G>=1042,Oak=G==1091;
        int K=Oak?3:0;
        FLinearColor C=Dye(Pigment(V[0]));
        O=Box.GetCenter();
        float Width=West?Box.GetExtent().Y:Box.GetExtent().X;
        if(West){
            X=V3(0,1,0); Y=V3(Oak?-1.f:1.f,0,0);
            O.X=Oak?Box.Min.X:Box.Max.X;
        }else{Y=V3(0,-1,0);O.Y=Box.Min.Y;}
        RoundBox(K,C*.86f,V3(0,0,0),V3(Width,.6f,7.4f),.5f);
        for(float S:{-1.f,1.f}){
            RoundBox(K,C*.62f,V3(0,.6f,4.93f*S),V3(Width,.19f,.32f),.16f);
            RoundBox(K,C*1.17f,V3(0,.77f,6.39f*S),V3(Width,.44f,.87f),.43f);
        }
    }
    void Flatware(){
        // The original spoon and fork roots passed through all three dishes.
        // At this height the inner floor of the upper dish is flat out to r=23.
        int J=G>=1067?G-1064:G-824;
        float Angle=J*UE_TWO_PI/8.f;
        V3 Out(FMath::Cos(Angle),FMath::Sin(Angle),0);
        O=V3(4022,460,1275.3f)+Out*20;
        Z=(V3(0,0,74)+Out*24.f).GetSafeNormal();
        X=(Out^Z).GetSafeNormal(); Y=Z^X;
        FLinearColor C=Dye(0x92979b);
        float L=J<3?147.f:85.f+(J%3)*16;
        RoundBox(5,C,V3(0,0,10),V3(4.93f,1.03f,10),1);
        RoundBox(5,C,V3(0,0,L*.5f+6),V3(3.9f,.99f,L*.5f-5),.91f);
        RoundBox(5,C*.56f,V3(0,-.99f,L*.5f+6),V3(.65f,.09f,L*.5f-12.f),.08f);
        if(J<3){
            RoundBox(5,C,V3(0,0,L+4),V3(12,1.15f,5.22f),.89f);
            for(int I=0;I<4;++I)
                RoundBox(5,C,V3((I-1.5f)*6.89f,0,L+23.1f),V3(1.55f,.96f,15.f),.89f);
        }else{
            // Shallow stamped oval, convex back and dished front.
            auto Point=[&](int I,int T){
                float A=UE_TWO_PI*(I%52)/52.f,B=UE_PI*T/18.f;
                float U=FMath::Sin(B)*FMath::Cos(A),W=FMath::Sin(B)*FMath::Sin(A);
                float Q=FMath::Cos(B),Radius=12.5f+2.9f*W;
                V3 N=(X*(U/Radius)+Z*(W/19.f)+Y*(Q/.92f)-Q/.92f*(X*(8*U/Radius)+Z*(8*W/19.f))).GetSafeNormal();
                return Corner{O+X*(Radius*U)+Z*(L+16+W*19.f)+Y*(Q*.92f+4*(U*U+W*W)-3.3f),N,C};
            };
            for(int I=0;I<52;++I)for(int T=0;T<18;++T)
                Tile(5,Point(I,T),Point(I,T+1),Point(I+1,T+1),Point(I+1,T));
        }
    }
    void Soil(){
        FBox3f Bed(ForceInit);
        int K=12;
        for(int I=0;I<Count;++I){
            uint32 Hue=Pigment(V[I]);
            if(Hue==0x684c42||Hue==0x41342e||(G<=251&&Hue==0x7d994e)){
                Bed+=V[I].P();K=V[I].Kind;
            }
        }
        if(!Bed.IsValid)return;
        FRandomStream R(23717+G*73);
        V3 Center=Bed.GetCenter();Center.Z=Bed.Max.Z;
        float Radius=FMath::Min(Bed.GetExtent().X,Bed.GetExtent().Y)-2.8f;
        for(int J=0;J<77;++J){
            float A=UE_TWO_PI*J*.618034f;
            O=Center+V3(FMath::Cos(A),FMath::Sin(A),0)*Radius*FMath::Sqrt((J+1)/77.f);
            float S=R.FRandRange(.57f,1.84f);
            FLinearColor Ink=Dye(J%11==0?0xc7b499:K==11?0x587432:0x654538)*R.FRandRange(.59f,1.34f);
            X=V3(FMath::Cos(A),FMath::Sin(A),0)*R.FRandRange(.6f,1.42f);Y=(Z^X).GetSafeNormal();
            Turn(K,Ink,{{S*.7f,-.5f*S},{S,0},{S*.76f,.52f*S},{0,S*.85f}},6);
        }
    }
    static V3 CurvePoint(const V3* P,int N,float T){
        float F=FMath::Clamp(T,0.f,1.f)*(N-1);
        int I=FMath::Min(N-2,int(F));
        auto A=P[FMath::Max(0,I-1)],B=P[I],C=P[I+1],D=P[FMath::Min(I+2,N-1)];
        F-=I;
        return B+.5f*F*((C-A)+F*((2.f*A-5.f*B+4.f*C-D)+F*(3.f*B-3.f*C+D-A)));
    }
    void Leaf(const uint32* Faces,uint32 Base,bool Heart){
        // Both leaf families are regular ribbons in the HRM3 data. Recover
        // all longitudinal rails from corner indices before interpolating in
        // two axes. Keep every stem, marker, tag, cell and pot in its place.
        int L=Heart?10:8,W=Heart?5:3;
        V3 Rails[5][10];
        auto Point=[&](int Tri,int End){return V[Faces[Tri*3+End]-Base].P();};
        if(Heart){
            for(int U=0;U<4;++U){
                int Root=U*16;
                Rails[U][0]=Rails[U+1][0]=Point(Root,0);
                for(int J=1;J<9;++J){
                    int Ix=Root+(J==1?0:J*2-3);
                    Rails[U][J]=Point(Ix,1);
                    Rails[U+1][J]=Point(Ix,2);
                }
                Rails[U][9]=Rails[U+1][9]=Point(Root+15,1);
            }
        }else{
            for(int J=0;J<8;++J){
                int Ix=4*FMath::Max(0,J-1);
                Rails[0][J]=Point(Ix,J==0?0:1);
                Rails[1][J]=Point(Ix+2,J==0?0:1);
                Rails[2][J]=J==0?Point(Ix+3,2):Point(Ix+2,2);
            }
        }
        FLinearColor Ink=Dye(Pigment(V[Faces[0]-Base]));
        const int Across=12,Along=28;
        Corner Grid[Along+1][Across+1];
        for(int I=0;I<=Along;++I){
            V3 Row[5];float T=float(I)/Along;
            for(int J=0;J<W;++J)Row[J]=CurvePoint(Rails[J],L,T);
            float Span=(Row[0]-Row[W-1]).Size();
            for(int J=0;J<=Across;++J){
                float S=2.f*J/Across-1,Side=FMath::Abs(S);
                float Branch=FMath::Pow(FMath::Max(0.f,FMath::Cos((T*5.6f-Side*.68f)*UE_TWO_PI)),4);
                float Midrib=J==Across/2?1.f:0.f;
                float Relief=Span*((.012f*Midrib+.007f*Branch)+.014f*Side*Side*FMath::Sin(22*T+G+S));
                float Shade=.85f+.13f*Side+.23f*Midrib+.18f*Branch+.055f*FMath::Sin(G+S*13+T*22);
                Corner& Q=Grid[I][J];
                Q.P=CurvePoint(Row,W,.5f*(S+1))+V3(0,0,Relief);
                Q.Tint=Ink*Shade;
                Q.Atlas=FVector2f(.022f*(S+1),T*.084f);Q.DirectUV=true;
                Q.Ambient=FVector2f(.79f+.2f*T,.84f);
            }
        }
        for(int I=0;I<=Along;++I)for(int J=0;J<=Across;++J){
            int Row=FMath::Clamp(I,1,Along-1);
            V3 U=Grid[Row][FMath::Min(J+1,Across)].P-Grid[Row][FMath::Max(J-1,0)].P;
            V3 T=Grid[FMath::Min(I+1,Along)][J].P-Grid[FMath::Max(I-1,0)][J].P;
            V3 N=(U^T).GetSafeNormal(1.e-10f,V3(0,0,1));
            Grid[I][J].N=N.Z<0?-N:N;
        }
        for(int I=0;I<Along;++I)for(int J=0;J<Across;++J)
            Tile(11,Grid[I][J],Grid[I+1][J],Grid[I+1][J+1],Grid[I][J+1]);
    }
    // Emit fitted replacements and indicate whether the source triangle
    // loop is still needed for retained components.
    bool Build(const FBox3f* Panel){
        if(G==307)return false;
        if(Between(G,956,958)){Slipcase();return true;}
        if(Between(G,785,788)){PrintedBottle();return true;}
        if(G==747||G==790||G==791){GussetBag();return true;}
        if(Between(G,1081,1083)){Cushion();return true;}
        if(Between(G,1086,1088)){Tray();return true;}
        if(Between(G,79,251)){Nursery();Soil();return false;}
        if(G<=310||Between(G,473,587)){Soil();return false;}
        if(G==588){PropagationCover();return false;}
        if(Between(G,599,604)){PropagationGlass();return true;}
        if(Between(G,605,617)){Planter();return false;}
        if(Between(G,324,331))Binding();
        else if(G==437||G==438)Cup();
        else if(Between(G,633,642)||Between(G,1017,1024)){Cabinet(*Panel);return false;}
        else if(Between(G,1028,1055)||G==1091){Shelf();return false;}
        else if(Between(G,681,696))Goblet();
        else if(Between(G,699,742)){Carton();return false;}
        else if(Between(G,996,1005))Stationery();
        else if(Between(G,1058,1066))Bowls();
        else if(G==1089)GreenCarton();
        else if(Between(G,824,826)||Between(G,1067,1071))Flatware();
        else Vessel(Between(G,661,666)||Between(G,781,784)||G==789||Between(G,797,818));
        return true;
    }
};
static bool Selected(int G,const FBox3f& B){
    if(G==307)return B.Max.X>-900.f&&B.Max.Z>445.f;
    if(Between(G,1028,1041)&&B.Min.Y>1100.f)return false;
    if(Between(G,1042,1055)&&B.Max.X<4080.f)return false;
    return Family(G)!=nullptr;
}
}
