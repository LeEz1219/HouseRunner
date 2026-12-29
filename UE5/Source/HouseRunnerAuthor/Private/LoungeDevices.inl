// A station holds the axial position, profile radius and height of the
// centre line. Circumferential loops share a normal across the UV seam.
namespace LoungeControls {
constexpr uint32 Champagne=0xffc486, Porcelain=0xffefde;
const V3 Vertical(0,0,1);

inline void Turn(Needle& N,std::initializer_list<V3> Stations,uint32 Color,int Finish=13,
                 float Bend=0.f,int Steps=5){
    const int Rows=(int(Stations.size())-1)*Steps;
    N.Patch(56,Rows,Color,[&](float U,float V){
        const V3 P=Rail(Stations,V);
        float Angle=UE_TWO_PI*U;
        float Curve=Bend*Ease(-8.f,67.f,P.X)-.38f*Bend;
        // Flatten the tiny Hermite overshoot at the two support points.
        return V3(P.X,Curve+P.Y*FMath::Cos(Angle),FMath::Max(0.f,P.Z+P.Y*Wave(Angle)));
    },V3::ZeroVector,0.f,Finish);
}

// Molded button with a bevel, rolled rim and raised control glyph.
inline void Key(Needle& N,V3 Center,float Radius,uint32 Color,int Sign){
    N.Stud(Center,Vertical,Radius,1.85f,Color,13);
    N.Cord(40,.36f,Champagne,[&](float T){
        float A=UE_TWO_PI*T;
        return Center+V3(.94f*Radius*FMath::Cos(A),.94f*Radius*Wave(A),1.33f);
    },5);
    auto Mark=[&](float X,float Y){return Center+V3(Radius*X,Radius*Y,1.79f);};
    if(Sign==0){
        N.Cord(28,.41f,Porcelain,[&](float T){
            float A=.57f+(UE_TWO_PI-1.14f)*T;
            return Mark(.425f*FMath::Cos(A),.425f*Wave(A));
        },13);
        N.Cord(4,.42f,Porcelain,[&](float T){return Mark(.062f+.51f*T,0);},13);
    }else{
        N.Cord(4,.42f,Porcelain,[&](float T){return Mark(0,.94f*T-.47f);},13);
        if(Sign>0)
            N.Cord(4,.42f,Porcelain,[&](float T){return Mark(.94f*T-.47f,0);},13);
    }
}
}

inline void LoungeWand(Needle& N){
    using namespace LoungeControls;
    constexpr uint32 Aubergine=0x522354, Plum=0x823e88, Orchid=0xc88ed7;
    // Heel and head bear the load. The grip lifts subtly towards the neck.
    Turn(N,{{-115,.04f,18},{-114,5.8f,18},{-111,11,18},{-106,15,18},
            {-100,17.3f,18},{-94,18,18},{-87,17.8f,18.2f},{-81,17.13f,18.6f}},Plum);
    Turn(N,{{-81,17.13f,18.6f},{-80.7f,17.27f,18.6f},{-79.15f,17.1f,18.7f},
            {-78.7f,16.91f,18.8f}},Champagne,5);
    Turn(N,{{-78.7f,16.91f,18.8f},{-70,16.5f,19.6f},{-57,17.25f,20.55f},
            {-44,18.3f,21.45f},{-32,18.5f,22.5f},{-18,18.5f,23.5f},
            {-4,18.35f,24.7f},{9,17.6f,25.9f},{19,15.9f,26.8f},{25,14.3f,27.35f}},Plum);
    Turn(N,{{25,14.3f,27.35f},{25.3f,14.55f,27.35f},{27,14.3f,27.5f},
            {30,13.45f,27.7f},{30.6f,12.75f,27.72f},{30.7f,10.7f,27.72f}},Champagne,5);
    // Flexible rubber bellows and a silvered edge at the socket.
    Turn(N,{{30.7f,10.7f,27.72f},{31.8f,11,27.8f},{33,9.5f,27.88f},
            {34.6f,10.4f,28},{36.1f,9.05f,28.15f},{37.6f,10.15f,28.24f},
            {39.1f,9,28.4f},{40.6f,10.3f,28.55f},{42.1f,9.4f,28.7f},
            {44,10.8f,28.85f},{46,10.6f,29}},Aubergine);
    Turn(N,{{46,10.6f,29},{46.5f,12.4f,29},{48.8f,12.8f,29},{49.5f,12.8f,29}},Champagne,5);
    Turn(N,{{49.5f,12.8f,29},{51,16,29},{54,19.8f,29},{58,23,29},
            {63,25.9f,29},{68,27.5f,29},{72,28.12f,29},{75,28.25f,29},
            {77.3f,29,29},{79.3f,28.12f,29},{81.5f,29,29},{83.5f,28.12f,29},
            {85.7f,29,29},{87.7f,28.12f,29},{89.9f,28.93f,29},{92,28.04f,29},
            {95,27.84f,29},{100,26.5f,29},{105,23.4f,29},{109,19.35f,29},
            {112,14.5f,29},{114,9.4f,29},{115.15f,4.5f,29},{115.5f,.04f,29}},Orchid);
    Key(N,{-49,0,38.15f},5.4f,Aubergine,-1);
    Key(N,{-32,0,40.35f},7.15f,Aubergine,0);
    Key(N,{-15,0,41.65f},5.4f,Aubergine,1);
    for(int J=0;J<3;++J)
        N.Stud({-2.5f+J*4,0,42.98f+J*.14f},Vertical,.95f,.63f,J?Aubergine:Porcelain,13);
}

inline void LoungeBullet(Needle& N){
    using namespace LoungeControls;
    constexpr uint32 Coral=0xed3563, Raspberry=0x92123e;
    constexpr float Bend=12.f;
    // The control end sits flush to the cushion. A slight S curve sweeps
    // the tip up and sideways, leaving the charging contacts at the heel.
    Turn(N,{{-73,.04f,17},{-72.5f,4.7f,17},{-71,8.3f,17},{-68,12.2f,17},
            {-64,15,17},{-59,16.6f,17},{-53,17,17},{-47,16.63f,17.1f},
            {-41,15.8f,17.3f},{-35,14.75f,17.5f}},Raspberry,13,Bend);
    Turn(N,{{-35,14.75f,17.5f},{-34.6f,15,17.5f},{-32,14.68f,17.5f},
            {-29,14.21f,17.5f},{-28.5f,13.98f,17.5f}},Champagne,5,Bend);
    Turn(N,{{-28.5f,13.98f,17.5f},{-24,13.55f,17.4f},{-14,13.5f,17},
            {-3,14.6f,16.4f},{7,15.3f,15.55f},{14,15.45f,15.45f},
            {22,15.1f,15.5f},{32,14.55f,15.8f},{42,14,16.6f},{51,14,18},
            {59,14.3f,19.8f},{64,13.45f,21.3f},{69,10.45f,22.6f},
            {72,6.5f,23.3f},{73.3f,2.8f,23.65f},{73.6f,.04f,23.7f}},Coral,13,Bend);
    Key(N,{-53,-.38f*Bend,33.6f},6.75f,Raspberry,0);
    for(float S:{-1.f,1.f})
        N.Stud({-72.69f,-.38f*Bend+S*3.25f,17},{-1,0,0},1.6f,.64f,Champagne,5);
}
