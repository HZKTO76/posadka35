// Приборы в сборке игрока и неподвижные стрелки у цельной машины потока.
#include "../Source/PosadkaBake/Private/P35SamaraCabin.h"
#include <cassert>
#include <iostream>
#include <limits>

int main()
{
    using namespace PosadkaSamaraDials;
    using namespace PosadkaBake;
    FRefinedSection Pointer;
    assert(SamaraCabin::Pointer(Pointer));
    assert(Pointer.Vertices.size()>=16 && !Pointer.Indices.empty());
    for (const auto I:Pointer.Indices) assert(I<Pointer.Vertices.size());
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        assert(Count(Id)==(Id==2 ? 2 : (Id==12 || Id==13) ? 1 : 0));
        if (!Count(Id)) continue;
        SamaraCabin::Interior Driver{Id},Traffic{Id};
        Driver.Running=true;
        Driver.Cluster();
        Traffic.Cluster();
        const auto& Panel=Driver.G.Out[1];
        assert(Driver.G.Valid && Traffic.G.Valid);
        assert(Traffic.G.Out[1].Indices.size()>Panel.Indices.size());
        for (int J=0;J<Count(Id);++J)
        {
            const auto D=Get(Id,J);
            assert(D.Angle(-1.)==D.Angle(0.) && D.Angle(D.Limit+25.)==D.Angle(D.Limit));
            assert(D.Angle(std::numeric_limits<double>::quiet_NaN())==D.Angle(0.));
            const int Steps=J ? 8 : 9;
            for (int I=0;I<=Steps;++I)
            {
                const double Value=I*(J ? 1000. : 20.);
                const double A=D.Angle(Value);
                assert(std::abs(A-4.33*(double(I)/Steps-.5))<1.e-8);
                // За стрелкой на той же радиальной прямой должна быть риска.
                const double Sn=std::sin(A),Cs=std::cos(A);
                bool Mark=false;
                for (const auto& V:Panel.Vertices)
                {
                    const auto P=Vintage::Point(V);
                    const double Y=P.Y-D.Center.Y,Z=P.Z+(Id==13 ? 3. : 0.)-D.Center.Z;
                    const double R=Sn*Y+Cs*Z;
                    if (std::abs(P.X-61.334)<.015 && std::abs(Cs*Y-Sn*Z)<.065 &&
                        std::abs(R-D.Radius*.956)<.025) Mark=true;
                }
                assert(Mark);
                double Tip=0.;
                for (const auto& V:Pointer.Vertices)
                {
                    const auto P=Vintage::Point(V);
                    const double L=P.Z*D.Radius/ReferenceRadius;
                    const double Y=Sn*L+Cs*P.Y,Z=Cs*L-Sn*P.Y;
                    assert(P.X-Standoff<-.06 && std::hypot(Y,Z)<D.Radius);
                    Tip=std::max(Tip,Y*Sn+Z*Cs);
                }
                assert(std::abs(Tip-.845*D.Radius)<.01);
            }
        }
    }
    std::cout<<"SamaraDials: three speedometers, one tachometer, 39 scale marks\n";
}
