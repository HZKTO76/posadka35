// c++ -std=c++20 -O2 Tests/PardonCraft.cpp -o /tmp/pardon-craft
#include "../Source/Posadka35/PosadkaPardonScene.h"
#include <cassert>
#include <cstdio>

namespace L=PosadkaPardon;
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

    // У верхней крышки диска и пальцев совпадает поверхность контакта.
    const auto Hand=L::Part(L::Watch),HDD=L::Part(L::Drive);
    double Skin=100.,Top=0.;
    for (const auto& V:Hand.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(Z>0.);
        if (std::abs(X)<4.99 && std::abs(Y)<3.49) Skin=std::min(Skin,double(Z));
    }
    for (const auto& V:HDD.Vertices) Top=std::max(Top,double(V.Position[2]));
    assert(std::abs(Skin-Top-.009)<.02);
    for (auto Now:{L::Phase::Pass,L::Phase::Trap,L::Phase::Raid,L::Phase::Review})
    {
        L::Take V{};
        V.Now=Now;V.Pick=1;V.Rescue=4;
        for (int I=0;I<=(Now==L::Phase::Pass ? 120:1440);++I)
        {
            V.T=I/120.;V.Clock=V.T+45.;V.Held=std::min(1.,V.T);
            const auto Shot=L::Camera(V);
            assert(Shot.Cut>=940 && Shot.Cut<=966 && Distance(Shot.Eye,Shot.Target)>25.);
            for (int J=0;J<L::Total;++J)
            {
                if (!L::Visible(V,J)) continue;
                const auto A=L::Motion<L::Frame>(V,J);
                assert(std::isfinite(Distance(Shot.Eye,A.P)+A.Yaw+A.Pitch));
            }
            if (Now==L::Phase::Pass)
            {
                assert(std::abs(L::Disk(V).X-L::Finger(V).X-5.62)<1.e-5);
                assert(L::Disk(V).X>=38. && L::Disk(V).X<=55.);
            }
            if (Now==L::Phase::Trap && I>=33 && I<124)
            {
                const auto Host=L::Snatch(V),Disk=L::Disk(V);
                assert(std::abs(Host.X-Disk.X)<1.e-5 && std::abs(Host.Z+Skin-Disk.Z-Top)<.02);
            }
            if (L::Visible(V,L::Uniform))
            {
                for (int J:{L::LeftThigh,L::RightThigh})
                {
                    const auto A=L::Patrol(V,J),B=L::Patrol(V,J+1);
                    assert(std::abs(Distance(A.P,B.P)-40.)<1.e-5);
                    // Обе кромки подошвы остаются над полом или касаются его.
                    for (double X:{-8.375,20.735})
                        assert(L::Attach(B,{X,0.,-48.}).Z>-.01);
                }
            }
        }
    }
}
