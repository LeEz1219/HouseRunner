// Inspect LOD 0 sources in placement coordinates. No edits, component sweeps,
// fallback hulls, Nanite simplification or runtime collision channels involved.
namespace ClothingAudit
{
struct Face
{
    V3 P[3];
    FBox3f Box{ForceInit};
    int Piece=0;
    int Index=0;
    V3 Center() const {return (P[0]+P[1]+P[2])/3.f;}
};

struct Branch
{
    FBox3f Box{ForceInit};
    int Lo=0,Hi=0,Left=-1,Right=-1;
};

struct Surface
{
    TArray<Face> Faces;
    TArray<Branch> Tree;

    void Read(const Item& PartInfo)
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(PartInfo.Path+TEXT(".")+PartInfo.Name));
        if(!Mesh)throw std::runtime_error("Missing static mesh in clothing contact audit");
        const FMeshDescription* Source=Mesh->GetMeshDescription(0);
        if(!Source)throw std::runtime_error("Missing LOD 0 mesh description in clothing contact audit");
        const V3 Pivot(PartInfo.Center);
        for(const FTriangleID Triangle:Source->Triangles().GetElementIDs()){
            const auto Vertices=Source->GetTriangleVertices(Triangle);
            Face F;
            F.Piece=PartInfo.Index;
            F.Index=Triangle.GetValue();
            for(int K=0;K<3;K++){
                F.P[K]=Pivot+Source->GetVertexPosition(Vertices[K]);
                F.Box+=F.P[K];
            }
            if(((F.P[1]-F.P[0])^(F.P[2]-F.P[0])).SizeSquared()>1.e-12f)
                Faces.Add(F);
        }
    }

    // Partition triangle centroids along the longest axis, with a bounded
    // fallback for narrow, coincident slivers at piping and rolled hems.
    int Build(int Lo,int Hi)
    {
        const int Index=Tree.AddDefaulted();
        Branch Node;
        Node.Lo=Lo; Node.Hi=Hi;
        for(int I=Lo;I<Hi;I++)Node.Box+=Faces[I].Box;
        if(Hi-Lo>8){
            const V3 Size=Node.Box.GetSize();
            const int Axis=Size.X>Size.Y?(Size.X>Size.Z?0:2):(Size.Y>Size.Z?1:2);
            const float Pivot=Node.Box.GetCenter()[Axis];
            int Mid=Lo;
            for(int I=Lo;I<Hi;I++)if(Faces[I].Box.GetCenter()[Axis]<Pivot){
                if(I!=Mid)Faces.Swap(I,Mid);
                ++Mid;
            }
            if(FMath::Min(Mid-Lo,Hi-Mid)<=(Hi-Lo)/32)Mid=(Lo+Hi)/2;
            Node.Left=Build(Lo,Mid); Node.Right=Build(Mid,Hi);
        }
        Tree[Index]=Node;
        return Index;
    }

    // Test both half-lines through the sample. A closed solid must give odd
    // parity in both directions. The two-of-three vote mitigates edge hits
    // and small gaps. This is not a signed-distance proof for open meshes.
    void Parity(int Index,const V3& Sample,int Axis,int& Plus,int& Minus) const
    {
        const Branch& B=Tree[Index];
        const int U=(Axis+1)%3,V=(Axis+2)%3;
        if(Sample[U]<B.Box.Min[U]||Sample[U]>B.Box.Max[U]||
           Sample[V]<B.Box.Min[V]||Sample[V]>B.Box.Max[V])return;
        if(B.Left>=0){
            Parity(B.Left,Sample,Axis,Plus,Minus);
            Parity(B.Right,Sample,Axis,Plus,Minus);
            return;
        }
        for(int I=B.Lo;I<B.Hi;I++){
            const Face& F=Faces[I];
            const V3 A=F.P[0],D=F.P[1]-A,E=F.P[2]-A,P=Sample-A;
            const double Det=double(D[U])*E[V]-double(D[V])*E[U];
            if(FMath::Abs(Det)<1.e-10)continue;
            const double S=(double(P[U])*E[V]-double(P[V])*E[U])/Det;
            const double T=(double(D[U])*P[V]-double(D[V])*P[U])/Det;
            if(S<0||T<0||S+T>1)continue;
            if(S*D[Axis]+T*E[Axis]>P[Axis])++Plus;
            else ++Minus;
        }
    }

    bool Inside(const V3& Sample) const
    {
        int Votes=0;
        for(int Axis=0;Axis<3;++Axis){
            int Plus=0,Minus=0;
            Parity(0,Sample,Axis,Plus,Minus);
            Votes+=(Plus&Minus&1);
            if(Axis==1&&Votes!=1)break;
        }
        return Votes>=2;
    }

    void Nearest(int Index,const V3& Sample,float& Best) const
    {
        const Branch& B=Tree[Index];
        if(B.Box.ComputeSquaredDistanceToPoint(Sample)>=Best)return;
        if(B.Left>=0){
            const bool LeftFirst=Tree[B.Left].Box.ComputeSquaredDistanceToPoint(Sample)<
                                 Tree[B.Right].Box.ComputeSquaredDistanceToPoint(Sample);
            Nearest(LeftFirst?B.Left:B.Right,Sample,Best);
            Nearest(LeftFirst?B.Right:B.Left,Sample,Best);
            return;
        }
        const FVector P(Sample);
        for(int I=B.Lo;I<B.Hi;I++){
            const Face& F=Faces[I];
            const FVector Q=FMath::ClosestPointOnTriangleToPoint(P,FVector(F.P[0]),FVector(F.P[1]),FVector(F.P[2]));
            Best=FMath::Min(Best,float((P-Q).SizeSquared()));
        }
    }
};

// Strict segment versus triangle-interior crossing. Ignore coplanar overlap,
// tangencies and exact shared boundary contacts. Use doubles for thin seams.
inline bool Crossings(const Face& From,const Face& To,FBox3f& Bounds)
{
    const FVector A(To.P[0]),D=FVector(To.P[1])-A,E=FVector(To.P[2])-A;
    const FVector Normal=D^E;
    const double Eps=Normal.Size()*1.e-6;
    bool Any=false;
    for(int K=0;K<3;++K){
        const FVector P(From.P[K]),Q(From.P[(K+1)%3]);
        const double Start=(P-A)|Normal, End=(Q-A)|Normal;
        if(!((Start>Eps&&End<-Eps)||(Start<-Eps&&End>Eps)))continue;
        const FVector Hit=P+(Q-P)*(Start/(Start-End));
        const FVector R=Hit-A;
        const double Limit=Normal.SizeSquared();
        const double S=(R^E)|Normal,T=(D^R)|Normal;
        if(S<=0||T<=0||S+T>=Limit)continue;
        Bounds+=V3(Hit);
        Any=true;
    }
    return Any;
}

struct ContactZone
{
    FBox3f Bounds{ForceInit};
    int Count=0;
    int PieceA=0,PieceB=0,ExampleA=0,ExampleB=0;
    V3 Example=V3::ZeroVector;
    void Record(const Face& A,const Face& B,const FBox3f& Box)
    {
        if(!Count){
            PieceA=A.Piece; PieceB=B.Piece; ExampleA=A.Index; ExampleB=B.Index;
            Example=Box.GetCenter();
        }
        Count++;
        Bounds+=Box;
    }
};

struct Results
{
    TMap<int64,ContactZone> Pairs;
    ContactZone Summary;
    int InsideCount=0,Tested=0,DeepestPiece=-1;
    float MaximumSquared=0;
    float NearestSquared=40.f*40.f;
    V3 Deepest=V3::ZeroVector;
    void Trace(const Face& A,const Surface& Target,int Node)
    {
        const Branch& B=Target.Tree[Node];
        if(!A.Box.Intersect(B.Box))return;
        if(B.Left>=0){
            Trace(A,Target,B.Left); Trace(A,Target,B.Right);
            return;
        }
        for(int I=B.Lo;I<B.Hi;I++){
            const Face& Other=Target.Faces[I];
            if(!A.Box.Intersect(Other.Box))continue;
            FBox3f Box(ForceInit);
            bool Hit=Crossings(A,Other,Box);
            Hit|=Crossings(Other,A,Box);
            if(!Hit)continue;
            Summary.Record(A,Other,Box);
            Pairs.FindOrAdd((int64(A.Piece)<<32)+Other.Piece).Record(A,Other,Box);
        }
    }
    void Evaluate(const Surface& Source,const Surface& Target,bool SampleDepth)
    {
        const FBox3f& Box=Target.Tree[0].Box;
        for(const Face& A:Source.Faces){
            // Track a sampled clearance even when there is no overlap.
            const V3 Center=A.Center();
            if(NearestSquared>0 && Box.ComputeSquaredDistanceToPoint(Center)<NearestSquared)
                Target.Nearest(0,Center,NearestSquared);
            if(!A.Box.Intersect(Box))continue;
            Trace(A,Target,0);
            if(!SampleDepth)continue;
            if(!Box.IsInside(Center))continue;
            Tested++;
            if(!Target.Inside(Center))continue;
            InsideCount++;
            float Best=TNumericLimits<float>::Max();
            Target.Nearest(0,Center,Best);
            if(Best>MaximumSquared){
                MaximumSquared=Best;
                Deepest=Center;
                DeepestPiece=A.Piece;
            }
        }
    }
};

inline FString Triple(const V3& P)
{
    return FString::Printf(TEXT("%.4f,%.4f,%.4f"),P.X,P.Y,P.Z);
}
inline FString Extent(const ContactZone& Z)
{
    return Z.Count ? Triple(Z.Bounds.Min)+TEXT(",")+Triple(Z.Bounds.Max) : TEXT(",,,,,");
}
} // ClothingAudit

inline void InspectGarmentContacts(const TArray<Item>& Data,const TArray<Item>& Pads)
{
    using namespace ClothingAudit;
    struct Comparison {int A,B; bool Layers;};
    TArray<Comparison> Work;
    TMap<int,Surface> Assets;
    auto Compare=[&](int A,int B,bool Layers=false){
        Assets.FindOrAdd(A); Assets.FindOrAdd(B);
        Work.Add(Comparison{A,B,Layers});
    };
    for(int B=51;B<=62;++B)Compare(65,B);
    Compare(65,69); Compare(65,63);
    for(int A:{64,68,902}){
        Compare(A,65,true);
        for(int B=51;B<=63;++B)Compare(A,B);
        for(int B:{69,901,903,908})Compare(A,B);
    }
    for(int B:{442,434})Compare(Underthings::Bra,B);
    for(int B:{443,434,456,457})Compare(Underthings::Briefs,B);
    Compare(64,68,true); Compare(64,902,true); Compare(68,902,true);

    for(const Item& PartInfo:Data)
        if(auto* S=Assets.Find(PartInfo.Group))S->Read(PartInfo);
    for(const Item& Pad:Pads){
        Surface& S=Assets.FindChecked(Pad.Group);
        S.Read(Pad);
        FBox3f Bounds(ForceInit);
        for(const Face& F:S.Faces)Bounds+=F.Box;
        const float Gap=Bounds.Min.Z-float(Pad.Center.Z);
        UE_LOG(LogTemp,Display,TEXT("%s min/max %s / %s, seat clearance %.3f cm"),*Pad.Name,
               *Triple(Bounds.Min),*Triple(Bounds.Max),Gap);
        if(Gap<-.001f||Gap>.5f)throw std::runtime_error("Check seat contact");
    }
    for(auto& Entry:Assets){
        Surface& S=Entry.Value;
        if(S.Faces.IsEmpty())throw std::runtime_error("Empty group in clothing contact audit");
        S.Build(0,S.Faces.Num());
    }

    FString Report=TEXT("groupA,groupB,kind,crossingTrianglePairs,piecePairs,minX,minY,minZ,maxX,maxY,maxZ,centroidsTested,insideEstimate,maxSampledDepthCm,deepestPieceA,deepestX,deepestY,deepestZ\n");
    FString Zones=TEXT("groupA,groupB,pieceA,pieceB,crossingTrianglePairs,minX,minY,minZ,maxX,maxY,maxZ,exampleTriangleA,exampleTriangleB,exampleX,exampleY,exampleZ\n");
    FString Gaps=TEXT("groupA,groupB,nearestSampleCm\n");
    int Total=0;
    for(const Comparison& Job:Work){
        Results R;
        R.Evaluate(Assets.FindChecked(Job.A),Assets.FindChecked(Job.B),!Job.Layers);
        if(R.NearestSquared<40.f*40.f)
            Gaps+=FString::Printf(TEXT("%d,%d,%.4f\n"),Job.A,Job.B,FMath::Sqrt(R.NearestSquared));
        const float Depth=FMath::Sqrt(R.MaximumSquared);
        const TCHAR* Kind=Job.Layers?TEXT("layers"):TEXT("furniture");
        Report+=FString::Printf(TEXT("%d,%d,%s,%d,%d,%s,"),Job.A,Job.B,Kind,R.Summary.Count,R.Pairs.Num(),*Extent(R.Summary));
        if(Job.Layers)Report+=TEXT(",,,,,,\n");
        else{
            Report+=FString::Printf(TEXT("%d,%d,%.4f,"),R.Tested,R.InsideCount,Depth);
            if(R.DeepestPiece>=0)Report+=FString::Printf(TEXT("%d,%s\n"),R.DeepestPiece,*Triple(R.Deepest));
            else Report+=TEXT(",,,\n");
        }
        for(const auto& Entry:R.Pairs){
            const ContactZone& Z=Entry.Value;
            Zones+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%s,%d,%d,%s\n"),
                Job.A,Job.B,Z.PieceA,Z.PieceB,Z.Count,*Extent(Z),Z.ExampleA,Z.ExampleB,*Triple(Z.Example));
        }
        Total+=R.Summary.Count;
        if(R.Summary.Count||R.InsideCount){
            UE_LOG(LogTemp,Display,TEXT("Garment %d vs %d (%s), %d crossing face pairs in %d piece pairs, bounds %s"),
                Job.A,Job.B,Kind,R.Summary.Count,R.Pairs.Num(),*Extent(R.Summary));
            if(R.InsideCount)UE_LOG(LogTemp,Display,TEXT("  Inside centroid estimate %d/%d, max sampled %.3f cm at %s piece %d"),
                R.InsideCount,R.Tested,Depth,*Triple(R.Deepest),R.DeepestPiece);
        }
    }
    const FString Folder=FPaths::ProjectDir()/TEXT("Verification/Clothing");
    IFileManager::Get().MakeDirectory(*Folder,true);
    const FString Method=TEXT("LOD 0 mesh descriptions placed at Item.Center. Coordinates and lengths use UE centimetres.\n")
        TEXT("1201 = bra on 2290, 1202 = briefs on 2317. Clearances.csv records the closest A triangle centroid to B for distances below 40 cm, not exact closest points.\n")
        TEXT("Contacts.csv includes all requested comparisons, including zeroes. ContactZones.csv gives world bounds by piece pair and a sample triangle pair.\n")
        TEXT("Counts are intersecting triangle pairs. Strict edge/face crossings exclude coplanar overlap, touches and crossings through exact vertices.\n")
        TEXT("Centroids of garment triangles inside the furniture AABB are sampled. Two of three axes must have odd crossing counts in both directions.\n")
        TEXT("Depth is the greatest sampled inside distance to the nearest triangle of group B, not a continuous maximum. Open, overlapping or double surfaces can defeat parity.\n")
        TEXT("Inter-garment layers are checked only for crossings. Counts do not distinguish visible clipping from hidden joins or folds.\n");
    if(!FFileHelper::SaveStringToFile(Report,*(Folder/TEXT("Contacts.csv")))||
       !FFileHelper::SaveStringToFile(Gaps,*(Folder/TEXT("Clearances.csv")))||
       !FFileHelper::SaveStringToFile(Zones,*(Folder/TEXT("ContactZones.csv")))||
       !FFileHelper::SaveStringToFile(Method,*(Folder/TEXT("ContactMethod.txt"))))
        throw std::runtime_error("Could not save clothing contact reports");
    UE_LOG(LogTemp,Display,TEXT("Garment intersection audit: %d group pairs, %d crossing triangle pairs. See Verification/Clothing."),Work.Num(),Total);
}
