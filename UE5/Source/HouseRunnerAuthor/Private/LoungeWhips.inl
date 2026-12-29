// One local unit is a millimetre at apartment scale. The two patterns have
// independent origins and a common Z=0 support plane for cushion fitting.
namespace Leatherwork
{
constexpr uint32 Ink=0x201823, Edge=0x39252c, Cordovan=0x831b36, Merlot=0x501127;
constexpr uint32 Brass=0xffc783, Thread=0xd28a6a;
const V3 Up(0,0,1);

inline V3 Radial(float A){return V3(0,FMath::Cos(A),Wave(A));}

// Turned leather handle with rounded ends, witness lines in the metal cuffs
// and two counterwound families of straps interleaved around the central core.
inline void Handle(Needle& N,float L,float R,float Radius,bool Red)
{
    auto Axis=[&](float X){return V3(X,0,Radius);};
    const float Grip=Radius*.80f;
    N.Patch(32,10,Ink,[&](float S,float T){
        const float Axial[]={L,L,L+1,L+3,L+9,L+13,R-13,R-8,R-3,R,R};
        constexpr float Size[]={.001f,.78f,.9f,.97f,.97f,.73f,.73f,.94f,.94f,.84f,.001f};
        int I=FMath::RoundToInt(T*10);
        return Axis(Axial[I])+Radial(S*UE_TWO_PI)*(Radius*Size[I]);
    },V3::ZeroVector,0,12);
    for(float Side:{-1.f,1.f}){
        float End=Side<0?L:R;
        for(float Along:{4.f,8.5f,12.f}){
            const float RingRadius=Along>10?Grip:Radius-.94f;
            N.Cord(36,.94f,Along==8.5f?Cordovan:Brass,[&](float T){
                return Axis(End-Side*Along)+Radial(T*UE_TWO_PI)*RingRadius;
            },Along==8.5f?13:5,8);
        }
        N.Patch(32,4,Red?Merlot:Ink,[&](float S,float T){
            return Axis(End-Side*(4+T*4.5f))+Radial(-Side*S*UE_TWO_PI)*(Radius*(.984f+.014f*Wave(UE_PI*T)));
        },V3::ZeroVector,0,13);
    }
    constexpr int Lanes=6;
    const float Pitch=UE_TWO_PI/Lanes;
    for(int I=0;I<Lanes;++I)for(float Direction:{-1.f,1.f}){
        const uint32 Tint=Direction<0?(Red?Cordovan:Edge):(Red?Merlot:Ink);
        N.Patch(6,108,Tint,[&](float U,float V){
            float Lane=I+.483f*(2*U-1);
            float Advance=(R-L-22)*V/(Grip*Pitch);
            float Phase=Lane+Direction*Advance;
            // The opposing strip's index at this point determines which
            // strip goes under. Both families meet the same crossing grid.
            float Weft=FMath::Cos(UE_PI*(I+Lane+2*Direction*Advance));
            float Relief=.57f*Direction*Weft+.44f*Wave(UE_PI*U);
            return Axis(L+11+V*(R-L-22))+Radial(Pitch*Phase)*(Grip+Relief);
        },V3::ZeroVector,0,13);
    }
    // A brass eye, swivel and folded return strap. Its two legs sit on the
    // cushion except where they gather and rise to meet the eye.
    const float Tilt=Red?-1.f:1.f;
    V3 Eye=Axis(L-5);
    N.Cord(36,1.53f,Brass,[&](float T){
        float A=UE_TWO_PI*T;
        return Eye+V3(8*Wave(A),7*FMath::Cos(A),2*Tilt*FMath::Cos(A));
    },5,10);
    const float Reach=Red?61.f:65.f;
    auto Loop=[&](float T,float U){
        float A=UE_TWO_PI*T,W=2*U-1;
        float Run=(1-FMath::Cos(A))*.5f;
        float Width=Red?14.4f:13.f;
        float Spread=Width*(.76f+.24f*Run);
        float Height=(Radius-2.6f)*Bell(Run/.124f)+2.4f+.65f*Wave(UE_PI*U)
                     +4.2f*Bell((T-.70f)/.086f);
        return V3(L-12-Reach*Run+3.45f*W*FMath::Cos(A),
            Tilt*(Spread*Wave(A)+3.45f*W*Wave(A)+2.55f*Run),Height);
    };
    N.Patch(80,6,Red?Ink:Merlot,Loop,Up,2.f,12);
    for(float U:{.12f,.88f})N.Stitch(37,.27f,Red?Cordovan:Thread,[&](float T){return Loop(T,U)+Up*.18f;});
}
} // Leatherwork

inline void LoungeFlogger(Needle& N)
{
    using namespace Leatherwork;
    Handle(N,-149,-16,14.5f,false);
    // Twelve flat falls leave the ferrule as four stacks of three, peeling
    // apart into a shallow fan. Varying tip lengths preserve a loose edge.
    constexpr float Ends[]={211,224,216,228,209,221,226,210,230,218,220,206};
    for(int I=0;I<12;I++){
        const float Column=I/3-1.5f, Level=I%3-1.f, Order=I-5.5f;
        const uint32 Tint=I%3==1?Cordovan:I%3==2?Ink:Merlot;
        auto Fall=[&](float T,float V){
            float W=2*V-1;
            float X=-18+(Ends[I]+18)*T+W*1.75f*Wave(I*2.1f+.4f)*Ease(.97f,1,T);
            float S=(X+18)/250;
            float F=Ease(.02f,.66f,S);
            float Y=5.12f*Column*(1-F)+6.10f*Order*F
                +Wave(S*UE_PI)*(5.4f*Wave(S*7.7f)+1.6f*Wave(.37f*I+13*S))
                +1.24f*Wave(19*S+.38f*I)*F;
            float Root=1-Ease(.008f,.43f,S);
            float Stack=1-Ease(.55f,.75f,S);
            float H=1.92f+9*Root+(Level+1)*(2.35f*Stack+1.2f*Root);
            float Lift=2.6f*Bell((S-.79f-.044f*Wave(1.62f*I))/.058f);
            const float Roll=.20f*Wave(15*S+.6f*I)*F;
            return V3(X,Y+W*2.47f,H+Lift+.17f*(1-W*W)+Roll*W);
        };
        N.Patch(65,4,Tint,Fall,Up,1.68f,12);
        for(float V:{.04f,.96f})N.Cord(64,.24f,I%3==1?0xa6324b:Edge,[&](float T){
            return Fall(T,V);
        },13,5);
    }
}

inline void LoungeCrop(Needle& N)
{
    using namespace Leatherwork;
    Handle(N,-152,-51,10.8f,true);
    // Slightly bowed shaft tapering from the heavier grip to a two-ply
    // leather keeper. The far end is doubled back at the rounded tip.
    auto Axis=[](float T){return V3(-53+211*T,-6.1f*Wave(UE_PI*T),10.8f-6.4f*T);};
    N.Patch(24,58,Ink,[&](float U,float T){
        return Axis(T)+Radial(UE_TWO_PI*U)*(5.16f-2.28f*T);
    },V3::ZeroVector,0,13);
    N.Cord(336,.47f,Edge,[&](float T){
        return Axis(T)+Radial(UE_TWO_PI*32*T)*(5.12f-2.27f*T);
    },12,5);
    for(float T:{.032f,.047f,.922f,.941f})
        N.Cord(28,.85f,Brass,[&](float U){return Axis(T)+Radial(UE_TWO_PI*U)*(5.25f-2.28f*T);},5);
    auto Paddle=[](float T,float V){
        float W=2*V-1;
        float Width=4.45f+14.1f*Ease(.03f,.59f,T);
        float X=144+81*T-9.4f*W*W*Ease(.81f,1,T);
        float Y=W*Width+1.4f*Wave(UE_PI*(T-.1f));
        return V3(X,Y,4.15f+.54f*(1-W*W)+4.85f*(1-Ease(.04f,.48f,T))+
                         1.8f*Bell((T-.74f)/.17f)*(1-W*W));
    };
    N.Patch(46,18,Ink,[&](float U,float V){return Paddle(U,V)-Up*1.85f;},Up,2.24f,12);
    N.Patch(46,18,Cordovan,Paddle,Up,1.88f,13);
    for(float S:{0.f,1.f}){
        N.Cord(56,1.06f,Ink,[&](float T){return Paddle(T,S)-Up*.63f;},13);
        N.Stitch(20,.34f,Thread,[&](float T){
            return Paddle(.165f+.796f*T,S>.5f?.914f:.086f)+Up*.27f;
        });
    }
    N.Cord(36,1.47f,Ink,[&](float V){return Paddle(1,V)-Up*1.17f;},13);
    N.Stitch(8,.34f,Thread,[&](float V){return Paddle(.964f,.075f+.85f*V)+Up*.24f;});
    N.Stud(Paddle(.179f,.5f),Up,2.7f,1.45f,Brass);
}
