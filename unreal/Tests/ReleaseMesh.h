// Геометрия P35M и стенд wall70 для DebrisBody и ReleaseFleet.
// В массивах Loose и Body номера файлов, а не индексы Rack.
#pragma once
#include "DebrisFixture.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ReleaseMesh
{
using namespace DebrisFixture;
using PosadkaDamage::Point;
using Triangle=std::array<unsigned,3>;
constexpr int Loose[]={1,2,5,6,7};
constexpr int Body[]={0,4,8,9,3,10,11,12,13,14};

struct Box
{
    Point Lo,Hi;
    void Add(Point V)
    {
        Lo={std::min(Lo.X,V.X),std::min(Lo.Y,V.Y),std::min(Lo.Z,V.Z)};
        Hi={std::max(Hi.X,V.X),std::max(Hi.Y,V.Y),std::max(Hi.Z,V.Z)};
    }
    bool Overlaps(const Box& B) const
    {
        return Lo.X<B.Hi.X && Hi.X>B.Lo.X && Lo.Y<B.Hi.Y && Hi.Y>B.Lo.Y && Lo.Z<B.Hi.Z && Hi.Z>B.Lo.Z;
    }
};

// Открытый отрезок и обе группы рёбер, как в HoodClearance. Касание в
// вершине и наложение в одной плоскости не считаем сквозным проходом.
struct Face
{
    Point A,B,C;
    bool Cuts(Point P,Point Q) const
    {
        const auto D=Q-P,E=B-A,F=C-A,H=D.Cross(F);
        const double Den=E.Dot(H);
        if (std::abs(Den)<1.e-10) return false;
        const auto T=P-A,K=T.Cross(E);
        const double U=T.Dot(H)/Den,V=D.Dot(K)/Den,L=F.Dot(K)/Den;
        return U>=0. && V>=0. && U+V<=1. && L>0. && L<1.;
    }
    bool Crosses(const Face& R) const
    {
        return Cuts(R.A,R.B) || Cuts(R.B,R.C) || Cuts(R.C,R.A) ||
               R.Cuts(A,B) || R.Cuts(B,C) || R.Cuts(C,A);
    }
};

struct Node
{
    unsigned Begin,End,Left=0,Right=0;
    Box Bounds{};
};

struct PanelMesh
{
    std::vector<Point> Rest,Now;
    std::vector<Triangle> Faces;
    std::vector<Node> Tree;
    std::vector<Box> Bounds;
    int Mode=0;

    // Порядок треугольников внутри дерева определяем один раз до удара.
    // Узкие короба пересчитываем после WPO и поворота в каждом кадре.
    unsigned Split(unsigned Begin,unsigned End)
    {
        const unsigned Index=unsigned(Tree.size());
        Tree.push_back({Begin,End});
        if (End-Begin<=8) return Index;
        const auto Center=[&](Triangle T){return Rest[T[0]]+Rest[T[1]]+Rest[T[2]];};
        const auto P=Center(Faces[Begin]);
        Box B{P,P};
        for (unsigned I=Begin+1;I<End;++I) B.Add(Center(Faces[I]));
        const auto D=B.Hi-B.Lo;
        const auto Axis=[&](Point V){return D.X>=D.Y && D.X>=D.Z ? V.X : D.Y>=D.Z ? V.Y : V.Z;};
        const auto Mid=(Begin+End)/2;
        std::nth_element(Faces.begin()+Begin,Faces.begin()+Mid,Faces.begin()+End,
            [&](Triangle A,Triangle C){return Axis(Center(A))<Axis(Center(C));});
        const auto Left=Split(Begin,Mid),Right=Split(Mid,End);
        Tree[Index].Left=Left;
        Tree[Index].Right=Right;
        return Index;
    }
    void Load(const fs::path& Path)
    {
        const auto Bytes=Read(Path);
        std::vector<PosadkaBake::FSection> Sections;
        if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(Error);
        for (const auto& S:Sections)
        {
            const unsigned Offset=unsigned(Rest.size());
            for (unsigned I=0;I<S.NumVertices;++I)
            {
                const auto V=S.Vertex(I);
                Rest.push_back({V.Position[0],V.Position[1],V.Position[2]});
            }
            for (unsigned I=0;I<S.NumIndices;I+=3)
                Faces.push_back({Offset+S.IndexAt(I),Offset+S.IndexAt(I+1),Offset+S.IndexAt(I+2)});
        }
        if (Faces.empty()) throw std::runtime_error("empty mesh");
        Split(0,unsigned(Faces.size()));
        Bounds.resize(Faces.size());
        Now.resize(Rest.size());
    }

    void Update(const Field* Grid,const Pose& T)
    {
        Mode=T.Mode;
        const Point Origin{100.*T.Origin.Z,-100.*T.Origin.X,100.*T.Origin.Y};
        for (std::size_t J=0;J<Rest.size();++J)
        {
            const Point P=Grid ? Rest[J]+Grid->At(Rest[J]) : Rest[J];
            const auto Q=T.Apply({-P.Y,P.Z,P.X});
            const auto V=Origin+Point{Q.Z,-Q.X,Q.Y};
            if (!std::isfinite(V.Dot(V))) throw std::runtime_error("nonfinite panel");
            Now[J]={float(V.X),float(V.Y),float(V.Z)};
        }
        for (std::size_t J=0;J<Faces.size();++J)
        {
            const auto [A,B,C]=Faces[J];
            Box R{Now[A],Now[A]};
            R.Add(Now[B]); R.Add(Now[C]);
            Bounds[J]=R;
        }
        for (auto It=Tree.rbegin();It!=Tree.rend();++It)
        {
            if (It->Left)
            {
                It->Bounds=Tree[It->Left].Bounds;
                It->Bounds.Add(Tree[It->Right].Bounds.Lo);
                It->Bounds.Add(Tree[It->Right].Bounds.Hi);
            }
            else
            {
                It->Bounds=Bounds[It->Begin];
                for (unsigned J=It->Begin+1;J<It->End;++J)
                {
                    It->Bounds.Add(Bounds[J].Lo);
                    It->Bounds.Add(Bounds[J].Hi);
                }
            }
        }
    }
    Face Get(unsigned I) const
    {
        const auto [A,B,C]=Faces[I];
        return {Now[A],Now[B],Now[C]};
    }
    unsigned Count(const PanelMesh& Other,unsigned I=0,unsigned J=0) const
    {
        const auto& A=Tree[I];
        const auto& B=Other.Tree[J];
        if (!A.Bounds.Overlaps(B.Bounds)) return 0;
        if (A.Left && (!B.Left || A.End-A.Begin>B.End-B.Begin))
            return Count(Other,A.Left,J)+Count(Other,A.Right,J);
        if (B.Left) return Count(Other,I,B.Left)+Count(Other,I,B.Right);
        unsigned Pairs=0;
        for (unsigned L=A.Begin;L<A.End;++L)
        {
            if (!Bounds[L].Overlaps(B.Bounds)) continue;
            for (unsigned R=B.Begin;R<B.End;++R)
                if (Bounds[L].Overlaps(Other.Bounds[R])) Pairs+=Get(L).Crosses(Other.Get(R));
        }
        return Pairs;
    }
};

using Collection=std::array<PanelMesh,15>;

inline void Load(Collection& Panels,const fs::path& Root,const std::string& Name)
{
    for (unsigned K=0;K<Panels.size();++K) Panels[K].Load(Root/(Name+"_"+std::to_string(K)+".p35"));
}

inline void Hit(Bodies& Car,int ProfileId)
{
    auto& Pieces=Car.Panels();
    constexpr Vec P{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z};
    constexpr Vec N{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z};
    Car.Shell().Hit(P,N,Trial.Speed,Trial.Radius,Trial.Slip);
    Pieces.Hit(ProfileId,P,N,Trial.Speed,Trial.Radius,Trial.Slip);
}

inline void Advance(Collection& Panels,Bodies& Car,const Map& World,const Frame& Road,Field& Core,Field& Scratch)
{
    auto& Pieces=Car.Panels();
    Car.Shell().Step(PosadkaDrive::StepTime);
    Pieces.Step(PosadkaDrive::StepTime,Car.Shell(),Road,&World);
    if (!Car.Refresh()) throw std::runtime_error("refresh");
    const Field& Base=Pieces.Foundation(Car.Grid,Core);
    for (int K=0;K<int(Panels.size());++K)
    {
        const int I=K==4 ? -1 : K<4 ? K-1 : K-2;
        Pose T{};
        const Field* Grid=&Base;
        if (I>=0)
        {
            T=Pieces.Get(I,Road);
            if (const auto* Frozen=Pieces.Frozen(I)) Grid=Frozen;
            if (I==3 || I==4) Grid=nullptr;
            else if (Pieces.BuildLive(I,Car.Grid,Scratch)) Grid=&Scratch;
        }
        Panels[K].Update(Grid,T);
    }
}
}
