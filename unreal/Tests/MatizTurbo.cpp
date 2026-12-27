// Ортографический контроль переднего бампера после отсечения обратных граней.
// Проверка согласованности нормалей с индексами сама по себе не замечает
// целую полосу треугольников, ориентированную внутрь воздухозаборника.
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace PosadkaBake;
    using Niva::Point;
    using Niva::Vec;
    Matiz::Shell Car(2);
    Car.Generate(PosadkaMatiz::TurboFront);
    assert(Car.Valid);

    constexpr int W=2400,H=810;
    constexpr double Left=-60.,Bottom=15.1,Scale=20.; // 0,5 мм на отсчёт
    std::vector<double> Depth(W*H,0.);
    for (const auto& Mesh:Car.Out) for (std::size_t I=0; I<Mesh.Indices.size(); I+=3)
    {
        const auto* F=Mesh.Indices.data()+I;
        const auto P=Point(Mesh.Vertices.at(F[0]));
        const auto V=Point(Mesh.Vertices.at(F[1]))-P;
        const auto T=Point(Mesh.Vertices.at(F[2]))-P;
        const double Area=V.Cross(T).X;
        if (Area>=-1.e-10) continue;
        const int X0=int(std::floor(Scale*(P.Y+std::min({0.,V.Y,T.Y})-Left)));
        const int X1=int(std::ceil(Scale*(P.Y+std::max({0.,V.Y,T.Y})-Left)));
        const int Y0=int(std::floor(Scale*(P.Z+std::min({0.,V.Z,T.Z})-Bottom)));
        const int Y1=int(std::ceil(Scale*(P.Z+std::max({0.,V.Z,T.Z})-Bottom)));
        for (int Y=std::max(0,Y0);Y<std::min(H,Y1);++Y)
            for (int X=std::max(0,X0);X<std::min(W,X1);++X)
            {
                const Vec D{0.,(X+.5)/Scale+Left-P.Y,(Y+.5)/Scale+Bottom-P.Z};
                const double A=D.Cross(T).X/Area,B=V.Cross(D).X/Area;
                if (A< -1.e-6 || B< -1.e-6 || A+B>1.000001) continue;
                auto& Z=Depth[W*Y+X];
                Z=std::max(Z,P.X+A*V.X+B*T.X);
            }
    }
    for (double D:Depth) assert(D>0.);
    const auto Hit=[&](double Y,double Z)
        {return Depth.at(W*int((Z-Bottom)*Scale)+int((Y-Left)*Scale));};
    const double Core=Hit(0.,26.5);
    for (int S:{-1,1})
    {
        // Все шесть горловин утоплены, включая дальние боковые отверстия.
        for (int I:{19,23,27})
        {
            const auto P=Matiz::Shell::TurboFace(S*I/32.,46.15);
            assert(Hit(P.Y,P.Z)<P.X-2.4);
            assert(Hit(P.Y,P.Z+2.86)>P.X-.9);
        }
        // Пакет трубок остаётся прямым, даже когда наружная маска изгибается.
        for (int I=0;I<=12;++I)
            for (double Y:{2.,12.,19.,23.})
                assert(std::abs(Hit(S*Y,20.95+.925*I)-Core)<.06);
        assert(Hit(S*26.66,26.5)>Core+.6);
        const double Hose=Hit(S*30.6,26.5);
        for (double Band:{29.31,32.18}) assert(Hit(S*Band,26.5)>Hose+.15);
    }
    std::cout<<"Matiz Turbo: "<<Depth.size()<<" rays, six ducts, core and couplers OK\n";
}
