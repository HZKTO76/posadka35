// c++ -std=c++20 -O2 Tests/DeskCraft.cpp -o /tmp/desk-craft
#include "../Source/Posadka35/PosadkaDeskScene.h"
#include <cassert>
#include <cstdio>

namespace L=PosadkaDesk;
using PosadkaFirst::Point;
double Distance(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);}
int main()
{
    std::size_t Count=0,Triangles=0;
    for (int I=0;I<L::Total;++I)
    {
        using namespace PosadkaRocco::Dog::Coat;
        const auto M=L::Part(I);
        assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
        Count+=M.Vertices.size();Triangles+=M.Indices.size()/3;
        for (const auto& V:M.Vertices)
        {
            for (float X:V.Position) assert(std::isfinite(X));
            for (float T:V.UV) assert(T>=-13.f && T<=-12.f);
            const auto [X,Y,Z]=V.Normal;
            assert(std::abs(X*X+Y*Y+Z*Z-1.)<1.e-5);
        }
        for (auto K:M.Indices) assert(K<M.Vertices.size());
        for (std::size_t K=0;K<M.Indices.size();K+=3)
        {
            const auto X=M.Indices[K],Y=M.Indices[K+1],Z=M.Indices[K+2];
            const auto A=Position(M,X),B=Position(M,Y),C=Position(M,Z);
            const auto N=Cross(Minus(B,A),Minus(C,A));
            const auto V=Plus(Plus(Normal(M,X),Normal(M,Y)),Normal(M,Z));
            assert(Dot(N,N)>1.e-15 && Dot(N,V)<0.);
        }
    }
    std::printf("%d parts, %zu vertices, %zu triangles\n",L::Total,Count,Triangles);

    // Касание штампа проверяем на поверхности листа до поворота.
    L::Take V{};
    V.Now=L::Phase::Answer;V.Pick=3;V.CopyHeld=true;
    for (int I=0;I<=1440;++I)
    {
        V.T=I/120.;V.Clock=30.+V.T;
        assert(L::Visible(V,L::Record)==(I>=1032));
        const auto A=L::Motion<L::Frame>(V,L::Stamp);
        const auto Axis=L::Attach(A,{44.8,0.,-7.385});
        assert(Axis.Z>=L::Level+.11);
        if (I==1032)
        {
            assert(Distance(Axis,{L::Page.X+11.26,6.45,L::Page.Z+.105})<.05);
            assert(std::abs(A.Pitch)<1.e-6);
        }
        const auto S=L::Camera(V);
        assert(S.Cut>=970 && S.Cut<=997 && Distance(S.Eye,S.Target)>25.);
    }
    V.Now=L::Phase::Paper;
    for (int I=0;I<=120;++I)
    {
        V.T=I/120.;V.Turn=V.T;V.Clock=44.+V.T;
        const auto A=L::Motion<L::Frame>(V,L::Document),B=L::Motion<L::Frame>(V,L::Record);
        assert(Distance(A.P,B.P)==0. && A.Yaw==B.Yaw);
        const auto Right=L::UtugFinger(V,false);
        assert(Distance(Right,L::Attach(A,{9.86,0.,.15}))<1.e-6);
        const auto S=L::Camera(V);
        assert(S.Eye.X>44. && S.Eye.Z>137.);
    }
    for (int Pick:{1,2}) {V.Pick=Pick;assert(!L::Visible(V,L::Record));}

    // Улыбка в паре ответных планов сходит на нет до передачи листа.
    for (bool Friend:{false,true}) for (bool Matched:{false,true}) for (int Pick:{1,2,3})
    {
        V.Matched=Matched;V.Pick=Pick;V.Now=L::Phase::Answer;
        float High=0.f,Previous=0.f;
        for (int I=0;I<=1440;++I)
        {
            V.T=I/120.;
            const float Smile=L::Face(V,Friend).Smile;
            if (Pick!=1 || V.T<=6.4 || V.T>=10.32) assert(Smile==0.f);
            assert(Smile>=0.f && std::abs(Smile-Previous)<.01f);
            if (L::ActorVisible(V,Friend)) High=std::max(Smile,High);
            Previous=Smile;
        }
        if (Pick==1) assert(High>(Matched ? .24f:.11f));
        for (auto P:{L::Phase::Paper,L::Phase::Exit,L::Phase::Review})
        {
            V.Now=P;V.T=Friend ? 9.2:7.4;
            assert(L::Face(V,Friend).Smile==0.f);
        }
    }
}
