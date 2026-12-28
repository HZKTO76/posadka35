// c++ -std=c++20 -O1 unreal/Tests/TicoTail.cpp -o TicoTail && ./TicoTail
#include "../Source/PosadkaBake/Private/P35Tico.h"
#include <cassert>
#include <iostream>

using namespace PosadkaBake;
using Niva::Vec;

static double CheckSide(int Side)
{
    Tico::Body Car(0);
    Car.Backlight(Side);
    assert(Car.Valid);
    const auto& Lens=Car.Out[Niva::Lens.Id];
    assert(!Lens.Indices.empty());
    double Clearance=100.;
    bool OnSide=false,OnBack=false;
    const auto Check=[&](Vec P)
    {
        const double Y=Side*P.Y;
        assert(Y>54. && P.Z>54.4 && P.Z<82.5);
        // На скруглении проверяем расстояние до обеих штамповок.
        // Точка внутри металла только если обе разности отрицательны.
        const double Wing=Y-Tico::Half(P.X,P.Z);
        const double Rear=Tico::Body::EndPoint(true,Y,P.Z).X-P.X;
        Clearance=std::min(Clearance,std::max(Rear,Wing));
        OnSide|=P.X>Tico::Last+3.;
        OnBack|=Y<56.;
    };
    for (std::size_t I=0;I<Lens.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Niva::Point(Lens.Vertices.at(Lens.Indices[I+J]));};
        const Vec A=At(0),B=At(1),C=At(2);
        Check(A); Check(B); Check(C);
        Check((A+B)*.5); Check((B+C)*.5); Check((C+A)*.5);
        Check((A+B+C)*(1./3.));
    }
    assert(OnSide && OnBack);
    return Clearance;
}

int main()
{
    const double L=CheckSide(-1),R=CheckSide(1);
    std::cout<<"Tico SX lens clearance (mm): "<<L*10.<<" / "<<R*10.<<std::endl;
    assert(L>.20 && std::abs(L-R)<.0001);
}
