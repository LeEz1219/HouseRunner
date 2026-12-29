#include "Needle.inl"
#include "ChairCoat.inl"
#include "SofaCoat.inl"
#include "SofaKnit.inl"
#include "RailJersey.inl"
#include "Scarf.inl"

// Partition one continuous pattern across the same breakable mesh assets.
// Keep original local pivots. Splits follow the widest spread of the original
// piece centres and assign intact triangles, including both faces of each seam.
struct Wardrobe {
    TMap<int,TArray<Needle::ClothTri>> Parts;
    static bool Garment(int G){
        return G==445||G==70||G==446||G==65||G==64||G==68||G==902;
    }
    void Divide(TArray<Item> Sites,Needle::ClothTri* P,int Count){
        if(Sites.Num()==1){
            Parts.Add(Sites[0].Index).Append(P,Count);
            return;
        }
        FBox Centers(ForceInit);
        for(auto& S:Sites) Centers+=S.Center;
        FVector Span=Centers.GetSize();
        int Axis=Span.X>Span.Y?0:1;
        if(Span.Z>Span[Axis])Axis=2;
        Sites.Sort([&](const Item& A,const Item& B){return A.Center[Axis]<B.Center[Axis];});
        int Cut=1;double Best=-1;
        for(int J=1;J<Sites.Num();++J){
            double D=Sites[J].Center[Axis]-Sites[J-1].Center[Axis];
            if(D>Best){Cut=J;Best=D;}
        }
        float M=float(.5*(Sites[Cut-1].Center[Axis]+Sites[Cut].Center[Axis]));
        int A=0,B=Count;
        while(A<B){
            if(P[A].Middle()[Axis]<M)++A;
            else Swap(P[A],P[--B]);
        }
        int Min=FMath::Min(180,Count/(2*Sites.Num()));
        if(A<Cut*Min||Count-A<(Sites.Num()-Cut)*Min){
            TArrayView<Needle::ClothTri> Slice(P,Count);
            Slice.Sort([&](const Needle::ClothTri& L,const Needle::ClothTri& R){return L.Middle()[Axis]<R.Middle()[Axis];});
            A=FMath::Clamp(A,Cut*Min,Count-(Sites.Num()-Cut)*Min);
        }
        TArray<Item> Left;Left.Append(Sites.GetData(),Cut);
        Sites.RemoveAt(0,Cut);
        Divide(MoveTemp(Left),P,A);Divide(MoveTemp(Sites),P+A,Count-A);
    }
    void Sew(int G,const TArray<Item>& Sites){
        Needle N;
        if(G==446)ChairCoat(N);
        else if(G==65)SofaCoat(N);
        else if(G==445)RailJersey(N);
        else if(G==70)Scarf(N);
        else SofaKnit(N,G);
        if(N.Faces.Num()<Sites.Num()*100)throw std::runtime_error("Garment pattern incomplete");
        Divide(Sites,N.Faces.GetData(),N.Faces.Num());
    }
};
