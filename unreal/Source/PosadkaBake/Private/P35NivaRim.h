// 21214. Размеры в локальных сантиметрах до масштабирования колеса.
#pragma once
#include "P35WheelTrim.h"
#include "P35Coachwork.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::NivaRim
{
using WheelTrim::Builder;
using WheelTrim::Finish;
inline constexpr int Windows=12,Steps=10,Segments=Windows*Steps;
inline constexpr double Scale=PosadkaLineup::WheelScale(PosadkaNiva::Model);
inline constexpr double Bore=4.9/Scale,Pitch=6.985/Scale;
inline constexpr Finish Paint{0xffffff,.34f,.69f},Pressed{0xd1d1d1,.39f,.64f},
    Inside{0x696969,.47f,.58f},Fold{0x333333,.51f,.53f};

inline constexpr double Dish(double R)
{
    const double T=R-10.75;
    return 6.47-.15*T-.074*T*T;
}

// Сетка одного сектора идёт от наружной поверхности по радиусу
// закругления внутрь пробивки и обратно по изнанке стального листа.
inline void Vent(Builder B,int K)
{
    using Coachwork::V3;
    constexpr int Count=4*Steps;
    constexpr double Angle=Builder::Circle/Windows;
    struct Row {double Size,Depth; Finish Coat;};
    constexpr Row Profile[]={{0,0,Paint},{2.02,0,Paint},{1.76,0,Paint},
        {1.59,.045,Pressed},{1.48,.16,Inside},{1.455,.32,Fold},
        {1.50,.437,Fold},{1.63,.48,Inside},{2.02,.48,Inside},{0,.48,Inside}};
    const auto At=[&](int I,int J)
    {
        const auto P=Profile[I];
        const double T=2.*(J%Steps)/Steps-1.;
        const double U[]={T,1.,-T,-1.},V[]={-1.,T,1.,-T};
        const double X=U[J/Steps],Z=V[J/Steps],L=std::hypot(X,Z);
        const double R=P.Size ? 13.85+Z*P.Size/L : 13.55+2.8*Z;
        const double A=Angle*(K+.5)+X*(P.Size ? P.Size/(13.85*L) : Angle*.5);
        return V3{R*std::cos(A),Dish(R)-P.Depth,R*std::sin(A)};
    };
    const auto Base=Builder::Index(B.Mesh.Vertices.size());
    constexpr int Last=int(std::size(Profile))-1;
    for (int I=0;I<=Last;++I) for (int J=0;J<Count;++J)
    {
        const auto P=At(I,J);
        const auto T=At(I,(J+1)%Count)-At(I,(J+Count-1)%Count);
        const auto D=At(std::min(Last,I+1),J)-At(std::max(0,I-1),J);
        auto N=T.Cross(D);
        // По краям соседние сектора используют одну аналитическую нормаль.
        if (!I || I==Last)
        {
            const double R=std::hypot(P.X,P.Z),S=I ? -1. : 1.;
            const double Slope=S*(.15+.148*(R-10.75))/R;
            N={P.X*Slope,S,P.Z*Slope};
        }
        const double L=std::sqrt(N.Dot(N));
        B.Point(P.X,P.Y,P.Z,N.X/L,N.Y/L,N.Z/L,Profile[I].Coat);
        if (I==Last) continue;
        const auto A=Base+I*Count+J,C=Base+I*Count+(J+1)%Count;
        B.Mesh.Indices.insert(B.Mesh.Indices.end(),{A,A+Count,C,C,A+Count,C+Count});
    }
}

inline bool Build(int Corner,int Size,std::vector<FRefinedSection>& Storage,std::vector<FSection>& Rim)
{
    if (Corner<0 || Corner>3 || Size<0 || Size>3) return false;
    constexpr double Seats[]={21.9,23.7,18.9,21.3};
    const int Side=Corner%2 ? 1 : -1;
    std::vector<FRefinedSection> Next(3);
    Builder Face{Next[0],Side},Barrel{Next[1],Side},Hub{Next[2],Side};
    struct Step {double R,H; Finish Coat;};
    const auto Turn=[](Builder B,const auto& Shape)
    {
        for (unsigned I=1;I<std::size(Shape);++I)
        {
            const auto A=Shape[I-1],D=Shape[I];
            B.Band(A.R,A.H,D.R,D.H,Segments,A.Coat);
        }
    };
    // Обе закраины и полка повторяют посадку общей шины 2106.
    constexpr Step Lip[]={{19.1,7.525,Paint},{19.,7.94,Paint},{18.83,8.05,Paint},
        {18.42,8.05,Paint},{18.18,7.97,Paint},{17.92,7.73,Pressed},
        {17.8,7.525,Pressed},{17.66,6.13,Pressed},{17.5,5.775,Paint},
        {16.7,5.25,Paint},{16.52,4.9,Pressed},{16.1,2.566,Inside},
        {16.1,-6.125,Inside},{18.06,-7.68,Pressed},{19.1,-7.68,Inside},
        // Ограничитель изгиба наружной закраины, как у MatizRim.
        {18.9,-6.86,Inside},{18.9,5.4,Inside},{18.9,7.07,Inside},{19.1,7.525,Inside}};
    constexpr Step Plate[]={{10.75,Dish(10.75),Paint},{10.26,6.49,Paint},
        {9.82,6.43,Paint},{9.48,6.28,Paint},{9.12,5.98,Paint},{8.76,5.38,Paint},
        {8.45,4.56,Pressed},{8.22,4.15,Pressed},{7.95,3.97,Pressed},
        {7.62,3.89,Paint},{Bore+.23,3.89,Pressed},{Bore,3.72,Inside},
        {Bore,3.41,Inside},{7.8,3.41,Inside},{8.49,3.79,Inside},
        {9.21,5.37,Inside},{9.84,5.92,Inside},{10.26,6.01,Inside},
        {10.75,Dish(10.75)-.48,Inside}};
    Turn(Barrel,Lip);
    Turn(Face,Plate);
    for (int I=0;I<Windows;++I) Vent(Face,I);
    Face.Band(16.35,Dish(16.35)-.48,16.35,Dish(16.35),Segments,Inside);
    for (int I:{0,1}) for (auto& V:Next[I].Vertices)
        FactoryRim::Resize(V,Seats[2],Seats[Size]-Seats[2]);

    // Небольшая стальная крышка ступицы. Пять открытых гаек под ключ
    // 19 мм и шпильки остаются на окружности 139,7 мм на любом ободе.
    constexpr Finish Zinc{0x767875,.35f,.76f},Cap{0x999d9f,.42f,.6f};
    // Втулка проходит внутри отверстия Ø98, буртик уже над фаской.
    Hub.Band(Bore-.015,.02,Bore-.015,3.84,48,WheelTrim::Dark);
    Hub.Band(Bore-.015,3.84,Bore+.07,3.84,48,WheelTrim::Dark);
    Hub.Band(Bore+.07,3.84,Bore+.07,3.90,48,WheelTrim::Steel);
    Hub.Band(Bore+.07,3.90,3.91,4.05,48,Zinc);
    Hub.Band(3.91,4.05,3.63,4.05,48,WheelTrim::Dark);
    Hub.Band(3.63,4.05,3.56,4.26,48,WheelTrim::Steel);
    Hub.Band(3.56,4.26,3.49,5.68,48,Cap);
    Hub.Band(3.49,5.68,3.36,5.98,48,Cap);
    Hub.Band(3.36,5.98,3.12,6.15,48,Cap);
    Hub.Band(3.12,6.15,2.73,6.23,48,Cap);
    Hub.Band(2.73,6.23,0,6.31,48,Cap);
    constexpr double Hex=1.9/(1.7320508075688772*Scale);
    for (int I=0;I<5;++I)
    {
        const double A=Builder::Circle*(I+.25)/5;
        Hub.X=Pitch*std::cos(A);
        Hub.Z=Pitch*std::sin(A);
        Hub.Band(1.51,3.86,1.38,4.02,24,WheelTrim::Steel);
        Hub.Band(1.38,4.02,1.22,4.08,24,Zinc);
        Hub.Band(1.22,4.08,1.04,4.08,24,WheelTrim::Steel);
        Hub.Band(1.04,4.08,.82,3.97,24,WheelTrim::Dark);
        Hub.Band(.91,3.95,.99,4.23,18,Zinc);
        Hub.Band(.99,4.23,.74,4.23,18,WheelTrim::Steel);
        Hub.Band(Hex,4.21,Hex,5.24,6,Zinc);
        Hub.Band(Hex,5.24,.77,5.36,6,WheelTrim::Alloy);
        Hub.Band(.77,5.36,.48,5.36,6,Zinc);
        Hub.Band(.48,5.36,.43,5.25,18,WheelTrim::Dark);
        Hub.Band(.43,5.25,0.,5.25,18,WheelTrim::Steel);
    }
    Hub.Valve(Seats[Size]-1.22);
    Storage.swap(Next);
    Rim={Storage[0].View(14),Storage[1].View(15),Storage[2].View(1)};
    return true;
}
}
