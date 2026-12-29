// The small powder blue textile tucked behind the central cushion has
// two selvages and no hardware. Keep the standing fold and let its second
// end fall forward over the cushion. Subtle rib, woven stripes and fringe.
inline void Scarf(Needle& N){
    const V3 Y(0,1,0),X(1,0,0);
    auto Face=[](float S,float V){
        const float T=V+.018f*Wave(S*4+6*V), Twist=Wave(5*T+S*2);
        V3 P=Rail({{-278,1320,785},{-298,1313,898},{-315,1328,968},{-315,1292,1025},
            {-293,1251,994},{-268,1270,942},{-260,1226,898},{-279,1191,861},
            {-299,1100,848},{-302,1062,794},{-296,1045,746}},T);
        P.X+=(134.f-27.f*Ease(.18f,.92f,V)+6*Twist)*S;
        float Billow=5*Wave(S*7+6*V)+3*Wave(11*S-9*T)+1.5f*Wave(S*22+4*T);
        P.Y+=Billow+Twist*6+6*Wave(8*S+13*T)*Bell((T-.5f)*3);
        P.Z+=(14*Wave(4*S+4*V)+6*Twist+9*S)*Bell((T-.31f)*7)
            +6*Billow*.09f*Bell((T-.75f)*11)-21*S*Ease(.85f,1.f,T);
        return P;
    };
    auto At=[&](float U,float V){return Face(1-2*U,V);};
    N.Patch(106,115,0x6c9dc7,At,V3::ZeroVector,4.f);
    for(float S:{-1.f,1.f}){
        N.Cord(132,2.4f,0x416389,[&](float V){return Face(S,V);});
        N.Stitch(93,.68f,0xd6ddda,[&](float V){return Face(S*.961f,V)-Y*1.16f;});
    }
    for(float V:{.921f,.936f,.971f}){
        N.Patch(100,4,V>.93f&&V<.96f?0xe3dfc8:0x385678,[&](float U,float T){
            return At(U,V+T*(V>.95f?.012f:.006f))-Y*2.4f;
        },-Y,1.5f);
    }
    for(int I=0;I<48;I++){
        float U=(I+.5f)/48.f;
        V3 A=At(U,1);
        N.Cord(9,1.84f,I%4==0?0xdedccd:0x638ab8,[&](float T){
            return A+V3((3+Wave(I*12.f))*Wave(T*2+I)*T,-(17+3*Wave(I))*T,-(27+6*Wave(I*3.f))*T);
        },4,6);
    }
}
