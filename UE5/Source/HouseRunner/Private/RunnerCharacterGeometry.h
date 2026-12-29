#pragma once

#include "CoreMinimal.h"
#include "RunnerCharacterFrame.h"
#include "RunnerRigData.h"

namespace Runner::Rig {
inline FVector V(const C3& P) { return {P[0],P[1],P[2]}; }
inline FString Name(int32 Id) {
    const auto Text = CharacterName(Id);
    return FString(UTF8_TO_TCHAR(Text.c_str()));
}
inline FString Package(int32 Id, const TCHAR* Prefix) {
    FString Token=Name(Id);
    for(TCHAR& C:Token)if(!FChar::IsAlnum(C))C=TEXT('_');
    return FString::Printf(TEXT("/Game/HouseRunner/Characters/%s/%s_%02d_%s"),
        Id<FirstAnimal?TEXT("Heroes"):Id<FirstScare?TEXT("Wildlife"):TEXT("Apparitions"),
        Prefix,Id, *Token);
}
inline FRunnerJoint Joint(const CharacterPart& Part) {
    FRunnerJoint R;
    R.Center=V(Part.Center); R.X=V(Part.X); R.Y=V(Part.Y); R.Z=V(Part.Z);
    R.Coat=Part.Coat;
    R.Pigment=FLinearColor(Part.Pigment[0],Part.Pigment[1],Part.Pigment[2]);
    return R;
}
inline int32 Profile(float Coat) {return FMath::FloorToInt(Coat*.125f);}
inline float Finish(float Coat) {return Coat-8.f*Profile(Coat);}
inline FColor Color(FLinearColor C, float Glow) {
    // Encode a measured midtone lift into the diffuse pigment. UE vertex
    // colours are sampled as linear UNorm by the character material.
    auto Tone=[](float X) {return FMath::Pow(FMath::Clamp(X,0.f,1.f),1.72f);};
    return FLinearColor(Tone(C.R),Tone(C.G),Tone(C.B),1.f-FMath::Clamp(Glow*.125f,0.f,1.f)).ToFColor(false);
}
inline float HeroGlow(float Coat) {return FMath::Max(Finish(Coat)-1.f,0.f)*1.7f;}
inline FVector Position(const FRunnerJoint& J,const FVector& P) {
    return J.Center+J.X*P.X+J.Y*P.Y+J.Z*P.Z;
}
inline FVector Direction(const FRunnerJoint& J,const FVector& P) {
    return J.X*P.X+J.Y*P.Y+J.Z*P.Z;
}
inline FRunnerJoint InverseTranspose(const FRunnerJoint& J) {
    FRunnerJoint R;
    R.X=J.Y^J.Z; R.Y=J.Z^J.X; R.Z=J.X^J.Y;
    const double Determinant=J.X|R.X;
    if(FMath::Abs(Determinant)>1.e-14) {
        R.X/=Determinant; R.Y/=Determinant; R.Z/=Determinant;
    }
    return R;
}
inline FVector Inverse(const FRunnerJoint& NormalMatrix,const FVector& P) {
    return {NormalMatrix.X|P,NormalMatrix.Y|P,NormalMatrix.Z|P};
}

struct FPartVertex {
    FVector Point,Normal,Tangent;
    FVector2D UV;
};

// Build the seven anatomical profiles directly in UE space with an
// unwrapped seam, smooth analytic normals and a longitudinal tangent.
template<class AddVertex,class AddTriangle>
void Surface(int32 Shape,int32 Sides,int32 Rings,AddVertex Emit,AddTriangle Face) {
    for(int32 Row=0;Row<=Rings;++Row) {
        const double VCoord=double(Row)/Rings;
        const double Pitch=(VCoord-.5)*UE_DOUBLE_PI;
        const double Z=FMath::Sin(Pitch), D=FMath::Cos(Pitch);
        for(int32 Col=0;Col<=Sides;++Col) {
            const double UCoord=double(Col)/Sides, Yaw=2*UE_DOUBLE_PI*UCoord;
            const double A=FMath::Cos(Yaw), B=-FMath::Sin(Yaw);
            const FVector P(A*D,B*D,Z);
            FVector Q=P,N=P,T(B,-A,0);
            if(Shape==3) {
                for(int k=0;k<3;++k) {
                    Q[k]=P[k]*(1.275-.275*P[k]*P[k]);
                    const double Gradient=1.275-.825*P[k]*P[k];
                    N[k]/=Gradient;T[k]*=Gradient;
                }
            } else if(Shape!=0) {
                const double Taper=Shape==1?.54:Shape==4?.126:Shape==5?.34:.80;
                const double Bend=Shape==2?.48:Shape==5?.245:Shape==6?.96:0.;
                const double Bulge=Shape==4?.55:0., Flat=Shape==4?.44:0.;
                const double R=(1.-Taper*Z)*(1.+Bulge*Z*Z);
                const double DR=-Taper+Bulge*Z*(2.-3.*Taper*Z);
                Q={P.X*R,P.Y*R-Bend*(1.-Z*Z),Z*(1.+Flat*(1.-Z*Z))};
                N.Z=(Z*R-(DR*(P.X*P.X+P.Y*P.Y)+2.*Bend*Z*P.Y))/(1.+Flat*(1.-3.*Z*Z));
            }
            Emit(FPartVertex{Q,N.GetSafeNormal(1.e-16),T.GetSafeNormal(1.e-16),{UCoord,VCoord}});
        }
    }
    for(int32 Row=0;Row<Rings;++Row)for(int32 Col=0;Col<Sides;++Col) {
        const int32 K=Row*(Sides+1)+Col;
        if(Row>0)Face(K,K+1,K+Sides+1);
        if(Row+1<Rings)Face(K+Sides+1,K+1,K+Sides+2);
    }
}
}
