#include "RunnerFracture.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "ProceduralMeshComponent.h"

namespace RunnerFracture
{
namespace
{
struct FFace
{
    FVertex V[3];
    int32 Slot;
    double Area() const
    {
        return .5 * double(((V[1].P - V[0].P) ^ (V[2].P - V[0].P)).Size());
    }
};

struct FFragment
{
    TArray<FFace> Faces;
    FBox3f Bounds{ForceInit};
    double Exterior = 0.;
    void Append(const FFace& Face)
    {
        const double Area = Face.Area();
        if (Area < 1.e-8) return;
        if (Face.Slot >= 0) Exterior += Area;
        for (const auto& V : Face.V) Bounds += V.P;
        Faces.Add(Face);
    }
};

struct FFinish
{
    float Density, Friction, Bounce, LinearDrag, AngularDrag, Impulse;
};

// Density in g/cm^3. These are deliberately distinct material responses, not
// changes to the weapon budgets, attack timing, contact queries or HP ledger.
FFinish Properties(int32 Finish)
{
    switch (Finish)
    {
    case 2: return {1.85f, .67f, .15f, .15f, .32f, .82f}; // terracotta
    case 3: return {.71f, .52f, .27f, .23f, .56f, 1.07f}; // oak
    case 4: return {.21f, .81f, .04f, 1.65f, 2.8f, .72f}; // fabric
    case 5: return {7.85f, .29f, .36f, .08f, .25f, .65f}; // steel
    case 6: case 7: case 8: case 9: case 10:
        return {2.5f, .26f, .32f, .12f, .34f, 1.18f}; // glass
    case 11: return {.39f, .59f, .09f, 2.f, 3.f, 1.42f}; // foliage
    case 12: return {.76f, .71f, .13f, .38f, .74f, .95f}; // matte board
    case 14: return {.72f, .50f, .09f, 1.3f, 1.85f, 1.28f}; // print
    default: return {1.04f, .44f, .29f, .27f, .6f, 1.f};
    }
}

FVertex Between(const FVertex& A, const FVertex& B, float T)
{
    FVertex V;
    V.P = FMath::Lerp(A.P, B.P, T);
    V.N = FMath::Lerp(A.N, B.N, T);
    V.T = FMath::Lerp(A.T, B.T, T);
    for (int32 I = 0; I < 4; ++I) V.UV[I] = FMath::Lerp(A.UV[I], B.UV[I], T);
    V.Color = FMath::Lerp(A.Color.ReinterpretAsLinear(), B.Color.ReinterpretAsLinear(), T).ToFColor(false);
    V.Flip = T < .5f ? A.Flip : B.Flip;
    return V;
}

struct FCut
{
    FColor Color;
    FVector3f N, U, V;
    FCut(FColor Tint, FVector3f Normal) : Color(Tint), N(Normal)
    {
        N.FindBestAxisVectors(U,V);
        V = N ^ U;
    }

    FVertex Make(FVector3f P, float Side) const
    {
        const FVector2f Surface(P|U, P|V);
        const FVector2f UV = Surface * .001f;
        return {P, N * Side, U, Color, {UV, UV, FVector2f(.82f,1.f), UV}, Side < 0.f};
    }

    void Add(FFragment& Fragment, FVector3f A, FVector3f B, FVector3f C, float Side = 1.f) const
    {
        if ((((C-A)^(B-A))|N) * Side < 0.f) Swap(B,C);
        Fragment.Append({{Make(A,Side),Make(B,Side),Make(C,Side)},INDEX_NONE});
    }
};

// A lone face from an adjacent section (for example the thin chair veneer)
// would disappear when its reverse turns toward the viewer. Offset the core
// on the inward side of a coplanar one-way patch and close boundary edges.
void BackSingleSheet(FFragment& F, FColor Tint, int32 Finish)
{
    const FFace& First = F.Faces[0];
    FVector3f Normal = ((First.V[2].P - First.V[0].P) ^ (First.V[1].P - First.V[0].P)).GetSafeNormal();
    if (Normal.IsNearlyZero()) return;
    for (const auto& Face : F.Faces)
    {
        for (const auto& V : Face.V)
            if (FMath::Abs((V.P-First.V[0].P)|Normal) > .003f || (V.N|Normal)<.98f) return;
    }
    const float Depth = FMath::Clamp(F.Bounds.GetSize().GetMax()*.006f, .15f, Finish==14 ? .25f : .95f);
    const FVector3f Offset = Normal*Depth;
    const FCut Core(Tint,-Normal);
    using FKey = TPair<FVector3f,FVector3f>;
    TSet<FKey> Edges;
    const int32 Original = F.Faces.Num();
    for (int32 I=0; I<Original; ++I)
    {
        const FFace Face = F.Faces[I];
        for (int32 K=0; K<3; ++K)
        {
            const FVector3f A = Face.V[K].P, B = Face.V[(K+1)%3].P;
            if (Edges.Remove(FKey(B,A))==0) Edges.Add(FKey(A,B));
        }
        Core.Add(F,Face.V[0].P-Offset,Face.V[1].P-Offset,Face.V[2].P-Offset);
    }
    for (const auto& Edge : Edges)
    {
        const FVector3f A = Edge.Key, B = Edge.Value;
        const FCut End(Tint,(Normal^(B-A)).GetSafeNormal());
        End.Add(F,A,B,A-Offset);
        End.Add(F,B,B-Offset,A-Offset);
    }
}

// Some architecture sections are stored as the two unconnected surfaces of
// a sheet. Close the four original perimeter edges only for a complete panel.
// Shape changes to the adjacent, still-standing pieces would alter gameplay.
void SealPanel(FFragment& F, FColor Tint)
{
    const FVector3f Size = F.Bounds.GetSize();
    if (Size.GetMin() < .01f) return;
    for (int32 K = 0; K < 3; ++K)
    {
        const int32 I = (K+1)%3, J = (K+2)%3;
        double Areas[2]{};
        bool bPair = true;
        for (const auto& Face : F.Faces)
        {
            const int32 Side = Face.V[0].P[K] > F.Bounds.GetCenter()[K] ? 1 : 0;
            const float Plane = Side ? F.Bounds.Max[K] : F.Bounds.Min[K];
            for (const auto& Vertex : Face.V)
                if (FMath::Abs(Vertex.P[K]-Plane) > .02f) bPair = false;
            if (!bPair) break;
            Areas[Side] += Face.Area();
        }
        const double Full = Size[I]*Size[J];
        if (!bPair || FMath::Abs(Areas[0]-Full) > .001*Full || FMath::Abs(Areas[1]-Full) > .001*Full) continue;
        for (int32 Axis : {I,J})
            for (float Sign : {-1.f, 1.f})
            {
                FVector3f A = F.Bounds.Min, Across(0.f), Up(0.f), N(0.f);
                if (Sign > 0) A[Axis] = F.Bounds.Max[Axis];
                N[Axis] = Sign;
                Across[Axis==I?J:I] = Size[Axis==I?J:I];
                Up[K] = Size[K];
                FCut Cut(Tint,N);
                Cut.Add(F,A,A+Across,A+Up);
                Cut.Add(F,A+Across,A+Across+Up,A+Up);
            }
        return;
    }
}

struct FEdge { FVector3f A, B; };

// A cut through hollow glass can contain a shell, an inner opening and
// separate solid islands. Classify loops by strict containment, independent
// of source winding. Leave disjoint and crossing outlines independent.
using FContour = TArray<FVector3f>;

struct FOutline
{
    FContour Points;
    FBox2d Extent{ForceInit};
    int32 Parent = INDEX_NONE;
    int32 Depth = 0;
};

FVector2d ProjectCutPoint(const FCut& Cut,FVector3f P)
{
    return FVector2d(FVector(P)|FVector(Cut.U),FVector(P)|FVector(Cut.V));
}

bool ContainsOutline(const FCut& Cut,const FOutline& Outer,const FOutline& Inner)
{
    if (!Outer.Extent.IsInside(Inner.Extent.Min) || !Outer.Extent.IsInside(Inner.Extent.Max)) return false;
    const auto& Points = Outer.Points;
    for (const FVector3f& Sample : Inner.Points)
    {
        const FVector2d Q = ProjectCutPoint(Cut,Sample);
        bool bInside = false;
        FVector2d A = ProjectCutPoint(Cut,Points.Last());
        for (const auto& End : Points)
        {
            const FVector2d B = ProjectCutPoint(Cut,End);
            if ((A.Y>Q.Y)!=(B.Y>Q.Y) && Q.X < (B.X-A.X)*(Q.Y-A.Y)/(B.Y-A.Y)+A.X)
                bInside = !bInside;
            A = B;
        }
        if (!bInside) return false;
    }
    return true;
}

// Sweep between successive projected vertices. For nonintersecting rings
// crossing order cannot change inside a strip. Pairing ordered crossings
// leaves an opening for every inner ring, with no artificial bridge edges.
void CapPerforated(const TArray<FOutline>& Outlines,int32 Shell,const FCut& Cut,
                   FFragment& Left,FFragment& Right)
{
    struct FLine
    {
        FVector3f Start,End;
        FVector2d A,B;
        FVector3f Point(double X) const
        {
            return FMath::Lerp(Start,End,float(FMath::Clamp((X-A.X)/(B.X-A.X),0.,1.)));
        }
    };
    TArray<FLine> Lines;
    TArray<double> Stations;
    for (int32 I=0; I<Outlines.Num(); ++I)
    {
        if (I!=Shell && Outlines[I].Parent!=Shell) continue;
        const FContour& Points = Outlines[I].Points;
        FVector3f Last = Points.Last();
        for (const auto& P : Points)
        {
            const auto A=ProjectCutPoint(Cut,Last), B=ProjectCutPoint(Cut,P);
            Stations.Add(A.X);
            if (A.X<B.X) Lines.Add({Last,P,A,B});
            if (B.X<A.X) Lines.Add({P,Last,B,A});
            Last=P;
        }
    }
    Stations.Sort();
    struct FCrossing { double Height; int32 Line; };
    TArray<FCrossing> Active;
    for (int32 K=1; K<Stations.Num(); ++K)
    {
        const double X0=Stations[K-1], X1=Stations[K];
        if (X1-X0 < 1.e-7) continue;
        const double Mid=(X0+X1)*.5;
        Active.Reset();
        for (int32 I=0; I<Lines.Num(); ++I)
        {
            const FLine& L=Lines[I];
            if (L.A.X>=Mid || Mid>=L.B.X) continue;
            const double T=(Mid-L.A.X)/(L.B.X-L.A.X);
            Active.Add({L.A.Y+(L.B.Y-L.A.Y)*T,I});
        }
        Active.Sort([](const FCrossing& A,const FCrossing& B){return A.Height<B.Height;});
        if (Active.Num()%2) continue;
        for (int32 I=0; I<Active.Num(); I+=2)
        {
            const FLine& Low=Lines[Active[I].Line];
            const FLine& High=Lines[Active[I+1].Line];
            const FVector3f A=Low.Point(X0), B=Low.Point(X1), C=High.Point(X1), D=High.Point(X0);
            Cut.Add(Left,A,B,C);
            Cut.Add(Left,A,C,D);
            Cut.Add(Right,A,B,C,-1.f);
            Cut.Add(Right,A,C,D,-1.f);
        }
    }
}

// Triangulate independent closed loops without bridging unconnected shells.
// Keep open cuts on non-solid foliage or sheet details open. A convex blanket
// over all cut points would fill the air between separate leaves or handles.
void Cap(TArray<FEdge>& Edges, const FCut& Cut, FFragment& Left, FFragment& Right)
{
    // Walk the undirected contour in either direction since two-sided and
    // overlapping polygon soups do not have consistent winding.
    TMultiMap<FIntVector,int32> Adjacent;
    auto Key = [](const FVector3f& P)
    {
        return FIntVector(FMath::RoundToInt(P.X*100.f),FMath::RoundToInt(P.Y*100.f),FMath::RoundToInt(P.Z*100.f));
    };
    for (int32 I = 0; I < Edges.Num(); ++I)
    {
        Adjacent.Add(Key(Edges[I].A), I);
        Adjacent.Add(Key(Edges[I].B), I);
    }
    TBitArray<> Visited(false, Edges.Num());
    TArray<FOutline> Outlines;
    FContour Loop;
    auto Turn = [&](FVector3f A, FVector3f B, FVector3f C)
    {
        return ((B-A)^(C-A))|Cut.N;
    };
    auto Emit = [&](FVector3f A, FVector3f B, FVector3f C)
    {
        Cut.Add(Left,A,B,C);
        Cut.Add(Right,A,B,C,-1.f);
    };
    for (int32 I = 0; I < Edges.Num(); ++I)
    {
        if (Visited[I]) continue;
        Visited[I] = true;
        Loop.Reset();
        Loop.Add(Edges[I].A);
        FVector3f P = Edges[I].B;
        while (!P.Equals(Loop[0],.002f))
        {
            Loop.Add(P);
            int32 Next = INDEX_NONE;
            const FIntVector Node = Key(P);
            for (auto It = Adjacent.CreateConstKeyIterator(Node); It; ++It)
                if (!Visited[It.Value()]) { Next = It.Value(); break; }
            if (Next == INDEX_NONE)
            {
                // Stitch the occasional point across a quantization boundary.
                if (Edges.Num() < 1500)
                    for (int32 J = 0; J < Edges.Num(); ++J)
                        if (!Visited[J] && (Edges[J].A.Equals(P,.002f) || Edges[J].B.Equals(P,.002f)))
                        { Next = J; break; }
                if (Next == INDEX_NONE) break;
            }
            Visited[Next] = true;
            P = Edges[Next].A.Equals(P,.01f) ? Edges[Next].B : Edges[Next].A;
        }
        if (!P.Equals(Loop[0],.002f) || Loop.Num() < 3) continue;
        FOutline& Shape = Outlines.AddDefaulted_GetRef();
        Shape.Points=MoveTemp(Loop);
        for (const auto& Point : Shape.Points) Shape.Extent += ProjectCutPoint(Cut,Point);
    }
    for (int32 I=0; I<Outlines.Num(); ++I)
    {
        FOutline& Hole=Outlines[I];
        for (int32 J=0; J<Outlines.Num(); ++J)
        {
            if (I==J || !ContainsOutline(Cut,Outlines[J],Hole)) continue;
            ++Hole.Depth;
            if (Hole.Parent==INDEX_NONE || Outlines[J].Extent.GetArea()<Outlines[Hole.Parent].Extent.GetArea())
                Hole.Parent=J;
        }
    }
    for (int32 I=0; I<Outlines.Num(); ++I)
    {
        if (Outlines[I].Depth%2) continue;
        if (Outlines.ContainsByPredicate([I](const FOutline& O){return O.Parent==I;}))
        {
            CapPerforated(Outlines,I,Cut,Left,Right);
            continue;
        }
        Loop=MoveTemp(Outlines[I].Points);
        float Area = 0.f;
        for (int32 J = 2; J < Loop.Num(); ++J) Area += Turn(Loop[0], Loop[J-1], Loop[J]);
        const float Sign = Area < 0.f ? -1.f : 1.f;
        while (Loop.Num() > 2)
        {
            const int32 Count = Loop.Num();
            int32 Ear = INDEX_NONE;
            for (int32 J = 0; J < Count; ++J)
            {
                const int32 Before = (J+Count-1)%Count, After = (J+1)%Count;
                const FVector3f A = Loop[Before], B = Loop[J], C = Loop[After];
                const float TurnArea = Turn(A,B,C)*Sign;
                if (FMath::Abs(TurnArea) < .00002f) { Ear = J; break; }
                if (TurnArea < 0.f) continue;
                bool bBlocked = false;
                for (int32 K = 0; K < Count; ++K)
                {
                    if (K == J || K == Before || K == After) continue;
                    const FVector3f Q = Loop[K];
                    if (Turn(A,B,Q)*Sign > .00001f && Turn(B,C,Q)*Sign > .00001f && Turn(C,A,Q)*Sign > .00001f)
                    { bBlocked = true; break; }
                }
                if (bBlocked) continue;
                Emit(A,B,C);
                Ear = J;
                break;
            }
            if (Ear == INDEX_NONE) break;
            Loop.RemoveAt(Ear,1,EAllowShrinking::No);
        }
    }
}

void Split(const FFragment& Input, const FCut& Cut, FVector3f Origin,
           FFragment& Left, FFragment& Right)
{
    TArray<FEdge> Edges;
    for (const auto& Face : Input.Faces)
    {
        float Dist[3];
        for (int32 I=0; I<3; ++I) Dist[I] = (Face.V[I].P - Origin)|Cut.N;
        if (FMath::Max3(Dist[0],Dist[1],Dist[2]) <= 0.f) { Left.Append(Face); continue; }
        if (FMath::Min3(Dist[0],Dist[1],Dist[2]) >= 0.f) { Right.Append(Face); continue; }
        FVertex A[4], B[4];
        FVector3f Edge[2];
        int32 L=0,R=0,E=0;
        for (int32 I=0; I<3; ++I)
        {
            const int32 J=(I+1)%3;
            const bool bInside = Dist[I] <= 0.f;
            if (bInside) A[L++] = Face.V[I];
            else B[R++] = Face.V[I];
            if (bInside == (Dist[J] <= 0.f)) continue;
            const FVertex V = Between(Face.V[I], Face.V[J], Dist[I]/(Dist[I]-Dist[J]));
            A[L++] = B[R++] = V;
            Edge[E++] = V.P;
        }
        if (E==2 && !Edge[0].Equals(Edge[1],1.e-5f)) Edges.Add({Edge[0],Edge[1]});
        for (int32 I=2; I<L; ++I) Left.Append({{A[0],A[I-1],A[I]},Face.Slot});
        for (int32 I=2; I<R; ++I) Right.Append({{B[0],B[I-1],B[I]},Face.Slot});
    }
    Cap(Edges, Cut, Left, Right);
}

// Split each piece once for the whole burst. Every old polygon becomes
// exterior geometry on exactly one side of each cut. Adjacent cells share
// identical intersections, including the original UVs and soft normals.
void Partition(FFragment&& Part, int32 Count, FVector3f Impact, int32 Finish,
               FColor Tint, FRandomStream& Random, TArray<FFragment>& Out)
{
    if (Count > 1)
    {
        const FVector3f Center = Part.Bounds.GetCenter();
        FVector3f Size = Part.Bounds.GetSize();
        if (Finish == 3) Size.X *= .58f; // prefer splitting along the grain
        const int32 Major = Size.X >= Size.Y && Size.X >= Size.Z ? 0 : Size.Y >= Size.Z ? 1 : 2;
        const int32 N = Count/2;
        for (int32 Attempt = 0; Attempt < 3; ++Attempt)
        {
            FVector3f Axis(0.f);
            Axis[(Major + Attempt)%3] = 1.f;
            Axis[(Major + Attempt + 1)%3] = Random.FRandRange(-.53f,.53f);
            Axis[(Major + Attempt + 2)%3] = Random.FRandRange(-.53f,.53f);
            Axis.Normalize();
            const float Width = Axis.GetAbs() | Part.Bounds.GetExtent();
            const float Bias = FMath::Clamp(((Impact-Center)|Axis)*.29f,-Width*.18f,Width*.18f);
            const float Offset = Width * (2.f*N/Count-1.f + Random.FRandRange(-.12f,.12f)) + Bias;
            FFragment A, B;
            Split(Part, FCut(Tint,Axis),Center+Axis*Offset,A,B);
            if (FMath::Min(A.Exterior,B.Exterior) < Part.Exterior*.025) continue;
            Part.Faces.Empty();
            Partition(MoveTemp(A),N,Impact,Finish,Tint,Random,Out);
            Partition(MoveTemp(B),Count-N,Impact,Finish,Tint,Random,Out);
            return;
        }
    }
    Out.Add(MoveTemp(Part));
}

// Support points from the cut geometry bound the Chaos cooking cost without
// reusing a proxy primitive. Keep all points on small low-poly fragments.
// Add a thin collision skin only where a source sheet has zero volume.
TArray<FVector> MakeHull(const TArray<FVector3f>& Corners, const FVector3f& Center)
{
    TArray<FVector> Points;
    if (Corners.Num() < 300)
    {
        for (const auto& P : Corners) Points.AddUnique(FVector(P-Center));
    }
    else
    {
        for (int32 I=-2; I<=2; ++I)
            for (int32 J=-2; J<=2; ++J)
                for (int32 K=-2; K<=2; ++K)
                {
                    if (FMath::Max3(FMath::Abs(I),FMath::Abs(J),FMath::Abs(K)) != 2) continue;
                    const FVector3f Axis{float(I),float(J),float(K)};
                    float Best = -MAX_flt;
                    FVector3f Point(0.f);
                    for (const auto& P : Corners)
                    {
                        const float Dot = Axis|P;
                        if (Dot > Best) { Best = Dot; Point = P; }
                    }
                    Points.AddUnique(FVector(Point-Center));
                }
    }
    if (Points.Num() < 3) return {};
    const FVector O = Points[0];
    FVector A(0.), B(0.);
    for (const auto& P : Points)
        if ((P-O).SizeSquared() > A.SizeSquared()) A = P-O;
    for (const auto& P : Points)
    {
        FVector N = (P-O)^A;
        if (N.SizeSquared() > B.SizeSquared()) B = N;
    }
    if (!B.Normalize(1.e-12)) return {};
    double Depth = 0.;
    for (const auto& P : Points) Depth = FMath::Max(Depth,FMath::Abs((P-O)|B));
    if (Depth < .12)
    {
        const int32 Num = Points.Num();
        for (int32 I = 0; I < Num; ++I)
        {
            const auto P = Points[I];
            Points[I] = P+B*.08;
            Points.Add(P-B*.08);
        }
    }
    return Points;
}

// Convex collision cannot represent the hollow mouth of a goblet or
// dish. Clip the final, already fractured triangles to non-overlapping
// wedges and height bands. Each resulting convex belongs to the original
// rigid body and keeps its exact cut-plane boundary.
int ClipHull(const FVector3f* In,int32 Count,FVector3f* Out,FVector3f Axis,float Distance)
{
    if (!Count) return 0;
    int32 Written=0;
    FVector3f A=In[Count-1];
    float DA=(A|Axis)-Distance;
    for (int32 I=0; I<Count; ++I)
    {
        const FVector3f B=In[I];
        const float DB=(B|Axis)-Distance;
        if ((DA>0.f && DB<0.f) || (DA<0.f && DB>0.f))
            Out[Written++]=FMath::Lerp(A,B,DA/(DA-DB));
        if (DB>=0.f) Out[Written++]=B;
        A=B;
        DA=DB;
    }
    return Written;
}

using FConvexes=TArray<TArray<FVector>>;

void VesselHulls(const FFragment& Part,FVector3f Center,const FBox3f& SourceBox,
                 bool bStem,bool bInverted,bool bFilled,FConvexes& Hulls)
{
    // The authored stemware and nested crockery are turned about Z.
    // Use the intact asset axis even for a shard off to one side.
    const FVector3f Origin=SourceBox.GetCenter();
    const float H=SourceBox.GetSize().Z;
    if (H<1.f) return;
    const FVector3f Up(0.f,0.f,bInverted?-1.f:1.f);
    const float Bottom=(Origin|Up)-H*.5f;
    constexpr int32 Sides=12;
    FVector3f Normals[Sides];
    for (int32 I=0; I<Sides; ++I)
    {
        const float Angle=2.f*UE_PI*I/Sides;
        Normals[I]=FVector3f(-FMath::Sin(Angle),FMath::Cos(Angle),0.f);
    }
    auto Band=[&](float Low,float High,bool bRing)
    {
        const int32 Count=bRing?Sides:1;
        TArray<FVector3f> Points[Sides];
        const float D0=Bottom+Low*H-.0001f*(Low==0.f);
        const float D1=Bottom+High*H+.0001f*(High==1.f);
        for (const auto& Face : Part.Faces)
        {
            FVector3f A[10]={Face.V[0].P,Face.V[1].P,Face.V[2].P},B[10],C[10];
            int32 N=ClipHull(A,3,B,Up,D0);
            N=ClipHull(B,N,A,-Up,-D1);
            if (N<3) continue;
            if (!bRing)
            {
                Points[0].Append(A,N);
                continue;
            }
            for (int32 I=0; I<Count; ++I)
            {
                const FVector3f Side=Normals[I], End=-Normals[(I+1)%Sides];
                int32 M=ClipHull(A,N,B,Side,Side|Origin);
                if (M<3) continue;
                M=ClipHull(B,M,C,End,End|Origin);
                if (M>=3) Points[I].Append(C,M);
            }
        }
        for (int32 I=0; I<Count; ++I)
        {
            if (Points[I].Num()<3) continue;
            auto Hull=MakeHull(Points[I],Center);
            if (Hull.Num()>=4) Hulls.Add(MoveTemp(Hull));
        }
    };
    if (bStem)
    {
        Band(0.f,.06f,false);  // broad foot
        Band(.06f,.44f,false); // stem
        // Split at the inside heel. A single convex from the foot of the
        // bowl to its widest section bridges the concave interior.
        // Keep a continuous central heel below the hollow. Twelve wedges
        // meeting on the exact axis can leave a ray-sized gap in Chaos.
        const float Heel=.469f;
        Band(.44f,Heel,false);
        Band(Heel,.51f,true);
        Band(.51f,.60f,true);
        Band(.60f,.80f,true);
        Band(.80f,1.f,true);
    }
    else if (bFilled)
    {
        // The bench water surface is a static part of the same shard.
        // Keep the meniscus and the empty taper above the fill separate.
        Band(0.f,.06f,false);
        Band(.06f,.387f,true);
        Band(.387f,1.f,true);
    }
    else
    {
        // The wide and deep dishes share a 5.9 mm interior bottom.
        const float Heel=FMath::Clamp(6.15f/H,.06f,.2f);
        Band(0.f,Heel,false);
        Band(Heel,.22f,true);
        Band(.22f,.50f,true);
        Band(.50f,1.f,true);
    }
}

FConvexes CollisionHulls(const FFragment& Part,FVector3f Center,const FBox3f& SourceBox,int32 Id)
{
    FConvexes Hulls;
    const bool bInverted=Id>=3701 && Id<=3707 && (Id&1);
    const bool bStem=(Id>=3692 && Id<=3699) || bInverted;
    const bool bCup=(Id>=2741 && Id<=2746);
    if (bStem || bCup || (Id>=4734 && Id<=4742))
        VesselHulls(Part,Center,SourceBox,bStem,bInverted,bCup,Hulls);
    if (Hulls.IsEmpty())
    {
        TArray<FVector3f> Points;
        Points.Reserve(Part.Faces.Num()*3);
        for (const auto& Face : Part.Faces)
            for (const auto& V : Face.V) Points.Add(V.P);
        auto Hull=MakeHull(Points,Center);
        if (Hull.Num()>=4) Hulls.Add(MoveTemp(Hull));
    }
    return Hulls;
}

FProcMeshVertex RenderVertex(const FVertex& V, FVector3f Center)
{
    FProcMeshVertex Result;
    Result.Position = FVector(V.P-Center);
    const FVector Normal = FVector(V.N).GetSafeNormal(1.e-12, FVector::UpVector);
    FVector Tangent(V.T);
    Tangent -= Normal * (Normal|Tangent);
    if (!Tangent.Normalize())
    {
        FVector Other;
        Normal.FindBestAxisVectors(Tangent,Other);
    }
    Result.Normal = Normal;
    Result.Tangent = FProcMeshTangent(Tangent, V.Flip != 0);
    Result.Color = V.Color;
    Result.UV0 = FVector2D(V.UV[0]);
    Result.UV1 = FVector2D(V.UV[1]);
    Result.UV2 = FVector2D(V.UV[2]);
    Result.UV3 = FVector2D(V.UV[3]);
    return Result;
}

bool BuildBody(AActor& Owner, UStaticMeshComponent& Component, const FFragment& Part, int32 MainSlot,
               int32 Finish, int32 Id, const FBox3f& SourceBox, FBody& Body)
{
    const FVector3f Center = Part.Bounds.GetCenter();
    const auto Hulls = CollisionHulls(Part,Center,SourceBox,Id);
    if (Hulls.IsEmpty()) return false;
    TMap<int32,FProcMeshSection> Sections;
    for (const auto& Face : Part.Faces)
    {
        if (Face.Slot == INDEX_NONE) ++Body.Cuts;
        else ++Body.Exterior;
        FProcMeshSection& Section = Sections.FindOrAdd(Face.Slot);
        for (const auto& V : Face.V)
        {
            const FProcMeshVertex Corner = RenderVertex(V,Center);
            Section.SectionLocalBox += Corner.Position;
            Section.ProcIndexBuffer.Add(Section.ProcVertexBuffer.Add(Corner));
        }
    }
    auto* Mesh = NewObject<UProceduralMeshComponent>(&Owner, NAME_None, RF_Transient);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->bUseComplexAsSimpleCollision = false;
    Mesh->bUseAsyncCooking = false;
    int32 Section = 0;
    for (const auto& Pair : Sections)
    {
        UMaterialInterface* Material = Component.GetMaterial(Pair.Key == INDEX_NONE ? MainSlot : Pair.Key);
        if (Pair.Key == INDEX_NONE && (Finish >= 14 || (Finish >= 7 && Finish <= 10)))
        {
            // A cut edge must never project arbitrary atlas cells or glow.
            if (UMaterialInterface* Core = LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/HouseRunner/Materials/MI_Room_00.MI_Room_00"))) Material = Core;
        }
        Mesh->SetProcMeshSection(Section,Pair.Value);
        Mesh->SetMaterial(Section++,Material);
    }
    FTransform Transform = Component.GetComponentTransform();
    Transform.SetLocation(Transform.TransformPosition(FVector(Center)));
    Mesh->SetWorldTransform(Transform);
    Mesh->SetCollisionConvexMeshes(Hulls);
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Mesh->SetCollisionObjectType(ECC_PhysicsBody);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    Mesh->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
    const FFinish Response = Properties(Finish);
    UPhysicalMaterial* Phys = NewObject<UPhysicalMaterial>(Mesh, NAME_None, RF_Transient);
    Phys->Density = Response.Density;
    Phys->Friction = Response.Friction;
    Phys->StaticFriction = Response.Friction*1.18f;
    Phys->Restitution = Response.Bounce;
    Phys->RaiseMassToPower = 1.f;
    Mesh->SetPhysMaterialOverride(Phys);
    // A source metre spans 1000 UE units. Correct the cubed 10:1 scale for
    // body mass while keeping the geometry at the enlarged gameplay scale.
    Mesh->SetMassScale(NAME_None,.001f);
    Mesh->SetLinearDamping(Response.LinearDrag);
    Mesh->SetAngularDamping(Response.AngularDrag);
    Mesh->RegisterComponent();
    Mesh->SetUseCCD(true);
    Mesh->SetSimulatePhysics(true);
    if (!Mesh->IsSimulatingPhysics())
    {
        Mesh->DestroyComponent();
        return false;
    }
    Body.Mesh = Mesh;
    Body.Finish = Finish;
    Body.ExteriorArea = Part.Exterior;
    Body.ImpulseScale = Response.Impulse;
    return true;
}
}

#if WITH_DEV_AUTOMATION_TESTS
bool ValidateCapGeometry(double& AreaLeft,double& AreaRight)
{
    // Exercise four disconnected boundary curves, a solid inside a hole,
    // arbitrary source winding, a tilted cutting plane and an open edge.
    const FCut Cut(FColor::White,FVector3f(1.f,2.f,3.f).GetSafeNormal());
    auto OnPlane=[&](float U,float V){return Cut.U*U+Cut.V*V+Cut.N*3.5f;};
    TArray<FEdge> Edges;
    auto Rectangle=[&](float X,float Y,float W,float H)
    {
        FVector3f P[4] = {OnPlane(X,Y),OnPlane(X+W,Y),OnPlane(X+W,Y+H),OnPlane(X,Y+H)};
        Edges.Add({P[1],P[0]});
        Edges.Add({P[2],P[3]});
        Edges.Add({P[2],P[1]});
        Edges.Add({P[3],P[0]});
    };
    Rectangle(-4,-4,8,8);
    Rectangle(-1,-1,2,2);
    Rectangle(-10,-10,20,20);
    Rectangle(15,5,3,3);
    Edges.Add({OnPlane(13,3),OnPlane(17,1)});
    FFragment A,B;
    Cap(Edges,Cut,A,B);
    auto Covers=[&](const FFace& Face,float X,float Y)
    {
        const auto P=OnPlane(X,Y);
        float Low=MAX_flt,High=-MAX_flt;
        for (int32 I=0; I<3; ++I)
        {
            const auto Edge=Face.V[(I+1)%3].P-Face.V[I].P;
            const float D=(Edge^(P-Face.V[I].P))|Cut.N;
            Low=FMath::Min(Low,D);
            High=FMath::Max(High,D);
        }
        return Low>=-.00002f || High<=.00002f;
    };
    auto Measure=[&](const FFragment& Part,float Sign,double& Area)
    {
        bool bCore=false,bIsland=false,bRemote=false;
        Area=0.;
        for (const auto& Face : Part.Faces)
        {
            if (Face.Area()<1.e-5) continue;
            Area+=Face.Area();
            if ((Face.V[0].N|Cut.N)*Sign<.999f) return false;
            if (Covers(Face,2.f,.7f) || Covers(Face,-3.f,-.7f) || Covers(Face,12.f,3.f)) return false;
            bCore|=Covers(Face,8.f,3.f);
            bIsland|=Covers(Face,.3f,.1f);
            bRemote|=Covers(Face,16.f,6.f);
        }
        // 20*20 - 8*8 + 2*2 + 3*3 = 349 square UE units.
        return bCore && bIsland && bRemote && FMath::Abs(Area-349.)<.005;
    };
    const bool bLeft=Measure(A,1.f,AreaLeft);
    const bool bRight=Measure(B,-1.f,AreaRight);
    return bLeft && bRight;
}
#endif

bool FBank::Read(int32 Id, UStaticMesh* Mesh, FSurface& Surface)
{
#if WITH_EDITOR
    // Live edits should be reflected immediately in play, even before export.
    if (!FParse::Param(FCommandLine::Get(), TEXT("RunnerFractureBank")) && GIsEditor)
        return Surface.ReadLOD(Mesh);
#endif
    if (!bTried)
    {
        bTried = true;
        Reader.Reset(IFileManager::Get().CreateFileReader(*FilePath(), FILEREAD_Silent));
        uint32 Magic = 0;
        if (Reader && Reader->TotalSize() > int64(sizeof(Magic) + PieceCount*sizeof(FRecord)))
        {
            *Reader << Magic;
            if (Magic == Version)
            {
                Index.SetNum(PieceCount);
                Reader->Serialize(Index.GetData(), Index.Num()*sizeof(FRecord));
            }
        }
        UE_LOG(LogTemp, Display, TEXT("HouseRunner fracture bank: %d indexed surfaces"), Index.Num());
    }
    if (Index.IsValidIndex(Id) && !Reader->IsError())
    {
        const auto& Entry = Index[Id];
        const int64 Bytes = int64(Entry.VertexCount)*int64(sizeof(FVertex)) +
            int64(Entry.IndexCount)*int64(sizeof(int32)) + int64(Entry.SectionCount)*int64(sizeof(FSection));
        if (Entry.Asset == FCrc::StrCrc32(*Mesh->GetPathName()) && Entry.VertexCount > 0 &&
            Entry.IndexCount > 0 && Entry.SectionCount > 0 && Bytes < 512ll*1024*1024 &&
            Entry.Offset >= int64(sizeof(Version)+PieceCount*sizeof(FRecord)) &&
            Entry.Offset <= Reader->TotalSize()-Bytes)
        {
            Surface.Vertices.SetNumUninitialized(Entry.VertexCount);
            Surface.Indices.SetNumUninitialized(Entry.IndexCount);
            Surface.Sections.SetNumUninitialized(Entry.SectionCount);
            Reader->Seek(Entry.Offset);
            Surface.Transfer(*Reader);
            if (!Reader->IsError() && Surface.Checksum()==Entry.CRC && Surface.Valid(Mesh)) return true;
        }
    }
#if WITH_EDITOR
    if (!FParse::Param(FCommandLine::Get(), TEXT("RunnerFractureBank"))) return Surface.ReadLOD(Mesh);
#endif
    return false;
}

bool FBank::Break(UStaticMeshComponent& Component, AActor& Owner, int32 Id, int32 Count,
                  FVector WorldImpact, TArray<FBody>& Bodies)
{
    UStaticMesh* Mesh = Component.GetStaticMesh();
    FSurface Surface;
    if (!Mesh || Count < 1 || !Read(Id, Mesh, Surface))
    {
        UE_LOG(LogTemp, Display, TEXT("Fracture %d: source unavailable or invalid, %d vertices, %d indices, %d sections"),
            Id, Surface.Vertices.Num(),Surface.Indices.Num(),Surface.Sections.Num());
        return false;
    }
    FFragment Source;
    double MaxArea = 0.;
    int32 MainSlot = INDEX_NONE;
    FLinearColor Pigment(0.f,0.f,0.f,0.f);
    Source.Faces.Reserve(Surface.Indices.Num()/3);
    for (const auto& Section : Surface.Sections)
    {
        const double FirstArea = Source.Exterior;
        FLinearColor Color(0.f,0.f,0.f,0.f);
        for (int32 I = Section.First; I < Section.First + Section.Count; I += 3)
        {
            FFace Face;
            Face.Slot = Section.Slot;
            for (int32 K=0; K<3; ++K) Face.V[K] = Surface.Vertices[Surface.Indices[I+K]];
            const float Weight = float(Face.Area()/3.);
            for (const auto& V : Face.V) Color += V.Color.ReinterpretAsLinear()*Weight;
            Source.Append(Face);
        }
        const double Area = Source.Exterior - FirstArea;
        if (Area > MaxArea)
        {
            Pigment = Color / float(Area);
            MainSlot = Section.Slot;
            MaxArea = Area;
        }
    }
    if (MainSlot == INDEX_NONE) return false;
    const double SourceArea = Source.Exterior;
    const FString Label = Mesh->GetStaticMaterials()[MainSlot].MaterialSlotName.ToString();
    const int32 Finish = Label.StartsWith(TEXT("Finish_")) ? FCString::Atoi(*Label+7) : 0;
    const FLinearColor Core = (Finish == 3 ? FLinearColor(1.23f,1.12f,.89f) :
        Finish == 6 ? FLinearColor(.89f,.99f,1.06f) : FLinearColor(.79f,.76f,.72f)) * Pigment;
    const FColor Tint = Core.ToFColor(false);
    SealPanel(Source,Tint);
    BackSingleSheet(Source,Tint,Finish);
    const FVector3f Impact(Component.GetComponentTransform().InverseTransformPosition(WorldImpact));
    FRandomStream Random(Id * 65537 + 314159);
    TArray<FFragment> Chunks;
    const FBox3f SourceBox=Source.Bounds;
    Partition(MoveTemp(Source),Count,Impact,Finish,Tint,Random,Chunks);
    for (const auto& Chunk : Chunks)
    {
        FBody Body;
        Body.SourceArea = SourceArea;
        if (BuildBody(Owner,Component,Chunk,MainSlot,Finish,Id,SourceBox,Body)) Bodies.Add(Body);
        else
        {
            UE_LOG(LogTemp, Display, TEXT("Fracture %d: body construction failed with %d triangles"),
                Id,Chunk.Faces.Num());
            for (const auto& Added : Bodies) Added.Mesh->DestroyComponent();
            Bodies.Reset();
            return false;
        }
    }
    return !Bodies.IsEmpty();
}
}
