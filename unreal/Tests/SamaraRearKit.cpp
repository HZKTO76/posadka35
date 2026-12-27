// c++ -std=c++20 -O1 unreal/Tests/SamaraRearKit.cpp -o /tmp/rear && /tmp/rear
#include "../Source/PosadkaBake/Private/P35SamaraRearKit.h"
#include <cassert>
#include <iostream>
#include <map>
#include <array>

using namespace PosadkaBake;

static void Check(int Id,int Style)
{
    FRefinedSection Paint,Trim;
    const SamaraBumpers::Shell Stock{false,Id==13};
    Stock.Build(Paint,Trim);
    assert(SamaraRearKit::Apply(Id,Style,Paint,Trim));
    unsigned Bad=0;
    std::size_t Red=0,Enamel=0;
    double Low=100.,Nearest=100.;
    using Position=std::array<float,3>;
    std::map<Position,int> Seam;
    for (const auto* G:{&Paint,&Trim})
    {
        for (const auto& V:G->Vertices)
        {
            const auto [X,Y,Z]=Vintage::Point(V);
            Low=std::min(Low,Z);
            Nearest=std::min(Nearest,std::hypot(Y-45.,Z-27.71));
            if (G==&Trim && V.Color[0]>125 && V.Color[1]<40) ++Red;
            if (G==&Paint && V.Color[3]==255) ++Enamel;
            if (std::abs(Y)<=70.) Seam[{V.Position[0],V.Position[1],V.Position[2]}]++;
            assert(X< -154. && X> (Id==13 ? -214. : -194.) && std::abs(Y)<83.);
        }
        for (std::size_t I=0;I<G->Indices.size();I+=3)
        {
            const auto V=[&](int J)->const FVertex&{return G->Vertices.at(G->Indices[I+J]);};
            const auto A=Vintage::Point(V(0));
            const auto Face=(Vintage::Point(V(2))-A).Cross(Vintage::Point(V(1))-A);
            assert(Face.Dot(Face)>1.e-13);
            for (int J=0;J<3;++J)
            {
                const auto& N=V(J).Normal;
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.001);
                if (Face.Dot({N[0],N[1],N[2]})<=0. && Bad++<8)
                    std::cerr<<"wrong "<<(G==&Trim)<<" "<<G->Indices[I+J]<<" "<<A.X<<","<<A.Y<<","<<A.Z<<std::endl;
            }
        }
    }
    for (int I=-SamaraBumpers::Shell::Face;I<=SamaraBumpers::Shell::Face;++I)
    {
        const auto V=Stock.At(I,16,true);
        const Position P{V.Position[0],V.Position[1],V.Position[2]};
        assert(Seam.at(P)==2);
    }
    std::cout<<Id<<" rear "<<Style<<" min Z "<<Low<<", exhaust radius "<<Nearest<<", winding errors "<<Bad<<std::endl;
    assert(Enamel>1000 && ((Red>100)==(Style==2)));
    assert(Low>15.5 && Low<24. && Nearest>3.25);
    assert(!Bad);
}

int main()
{
    for (int Id:{2,12,13}) for (int Style:{1,2}) Check(Id,Style);
}
