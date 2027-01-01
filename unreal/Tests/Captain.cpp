// c++ -std=c++20 -O2 Tests/Captain.cpp -o /tmp/captain
// /tmp/captain Content/PosadkaData/runtime/hero.rig
#include "../Source/Posadka35/PosadkaCaptain.h"
#include "../Source/Posadka35/PosadkaFacePatch.h"
#include "OralContacts.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace
{
using namespace PosadkaRig;
namespace C=PosadkaCaptain;
using PosadkaStory::Handset::Point;
Point Read(const float* P){return {P[0],P[1],P[2]};}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
void TestProp(const char* Name,const C::Mesh& M,double Low,double High)
{
    using namespace PosadkaStory::FirstDeck::Detail;
    assert(M.Indices.size()%3==0 && !M.Vertices.empty());
    for (const auto& U:M.Vertices)
    {
        for (float P:U.Position) assert(std::isfinite(P));
        assert(U.Position[2]>=Low && U.Position[2]<=High);
        const auto N=Read(U.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float T:U.UV) assert(T>=-13.f && T<=-12.f);
    }
    unsigned Wrong=0;
    for (const auto I:M.Indices) assert(I<M.Vertices.size());
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices[M.Indices[I]];
        const auto& B=M.Vertices[M.Indices[I+1]];
        const auto& D=M.Vertices[M.Indices[I+2]];
        const auto N=Cross(Minus(Read(B.Position),Read(A.Position)),Minus(Read(D.Position),Read(A.Position)));
        const auto Q=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(D.Normal)));
        if (Dot(N,N)<1.e-16 || Dot(N,Q)>=0.) ++Wrong;
    }
    std::printf("%s: %zu vertices, %zu triangles, %u reversed\n",Name,M.Vertices.size(),M.Indices.size()/3,Wrong);
    assert(!Wrong);
}
}

int main(int argc,char** argv)
{
    using namespace PosadkaRig;
    assert(argc==2);
    TestProp("hat",C::Hat(),165.,181.);
    TestProp("jacket",C::Jacket(),116.,154.);
    Model Original;
    assert(!C::Fit(Original));
    std::ifstream In(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && Original.Load(Data.data(),Data.size()));
    auto V=Original;
    assert(C::Fit(V) && !C::Fit(V));
    assert(PosadkaPortrait::Fit(Original) && PosadkaScalp::Fit(Original) && PosadkaOral::Fit(Original,false));
    assert(!C::Fit(Original));
    for (int L=0;L<LayerCount;++L)
    {
        const auto& A=Original.Parts[L];
        const auto& B=V.Parts[L];
        assert(A.Index==B.Index && A.Rest.size()==B.Rest.size() && A.Blink.size()==B.Blink.size());
        for (std::size_t I=0;I<A.Rest.size();++I)
        {
            const auto& X=A.Rest[I];
            const auto& Y=B.Rest[I];
            assert(!std::memcmp(X.Joint,Y.Joint,4) && !std::memcmp(X.Weight,Y.Weight,4));
            if (L!=Body && L!=Face && L!=Hair) assert(!std::memcmp(&X,&Y,sizeof(X)));
            if (L==Body) assert(Y.U>=-13.f && Y.V>=-13.f && Y.U<=-12.f && Y.V<=-12.f);
            else assert(X.U==Y.U && X.V==Y.V);
        }
        for (float Blink:{0.f,.37f,1.f})
            Skin(B,nullptr,Blink,[](std::size_t,Vec P,Vec N,Vec T)
            {
                assert(P.Valid(250.f) && std::abs(N.Size2()-1.f)<1.e-4f && std::abs(T.Size2()-1.f)<1.e-4f);
                assert(std::abs(T.Dot(N))<1.e-4f);
            });
    }
    auto Head=V.Parts[Face];
    assert(OralContacts::contacts(Head,V.Parts[Teeth]).empty());
    PosadkaFace::Patch Mouth;
    Mouth.Prepare(Head,false);
    for (float Joy:{0.f,.3f,.9f}) for (float Tight:{.1f,.8f}) for (float Open:{0.f,.5f,1.f})
    {
        Mouth.Apply(Head,Joy,Tight,Open,Open*.5f,.17f);
        for (const auto& A:Head.Rest)
            assert(A.P.Valid(2.f) && std::abs(A.N.Size2()-1.f)<1.e-4f && std::abs(A.T.Size2()-1.f)<1.e-4f);
    }
}
