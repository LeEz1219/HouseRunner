// Garment pattern tools. Control points are in apartment coordinates (UE cm).
// Emit the same finish slots as the room. Preserve grain across a fold by
// parameterising the two sewing directions in metres instead of projecting XYZ.
inline float Wave(float X){return FMath::Sin(X);}
inline float Bell(float X){return FMath::Exp(-X*X);}
inline float Ease(float A,float B,float X){
    float T=FMath::Clamp((X-A)/(B-A),0.f,1.f);return T*T*(3-2*T);
}
inline V3 Rail(std::initializer_list<V3> Points,float T){
    const int End=int(Points.size())-1;
    T=FMath::Clamp(T,0.f,1.f)*End;
    const int I=FMath::Min(int(T),End-1);T-=I;
    const V3* P=Points.begin();
    const V3 A=P[I], B=P[I+1];
    V3 D0=I?(B-P[I-1])*.5f:B-A;
    V3 D1=I+1<End?(P[I+2]-A)*.5f:B-A;
    return A+T*(D0+T*(3.f*(B-A)-2.f*D0-D1+T*(2.f*(A-B)+D0+D1)));
}
struct Needle {
    struct ClothTri { Corner A,B,C; int K; V3 Middle()const{return (A.P+B.P+C.P)/3.f;} };
    TArray<ClothTri> Faces;
    void Tri(int K,const Corner& A,const Corner& B,const Corner& C){
        if(((B.P-A.P)^(C.P-A.P)).SizeSquared()>1.e-9f) Faces.Add({A,B,C,K});
    }
    template<class FN>
    void Patch(int Nu,int Nv,uint32 Pigment,FN Position,V3 Facing,float Thickness=0.f,int K=4){
        TArray<Corner> Grid; Grid.Reserve((Nu+1)*(Nv+1));
        const auto Base=Dye(Pigment);
        auto At=[&](int I,int J)->Corner&{return Grid[J*(Nu+1)+I];};
        for(int J=0;J<=Nv;++J)for(int I=0;I<=Nu;++I){
            auto P=Position(float(I)/Nu,float(J)/Nv);
            if(P.ContainsNaN())throw std::runtime_error("Invalid garment position");
            Grid.Add(Corner{P,V3::ZeroVector,Base});
        }
        bool LoopU=true,LoopV=true;
        for(int J=0;J<=Nv;J++)LoopU&=At(0,J).P.Equals(At(Nu,J).P,.005f);
        for(int I=0;I<=Nu;I++)LoopV&=At(I,0).P.Equals(At(I,Nv).P,.005f);
        TArray<float> U,V;U.SetNumZeroed(Nu+1);V.SetNumZeroed(Nv+1);
        float Best=0,Sum=0;
        for(int J=0;J<=Nv;++J)for(int I=0;I<=Nu;++I){
            Corner& A=At(I,J);
            V3 Tangent=At(I==Nu?(LoopU?1:Nu):I+1,J).P-At(I==0?(LoopU?Nu-1:0):I-1,J).P;
            V3 Weft=At(I,J==Nv?(LoopV?1:Nv):J+1).P-At(I,J==0?(LoopV?Nv-1:0):J-1).P;
            A.N=(Tangent^Weft).GetSafeNormal(1.e-13f,Facing.GetSafeNormal(1.e-10f,V3::UpVector));
            float Projection=A.N|Facing; Sum+=Projection;
            if(FMath::Abs(Projection)>FMath::Abs(Best))Best=Projection;
            if(I) U[I]+=(A.P-At(I-1,J).P).Size()/float(Nv+1);
            if(J) V[J]+=(A.P-At(I,J-1).P).Size()/float(Nu+1);
        }
        for(int I=1;I<=Nu;I++)U[I]=U[I-1]+FMath::Max(U[I],.025f);
        for(int J=1;J<=Nv;J++)V[J]=V[J-1]+FMath::Max(V[J],.025f);
        const float Direction=(FMath::Abs(Sum)<1.e-5f?Best:Sum)<0?-1.f:1.f;
        for(int J=0;J<=Nv;++J)for(int I=0;I<=Nu;++I){
            Corner& A=At(I,J);
            A.N*=Direction; A.Atlas=FVector2f(U[I],V[J])*.001f;
            if(K==4){
                const float Wash=.98f+.018f*Wave(U[I]*.151f+V[J]*.012f)+.017f*Wave(V[J]*.166f+U[I]*.037f);
                A.Tint*=Wash;
            }
        }
        auto Reverse=[&](Corner A){
            A.P-=Thickness*A.N;A.N=-A.N;A.Tint*=.62f;return A;
        };
        auto Edge=[&](Corner A,Corner B,V3 Inside){
            Corner D=Reverse(A),C=Reverse(B);
            V3 Normal=((B.P-A.P)^A.N).GetSafeNormal();
            if((Normal|(Inside-A.P))>0)Normal=-Normal;
            A.N=B.N=C.N=D.N=Normal;
            FVector2f Delta=(B.Atlas-A.Atlas).GetSafeNormal();
            const FVector2f Shift=FVector2f(-Delta.Y,Delta.X)*(.001f*Thickness);
            D.Atlas+=Shift;C.Atlas+=Shift;
            Tri(K,A,B,C);Tri(K,A,C,D);
        };
        for(int J=0;J<Nv;J++)for(int I=0;I<Nu;I++){
            const Corner& A=At(I,J);const Corner& B=At(I+1,J);
            const Corner& C=At(I+1,J+1);const Corner& D=At(I,J+1);
            Tri(K,A,B,C);Tri(K,A,C,D);
            if(Thickness<=0)continue;
            Tri(K,Reverse(A),Reverse(C),Reverse(B));Tri(K,Reverse(A),Reverse(D),Reverse(C));
            if(!LoopU&&I==0)Edge(A,D,B.P);
            if(!LoopU&&I+1==Nu)Edge(B,C,A.P);
            if(!LoopV&&J==0)Edge(A,B,D.P);
            if(!LoopV&&J+1==Nv)Edge(D,C,A.P);
        }
    }
    template<class FN>
    void Cord(int Steps,float Radius,uint32 Pigment,FN Path,int K=4,int Sides=8){
        TArray<V3> C,X,Y;C.Reserve(Steps+1);
        for(int I=0;I<=Steps;I++)C.Add(Path(float(I)/Steps));
        bool Closed=C[0].Equals(C.Last(),.005f);
        for(int I=0;I<=Steps;I++){
            V3 D=(C[I==Steps?(Closed?1:Steps):I+1]-C[I==0?(Closed?Steps-1:0):I-1]).GetSafeNormal(1.e-10f,V3::ForwardVector);
            V3 A,B;D.FindBestAxisVectors(A,B);
            if(I>0)A=(X.Last()-D*(D|X.Last())).GetSafeNormal(1.e-10f,A);
            X.Add(A); Y.Add(D^A);
        }
        float Twist=Closed?FMath::Atan2(Y.Last()|X[0],X.Last()|X[0]):0.f;
        Patch(Sides,Steps,Pigment,[&](float S,float T){
            int I=FMath::RoundToInt(T*Steps);
            float A=S*UE_TWO_PI+Twist*T;
            return C[I]+Radius*(X[I]*FMath::Cos(A)+Y[I]*Wave(A));
        },V3::ZeroVector,0,K);
    }
    template<class FN>
    void Stitch(int Count,float Radius,uint32 Pigment,FN Path){
        for(int I=0;I<Count;I++)
            Cord(2,Radius,Pigment,[&](float T){return Path((I+.09f+T*.64f)/Count);},4,5);
    }
    void Stud(V3 P,V3 Normal,float Radius,float Height,uint32 Color,int K=5){
        V3 X,Y;Normal.Normalize();Normal.FindBestAxisVectors(X,Y);Y=Normal^X;
        constexpr float R[]={.74f,.94f,1,.993f,.92f,.81f,.68f,.61f,.01f};
        constexpr float Z[]={-.27f,-.10f,.17f,.70f,.94f,1,.97f,.78f,.82f};
        Patch(24,8,Color,[&](float U,float V){
            float A=UE_TWO_PI*U;int I=FMath::RoundToInt(V*8);
            return P+Normal*(Height*Z[I])+Radius*R[I]*(X*FMath::Cos(A)+Y*Wave(A));
        },V3::ZeroVector,0,K);
    }
};
