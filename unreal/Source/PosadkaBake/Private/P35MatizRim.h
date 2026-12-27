// Стальная штамповка M150. Лицевая часть и закраина красятся отдельно,
// крепёж и вентиль остаются на диске при смене эмали. Сантиметры, +Y вправо.
#pragma once
#include "P35WheelTrim.h"
#include "../../Posadka35/PosadkaLineup.h"
#include <array>

namespace PosadkaBake::MatizRim
{
using WheelTrim::Builder;
using WheelTrim::Finish;
inline constexpr int Windows=14,Steps=8,Segments=Windows*Steps;
inline constexpr Finish Enamel{0xffffff,.36f,.73f},Pressed{0xc7c7c7,.39f,.68f},
    Inside{0x707070,.46f,.61f},Fold{0x464646,.52f,.52f};

// Каждый сектор — лист вокруг сквозного отверстия с завальцованной
// кромкой. Внешние границы соседних секторов совпадают в полярной сетке.
inline void Vent(Builder& B,int K)
{
    constexpr int Count=4*Steps;
    constexpr double Pitch=Builder::Circle/Windows;
    struct Point
    {
        double X,Y,Z;
        Point operator-(Point P) const {return {X-P.X,Y-P.Y,Z-P.Z};}
    };
    struct Ring {double Width,Height,Depth; Finish Coat;};
    // Первое и последнее кольцо — граница сектора от 10,4 до 16,4 см.
    constexpr Ring Profile[]={{0,0,0,Enamel},{2.15,2.14,0,Pressed},
        {1.95,1.94,-.052,Inside},{1.73,1.72,-.23,Fold},
        {1.68,1.67,-.52,Fold},{1.86,1.85,-.64,Inside},{0,0,-.64,Inside}};
    auto At=[&](Ring P,int J)
    {
        const double T=2.*(J%Steps)/Steps-1.;
        const double U[]={T,1.,-T,-1.},V[]={-1.,T,1.,-T};
        const int I=(J/Steps)%4;
        const double L=std::hypot(U[I],V[I]);
        const double R=13.4+V[I]*(P.Width ? P.Height/L : 3.);
        const double A=Pitch*(K+.5)+U[I]*(P.Width ? P.Width/(13.4*L) : Pitch*.5);
        const double H=4.30-.42*(R-10.4)+P.Depth;
        return Point{R*std::cos(A),H,R*std::sin(A)};
    };
    for (unsigned I=1;I<std::size(Profile);++I)
    {
        const auto Inner=Profile[I],Outer=Profile[I-1];
        const auto Base=Builder::Index(B.Mesh.Vertices.size());
        for (int J=0;J<Count;++J)
        {
            const auto D=At(Inner,J)-At(Outer,J);
            for (auto P:{Outer,Inner})
            {
                const auto Position=At(P,J);
                const auto T=At(P,J+1)-At(P,(J+Count-1)%Count);
                const Point N{T.Y*D.Z-T.Z*D.Y,T.Z*D.X-T.X*D.Z,T.X*D.Y-T.Y*D.X};
                const double L=std::hypot(N.X,N.Y,N.Z);
                B.Point(Position.X,Position.Y,Position.Z,N.X/L,N.Y/L,N.Z/L,Outer.Coat);
            }
            const auto A=Base+2*J,C=Base+2*((J+1)%Count);
            B.Mesh.Indices.insert(B.Mesh.Indices.end(),{A,A+1,C,C,A+1,C+1});
        }
    }
}

inline bool Build(int Corner,int Size,std::vector<FRefinedSection>& Storage,std::vector<FSection>& Rim)
{
    if (Corner<0 || Corner>3 || Size<0 || Size>3) return false;
    constexpr double Seats[]={21.9,23.7,18.9,21.3};
    const int Side=Corner%2 ? 1 : -1;
    std::vector<FRefinedSection> Next(3);
    Builder Face{Next[0],Side},Barrel{Next[1],Side},Hub{Next[2],Side};
    // Два буртика, полка с канавкой под вентиль и внутренняя бочка.
    // По радиусу обе кромки входят в борт шины на 2 мм, как у FactoryRim.
    struct Step {double Radius,Height; Finish Coat;};
    constexpr Step Lip[]={{19.10,7.525,Enamel},{19.,7.96,Enamel},{18.84,8.05,Enamel},
        {18.47,8.05,Enamel},{18.16,7.92,Pressed},{17.97,7.63,Pressed},
        {17.86,7.19,Pressed},{17.79,6.12,Pressed},{17.51,5.77,Enamel},
        {16.79,5.34,Enamel},{16.54,4.87,Pressed},{16.12,2.57,Inside},
        {16.10,-6.125,Inside},{18.05,-7.68,Pressed},{19.10,-7.68,Inside},
        {18.90,-6.88,Inside},{18.90,7.10,Inside},{19.10,7.525,Inside}};
    constexpr double Scale=PosadkaLineup::WheelScale(PosadkaLineup::Matiz);
    constexpr double Bore=3.455/Scale,Pitch=5.715/Scale;
    constexpr Step Plate[]={{10.40,4.30,Enamel},{9.95,4.47,Enamel},{9.44,4.50,Enamel},
        {8.99,4.36,Enamel},{8.49,3.89,Pressed},{8.03,3.28,Pressed},{7.64,3.11,Pressed},
        {Bore+.26,3.11,Pressed},{Bore,2.98,Inside},{Bore,2.47,Inside},{7.76,2.47,Inside},
        {8.49,2.78,Inside},{9.45,3.86,Inside},{9.95,3.83,Inside},{10.40,3.66,Inside}};
    const auto Turn=[](Builder& B,const auto& Shape)
    {
        for (unsigned I=1;I<std::size(Shape);++I)
        {
            const auto A=Shape[I-1],D=Shape[I];
            B.Band(A.Radius,A.Height,D.Radius,D.Height,Segments,A.Coat);
        }
    };
    Turn(Barrel,Lip);
    Turn(Face,Plate);
    for (int K=0;K<Windows;++K) Vent(Face,K);
    for (int I:{0,1}) for (auto& V:Next[I].Vertices)
        FactoryRim::Resize(V,Seats[2],Seats[Size]-Seats[2]);

    // Центральное отверстие 69,1 мм, четыре шпильки на окружности 114,3 мм.
    // При смене посадочного размера ступица и шестигранники не растягиваются.
    constexpr Finish Zinc{0x363937,.32f,.78f},Cap{0x161716,.49f,.47f};
    Hub.Band(Bore+.04,.09,Bore+.04,2.65,48,WheelTrim::Dark);
    Hub.Band(Bore+.04,2.65,3.24,2.98,48,Zinc);
    Hub.Band(3.24,2.98,2.75,2.98,48,WheelTrim::Dark);
    Hub.Band(2.75,2.98,2.55,3.32,48,Cap);
    Hub.Band(2.55,3.32,2.43,4.22,48,Cap);
    Hub.Band(2.43,4.22,2.18,4.51,48,Zinc);
    Hub.Band(2.18,4.51,0.,4.65,48,Cap);
    for (int I=0;I<4;++I)
    {
        const double Angle=Builder::Circle*I/4-.4;
        Hub.X=Pitch*std::cos(Angle);
        Hub.Z=Pitch*std::sin(Angle);
        Hub.Band(1.52,3.06,1.43,3.21,20,WheelTrim::Dark);
        Hub.Band(1.43,3.21,1.24,3.37,20,Zinc);
        Hub.Band(1.24,3.37,.91,3.37,20,WheelTrim::Dark);
        Hub.Band(1.09,3.31,1.09,4.70,6,Zinc);
        Hub.Band(1.09,4.70,.94,4.86,6,WheelTrim::Steel);
        Hub.Band(.94,4.86,.52,4.86,6,Zinc);
        Hub.Band(.52,4.86,.46,4.74,12,WheelTrim::Dark);
        Hub.Band(.46,4.74,0.,4.74,12,Cap);
    }
    Hub.Valve(Seats[Size]-1.22);
    Storage.swap(Next);
    Rim={Storage[0].View(14),Storage[1].View(15),Storage[2].View(1)};
    return true;
}
}
