// Угол крыла и верхний кант пяти передних бамперов Matiz M150.
// c++ -std=c++20 -O2 unreal/Tests/MatizCorner.cpp -o MatizCorner && ./MatizCorner
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace PosadkaBake;
    using namespace Niva;
    using M=Matiz::Shell;
    constexpr double Z=M::ApronTop;
    for (int S:{-1,1})
    {
        M Wing(8+(S+1)/2);
        Wing.Wing(S,true);
        Wing.Form();
        assert(Wing.Valid);
        for (int Style=0;Style<PosadkaMatiz::ForPanel(2)->Count;++Style)
        {
            M Bumper(2);
            Bumper.Apron(false,Style);
            Bumper.Form();
            assert(Bumper.Valid);
            const auto Has=[](const M& Part,Vec P,double Height=.001)
            {
                const auto& V=Part.Out[Paint.Id].Vertices;
                return std::any_of(V.begin(),V.end(),[&](const FVertex& Vertex)
                {
                    const auto D=Point(Vertex)-P;
                    return std::abs(D.X)<.001 && std::abs(D.Y)<.001 && std::abs(D.Z)<Height;
                });
            };
            auto Prev=M::FrontCorner(S,0.,Z,true);
            for (int I=0;I<=18;++I)
            {
                const double U=I/18.;
                const auto Outer=M::FrontCorner(S,U,Z,true);
                const auto Inner=M::FrontCorner(S,U,Z+.11,false);
                assert(Has(Bumper,Outer) && Has(Bumper,Inner));
                // На узкой полосе под фарой сечение крыла вертикально.
                assert(Has(Wing,Inner+Up*1.,1.));
                const auto Gap=Outer-Inner;
                assert(Gap.Dot(Gap)>.45*.45 && Gap.Dot(Gap)<1.);
                if (I)
                {
                    const auto Along=(Outer-Prev).Unit();
                    assert(Along.X<0. && Along.Y*S>0.);
                    const double Width=S*Gap.Cross(Along).Z;
                    assert(Width>.4 && Width<.85);
                }
                Prev=Outer;
            }
        }
    }
    std::cout<<"Matiz M150: 5 front bumpers, 2 wings, 19 corner stations OK\n";
}
