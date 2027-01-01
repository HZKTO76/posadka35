// c++ -std=c++20 -O2 Tests/LandingCraft.cpp -o /tmp/landing-craft
#include "../Source/Posadka35/PosadkaLandingScene.h"
#include <cassert>
#include <cstdio>

namespace L=PosadkaLanding;
using PosadkaFirst::Point;
double Distance(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);}
int main()
{
    std::size_t Count=0,Triangles=0;
    for (int I=0;I<L::Total;++I)
    {
        using namespace PosadkaRocco::Dog::Coat;
        auto M=L::Part(I);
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
    L::Take Trail{};
    Trail.Now=L::Phase::Trail;
    for (int I=0;I<=900;++I)
    {
        Trail.Metres=I*.01;
        Trail.Speed=I<450 ? -1.65:1.65;
        Trail.Clock=Trail.T=I/165.;
        assert(std::abs(L::Path(Trail).At.X-(-980.+std::min(750,I)))<1.e-6);
        assert(L::ActorVisible(Trail,true) && !L::ActorVisible(Trail,false));
        assert(L::Camera(Trail).Cut==913);
    }
    for (int P:{1,2,3})
    {
        L::Take V{};
        V.Now=L::Phase::Pull;V.Signal=3;V.Pick=P;V.Metres=7.5;
        for (int F=0;F<=1500;++F)
        {
            V.T=F*.01;V.Clock=43.5+V.T;
            const auto View=L::Camera(V);
            assert(View.Cut>=924 && View.Cut<=935 && Distance(View.Eye,View.Target)>75.);
            for (int I=0;I<L::Total;++I) if (L::Visible(V,I))
            {
                const auto A=L::Motion<L::Actor>(V,I);
                assert(std::isfinite(Distance(A.P,View.Eye)+A.Yaw+A.Pitch));
            }
            // Проверяем длину каждого сегмента лапы при гребке и на переходе к шагу.
            if (L::Visible(V,L::DogBase))
            {
                using namespace L::Hound;
                for (int I=ArmL;I<L::Hound::Count;++I)
                {
                    if (I==ArmL || I==ArmR || I==ThighL || I==ThighR) continue;
                    const auto A=L::BodyPart(V,I-1),B=L::BodyPart(V,I);
                    const double Len=Distance(Motion::Joint[I-1],Motion::Joint[I]);
                    assert(std::abs(Distance(A.At,B.At)-Len)<1.e-5);
                }
            }
            const auto H=L::Hoop(V);
            if (F==48) assert(Distance(H,{30.,-25.,117.})<1.e-5);
            if (F==136) assert(Distance(H,P==2 ? Point{241.,128.,L::WaterZ}:Point{391.,-29.,L::WaterZ})<1.e-5);
            if (F>=49 && F<=135)
            {
                auto Next=V;
                Next.T+=.01;
                const auto After=L::Hoop(Next);
                Next.T-=.02;
                const auto Before=L::Hoop(Next);
                assert(std::abs((After.Z-2.*H.Z+Before.Z)*1.e4+981.)<1.e-5);
            }
            const auto R=L::Motion<L::Actor>(V,L::Ring);
            const auto End=L::Mount(R,{-20.5,-20.5,1.});
            const auto Base=L::CordBase(V);
            double Cord=0.;
            for (int I=L::Rope0;I<=L::RopeEnd;++I) if (L::Visible(V,I))
            {
                const auto A=L::Motion<L::Actor>(V,I);
                assert(std::abs(Distance(Base,A.P)+Distance(A.P,End)-Distance(Base,End))<1.e-5);
                Cord+=L::LineLength(I);
            }
            const double Excess=Cord-Distance(Base,End);
            assert(Excess>=-1.e-6 && Excess<=2.250001);
            if (F>=218 && F<=727)
            {
                if (P==2) assert(Distance(L::Mount(R,{37.89,0.,0.}),L::Bite(V))<1.);
                else assert(Distance(L::Mount(L::Motion<L::Actor>(V,L::ReachArm),{47.,0.,4.7}),
                                     L::Mount(R,{29.,0.,6.68}))<4.5);
            }
        }
        assert(L::Visible(V,L::Shoulders)==(P!=2) && L::Visible(V,L::DogBase)==(P!=1));
    }
}
