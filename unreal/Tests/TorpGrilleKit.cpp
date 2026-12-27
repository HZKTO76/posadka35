#include "../Source/PosadkaBake/Private/P35TorpGrilleKit.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using Vintage::Point;

FRefinedSection Original(int Panel)
{
    std::vector<FRefinedSection> Storage(3);
    std::vector<FSection> Parts{Storage[0].View(1),Storage[1].View(3),Storage[2].View(5)};
    assert(TorpOptics::Apply(Panel,Parts,Storage));
    assert(TorpGrille::Apply(Panel,Parts,Storage));
    for (auto& V:Storage[0].Vertices) assert(Vintage::Transform(V,TorpBody::Form));
    TorpBody::FinishFaces(Storage[0]);
    return std::move(Storage[0]);
}

void Preserved(const FRefinedSection& Stock,const FRefinedSection& M)
{
    // Включая штатные скобы, радиатор и четыре стороны посадочной рамки.
    assert(M.Vertices.size()>=Stock.Vertices.size() && M.Indices.size()>=Stock.Indices.size());
    assert(std::memcmp(Stock.Vertices.data(),M.Vertices.data(),sizeof(FVertex)*Stock.Vertices.size())==0);
    assert(std::equal(Stock.Indices.begin(),Stock.Indices.end(),M.Indices.begin()));
}

double Edge(const FRefinedSection& M,int S,double Z,bool Lens)
{
    double Limit=Lens ? 100. : 0.;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
        for (int I=0;I<3;++I)
        {
            const auto A=Point(M.Vertices.at(M.Indices[K+I]));
            const auto B=Point(M.Vertices.at(M.Indices[K+(I+1)%3]));
            if ((A.Z>Z)==(B.Z>Z)) continue;
            const double Y=S*std::lerp(A.Y,B.Y,(Z-A.Z)/(B.Z-A.Z));
            if (Y>0.) Limit=Lens ? std::min(Limit,Y) : std::max(Limit,Y);
        }
    return Limit;
}

void Faces(const FRefinedSection& M,const FRefinedSection& Stock,int Style)
{
    unsigned Red=0,Chrome=0;
    assert(M.Indices.size()%3==0);
    for (std::size_t I=Stock.Indices.size();I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J)->const FVertex& {return M.Vertices.at(M.Indices[I+J]);};
        const auto A=Point(At(0)),N=(Point(At(2))-A).Cross(Point(At(1))-A);
        assert(N.Dot(N)>1.e-12);
        for (int J=0;J<3;++J)
        {
            const auto& V=At(J);
            const auto& D=V.Normal;
            assert(std::abs(std::hypot(D[0],D[1],D[2])-1.)<1.e-5);
            assert(N.Dot({D[0],D[1],D[2]})>0.);
            const auto [X,Y,Z]=Point(V);
            assert(X>203. && X<210. && std::abs(Y)<30. && Z>55.5 && Z<62.3);
            assert(V.UV[0]<-12.f && V.UV[1]<-12.f && V.Color[3]==255);
            if (V.Color[0]>185 && V.Color[1]<25)
            {
                assert(Y> -24. && Y< -13. && Z>57.6 && Z<59.65);
                ++Red;
            }
            if (V.Color[0]>185 && V.Color[1]>185) ++Chrome;
        }
    }
    assert((Style==1 && Chrome>100 && Red==0) || (Style==2 && Red>20 && Chrome==0));
}

// Луч вдоль X через вставку до штатного теплообменника.
bool Hit(const FRefinedSection& M,std::size_t First,double Y,double Z)
{
    for (std::size_t I=First;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Point(M.Vertices[M.Indices[I+J]]);};
        const auto A=At(0),B=At(1)-A,C=At(2)-A;
        const double D=B.Y*C.Z-C.Y*B.Z;
        if (std::abs(D)<1.e-10) continue;
        const double U=((Y-A.Y)*C.Z-(Z-A.Z)*C.Y)/D,V=((Z-A.Z)*B.Y-(Y-A.Y)*B.Z)/D;
        if (U>=0. && V>=0. && U+V<=1.) return true;
    }
    return false;
}

void Pattern(const FRefinedSection& M,std::size_t First,int Style)
{
    int Runs=0,Open=0;
    bool Before=false;
    for (int I=0;I<440;++I)
    {
        const double U=(I+.5)/440.;
        const bool Filled=Style==1 ? Hit(M,First,4.6,55.5+6.75*U) : Hit(M,First,-12.+36.*U,58.93);
        if (Filled && !Before) ++Runs;
        Before=Filled;
        Open+=!Filled;
    }
    if (Style==1)
    {
        assert(Runs==4 && Open>225 && Open<320); // две планки и обе кромки
        assert(Hit(M,First,10.75,58.6) && Hit(M,First,-10.75,58.6));
    }
    else
    {
        assert(Runs>12 && Open>240 && Open<405);
        assert(Hit(M,First,-18.4,58.6));
    }
}
}

int main()
{
    auto Stock=Original(7);
    auto M=Stock;
    for (int Style:{-1,0,3})
    {
        assert(TorpGrilleKit::Apply(Style,M)==(Style==0));
        Preserved(Stock,M);
        assert(Stock.Vertices.size()==M.Vertices.size() && Stock.Indices.size()==M.Indices.size());
    }
    const auto Left=Original(5),Right=Original(6);
    for (int Style:{1,2})
    {
        M=Stock;
        assert(TorpGrilleKit::Apply(Style,M));
        Preserved(Stock,M);
        Faces(M,Stock,Style);
        Pattern(M,Stock.Indices.size(),Style);
        for (int S:{-1,1}) for (int K=0;K<=21;++K)
        {
            const double Z=56.71+.25*K;
            const double Width=Edge(M,S,Z,false);
            assert(std::abs(Width-Edge(Stock,S,Z,false))<1.e-5);
            const double Gap=Edge(S<0 ? Left : Right,S,Z,true)-Width;
            assert(Gap>.01 && Gap<2.6);
        }
        std::cout<<"2114 grille "<<Style<<" "<<M.Indices.size()/3<<" triangles"<<std::endl;
    }
}
