// Сменные вставки на штатных проёмах ВАЗ-2108, 2109, 21099.
#include "../Source/PosadkaBake/Private/P35SamaraGrille.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Vintage::Point;

// Панели 5, 6 и 7 полностью собираются в Sputniki из секций 1, 3 и 5.
FRefinedSection Original(int Id,int Panel)
{
    std::vector<FRefinedSection> Storage(Panel==7 ? 1 : 3);
    std::vector<FSection> Parts{Storage[0].View(1)};
    if (Panel!=7)
    {
        Parts.push_back(Storage[1].View(3));
        Parts.push_back(Storage[2].View(5));
    }
    assert(Sputniki::Apply(Id,Panel,Parts,Storage));
    assert(SamaraShell::Apply(Id,Parts,Storage));
    return std::move(Storage[0]);
}

void CheckSurface(const FRefinedSection& M,bool Sprint)
{
    bool Red=false,Polished=false;
    assert(!M.Indices.empty() && M.Indices.size()%3==0);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int K){return Point(M.Vertices.at(M.Indices[I+K]));};
        const auto N=(At(1)-At(0)).Cross(At(2)-At(0));
        for (int K=0;K<3;++K)
        {
            const auto& V=M.Vertices.at(M.Indices[I+K]);
            const Coachwork::V3 D{V.Normal[0],V.Normal[1],V.Normal[2]};
            assert(std::abs(D.Dot(D)-1.)<1.e-5 && N.Dot(D)<0.);
            const auto [X,Y,Z]=At(K);
            assert(X>193. && X<205. && std::abs(Y)<35.5 && Z>60.6 && Z<76.1);
            assert(V.Color[3]==255 && V.UV[0]<-12.f && V.UV[1]<-12.f);
            Red|=V.Color[0]>175 && V.Color[1]<32;
            Polished|=V.Color[0]>170 && V.Color[1]>170 && std::abs(Y)>28.;
        }
    }
    assert(Red==Sprint && Polished!=Sprint);
}

// Сечение параллельно дороге. У фары ищем внутренний край уплотнения,
// у решётки наружный. Высота задаётся в готовых координатах кузова.
double Limit(const FRefinedSection& M,int Side,double Z,bool Lamp)
{
    double Result=Lamp ? 100. : 0.;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
        for (int K=0;K<3;++K)
        {
            const auto A=Point(M.Vertices[M.Indices[I+K]]);
            const auto B=Point(M.Vertices[M.Indices[I+(K+1)%3]]);
            if ((A.Z<Z)==(B.Z<Z)) continue;
            const double Y=Side*std::lerp(A.Y,B.Y,(Z-A.Z)/(B.Z-A.Z));
            if (Y>0.) Result=Lamp ? std::min(Result,Y) : std::max(Result,Y);
        }
    return Result;
}

// Луч вдоль X проходит через всю толщину детали, включая опоры.
bool Solid(const FRefinedSection& M,double Y,double Z)
{
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int K){return Point(M.Vertices[M.Indices[I+K]]);};
        const auto A=At(0),B=At(1),C=At(2);
        const auto U=B-A,V=C-A;
        const double D=U.Y*V.Z-U.Z*V.Y;
        if (std::abs(D)<1.e-10) continue;
        const double S=((Y-A.Y)*V.Z-(Z-A.Z)*V.Y)/D;
        const double T=((Z-A.Z)*U.Y-(Y-A.Y)*U.Z)/D;
        if (S>=0. && T>=0. && S+T<=1.) return true;
    }
    return false;
}

void CheckApertures(int Id,int Style,const FRefinedSection& M)
{
    const bool Sprint=Style==2;
    const double Base=Id==13 ? 61.03 : 60.67;
    int Runs=0,Open=0;
    bool Previous=false;
    constexpr int Steps=480;
    for (int I=0;I<Steps;++I)
    {
        const double T=(I+.5)/Steps;
        const bool Hit=Sprint ? Solid(M,-29.+40.*T,Base+7.85) : Solid(M,5.1,Base+15.2*T);
        Runs+=Hit && !Previous;
        Open+=!Hit;
        Previous=Hit;
    }
    if (Sprint)
    {
        assert(Runs>=13 && Open>Steps/2 && Open<Steps*.93);
        assert(Solid(M,20.,Base+8.1));
    }
    else assert(Runs==8 && Open>Steps/3 && Open<Steps*2/3);
}
}

int main()
{
    for (int Id:{2,12,13})
    {
        auto Stock=Original(Id,7);
        const auto Left=Original(Id,5),Right=Original(Id,6);
        const auto Count=Stock.Vertices.size();
        assert(!SamaraGrille::Apply(1,1,Stock) && !SamaraGrille::Apply(Id,3,Stock));
        assert(SamaraGrille::Apply(Id,0,Stock) && Stock.Vertices.size()==Count);
        for (int Style:{1,2})
        {
            auto G=Stock;
            assert(SamaraGrille::Apply(Id,Style,G));
            CheckSurface(G,Style==2);
            CheckApertures(Id,Style,G);
            for (int S:{-1,1}) for (int Z=63;Z<=73;++Z)
            {
                const double Gap=Limit(S<0 ? Left : Right,S,Z,true)-Limit(G,S,Z,false);
                assert(Gap>.01 && Gap<.16);
            }
            std::cout<<Id<<" style "<<Style<<" "<<G.Indices.size()/3<<" triangles"<<std::endl;
        }
    }
}
