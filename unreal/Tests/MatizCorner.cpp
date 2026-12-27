// Угол крыла и верхний кант пяти передних бамперов Matiz M150.
// c++ -std=c++20 -O2 unreal/Tests/MatizCorner.cpp -o MatizCorner && ./MatizCorner
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace PosadkaBake;
using namespace Niva;
using M=Matiz::Shell;

void StockTrim(bool RearSide)
{
    const int StopAt=RearSide ? PosadkaMatiz::TurboRear : PosadkaMatiz::TurboFront;
    for (int Style=0;Style<StopAt;++Style)
    {
        M Panel(RearSide ? 3 : 2);
        Panel.Apron(RearSide,Style);
        Panel.Form();
        assert(Panel.Valid);
        bool Left=false,RightSide=false,Center=false,Mesh=false;
        for (const auto& V:Panel.Out[Black.Id].Vertices)
        {
            const unsigned Tint=unsigned(V.Color[0])<<16 | unsigned(V.Color[1])<<8 | V.Color[2];
            if (Tint==0x131415) Mesh=true;
            if (Tint!=0x101113) continue;
            assert(Style==0);
            const auto P=Point(V);
            Left|=P.Y< -70.;
            RightSide|=P.Y>70.;
            if (std::abs(P.Y)<.01 && P.Z>=51. && P.Z<=54.)
            {
                const auto Base=M::StockFace(RearSide,0.,P.Z);
                Center|=(P.X-Base.X)*(RearSide ? -1. : 1.)>.65;
            }
        }
        assert((Left && RightSide && Center)==(Style==0));
        assert(Mesh==(!RearSide && Style==0));
        if (RearSide || Style) continue;
        const auto& GlassPanel=Panel.Out[Lens.Id].Vertices;
        assert(!GlassPanel.empty());
        for (const auto& V:GlassPanel)
        {
            const auto P=Point(V);
            const auto Q=P.Y/(M::Half(Matiz::End,P.Z)+2.2);
            const double Inset=M::Lip(false,Q,P.Z).X-P.X;
            assert(Inset>.32 && Inset<.81);
            assert(P.Z>27. && P.Z<34.);
        }
    }
}
}

int main()
{
    StockTrim(false);
    StockTrim(true);
    constexpr double Z=M::ApronTop;
    for (int S:{-1,1})
    {
        M Wing(8+(S+1)/2);
        Wing.Wing(S,true);
        Wing.Form();
        assert(Wing.Valid);
        // Передок Turbo использует отдельные крылья и иные крепления.
        for (int Style=0;Style<PosadkaMatiz::TurboFront;++Style)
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
