// №74. Реальные треугольники крыла и настила в общей системе кабины.
#include "BackwaterContact.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace BackwaterContact;
std::vector<Tri> Transform(const X::Take& V,int Part,const Mesh& M)
{
    const auto P=X::Place(V,Part);
    const double A=X::Pitch(V,Part)*Pi/180.,C=std::cos(A),S=std::sin(A);
    const bool Side=X::Turn(V,Part)==90.;
    const auto Map=[&](std::size_t I)
    {
        const auto [L,Y,Z]=M.Vertices[M.Indices[I]].Position;
        return Point{P.X+(Side ? -Y:L*C-Z*S),P.Y+(Side ? L*C-Z*S:Y),P.Z+L*S+Z*C};
    };
    std::vector<Tri> Out;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
        Out.emplace_back(Map(I),Map(I+1),Map(I+2));
    return Out;
}
int Crossings(const std::vector<Tri>& Wing,const std::vector<Tri>& Deck)
{
    int Count=0;
    for (const auto& Plank:Deck)
    {
        if (Plank.Min.X>55. || Plank.Max.X< -95. || Plank.Max.Z<30. || Plank.Min.Y>0. || Plank.Max.Y< -560.) continue;
        for (const auto& Sheet:Wing)
            if (Plank.Bounds(Sheet) && Intersect(Plank,Sheet)) ++Count;
    }
    return Count;
}
}

int main()
{
    using namespace BackwaterContact;
    auto V=X::Take{};
    V.Cut(X::Phase::Splash);
    const auto Wing=X::Set::Piece(V,X::Wing),Base=X::Set::Piece(V,X::Pier);
    const auto Near=X::Set::Piece(V,X::NearDeck),Far=X::Set::Piece(V,X::FarDeck);
    std::puts("hz,t_ms,wing_pitch,first_pitch,second_pitch,base_hits,first_hits,second_hits");
    for (int Hz:{30,60,120,600})
    {
        for (int I=0;I<=Hz*4/10;++I)
        {
            V.T=double(I)/Hz;
            const auto W=Transform(V,X::Wing,Wing);
            const int A=Crossings(W,Transform(V,X::Pier,Base));
            const int B=Crossings(W,Transform(V,X::NearDeck,Near));
            const int C=Crossings(W,Transform(V,X::FarDeck,Far));
            const double Q=X::Pitch(V,X::NearDeck),R=X::Pitch(V,X::FarDeck);
            std::printf("%d,%.3f,%.4f,%.4f,%.4f,%d,%d,%d\n",Hz,V.T*1000.,X::Pitch(V,X::Wing),Q,R,A,B,C);
            assert(!A && !B && !C);
            if (V.T<=.12) assert(Q==R);
            else assert(Q<R);
            if (V.T>.24) assert(R<X::Apparent(V));
        }
    }
}
