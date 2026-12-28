// Штамповки Daewoo и ВАЗ-2108/09/099. Лицевая часть и закраина красятся отдельно,
// крепёж и вентиль остаются на диске при смене эмали. Сантиметры, +Y вправо.
#pragma once
#include "P35WheelTrim.h"
#include "P35Coachwork.h"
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
template<bool Samara>
inline constexpr int VentCount=Samara ? 6 : Windows;
template<bool Samara>
inline constexpr int VentSteps=Samara ? 20 : Steps;
template<bool Samara=false>
inline void Vent(Builder& B,int K)
{
    constexpr int Samples=VentSteps<Samara>,Count=4*Samples;
    constexpr double Pitch=Builder::Circle/VentCount<Samara>;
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
        const double T=2.*(J%Samples)/Samples-1.;
        const double U[]={T,1.,-T,-1.},V[]={-1.,T,1.,-T};
        const int I=(J/Samples)%4;
        // Шесть продолговатых вырезов 2108 следуют дуге обода. На границе
        // сектора сохраняем общие вершины с соседями и центральной тарелкой.
        const double L=Samara ? std::sqrt(std::hypot(U[I]*U[I],V[I]*V[I])) : std::hypot(U[I],V[I]);
        const double R=13.4+V[I]*(P.Width ? P.Height*(Samara ? .89 : 1.)/L : 3.);
        const double W=P.Width+(Samara ? 2.06 : 0.);
        const double A=Pitch*(K+.5)+U[I]*(P.Width ? W/(13.4*L) : Pitch*.5);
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

// Колпак R13 защёлкивается в полку штамповки. Тёмный металл виден
// сквозь пять отверстий, крепления и ступица остаются под пластиком.
// На Tico SX почти сплошной выпуклый колпак с восемью узкими
// окнами у обода. На T100 шесть перемычек расходятся от малой ступицы.
template<int Model=PosadkaLineup::Matiz>
inline void WheelCover(Builder B)
{
    using Coachwork::V3;
    constexpr bool Tico=Model==PosadkaLineup::Tico,Lanos=Model==PosadkaLineup::Lanos;
    constexpr int Count=Tico ? 8 : Lanos ? 6 : 5,Samples=20,Divisions=Count*Samples;
    constexpr double Pitch=Builder::Circle/Count;
    // Паз под вентиль приходится на середину перемычки.
    constexpr double Phase=double((Divisions*32+50)/100)*Builder::Circle/Divisions;
    constexpr Finish Silver{0xabb1b5,.38f,.28f},Edge{0xc3c7c8,.32f,.33f},
        Shadow{0x54585b,.48f,.16f},Back{0x282a2b,.56f,.09f};
    constexpr double Inner=Tico ? 10.6 : Lanos ? 7.65 : 8.8,Outer=16.6,Wall=.39;
    const auto Dome=[](double R)
    {
        if constexpr (Tico) return 7.09+.85*Coachwork::Step(16.,9.,R)-.16*Coachwork::Ridge(R-11.5,.52);
        if constexpr (Lanos) return 6.98+1.24*Coachwork::Step(16.6,7.65,R);
        return 8.28-.0051*R*R;
    };
    const auto Polar=[](double R,double A,double H){return V3{R*std::cos(A),H,R*std::sin(A)};};
    // Общие нормали закруглённой кромки и внутренней стенки отверстия.
    const auto Loop=[&](const auto& Rows,int N,auto At)
    {
        const auto Base=Builder::Index(B.Mesh.Vertices.size());
        const int Last=int(std::size(Rows))-1;
        for (int I=0;I<=Last;++I) for (int J=0;J<N;++J)
        {
            const auto P=At(Rows[I],J);
            const auto T=At(Rows[I],(J+1)%N)-At(Rows[I],(J+N-1)%N);
            const auto D=At(Rows[std::min(Last,I+1)],J)-At(Rows[std::max(0,I-1)],J);
            const auto Normal=T.Cross(D);
            const double L=std::sqrt(Normal.Dot(Normal));
            B.Point(P.X,P.Y,P.Z,Normal.X/L,Normal.Y/L,Normal.Z/L,Rows[I].Coat);
            if (I==Last) continue;
            const auto A=Base+I*N+J,C=Base+I*N+(J+1)%N;
            B.Mesh.Indices.insert(B.Mesh.Indices.end(),{A,A+N,C,C,A+N,C+N});
        }
    };
    struct Fillet {double Blend,Size,Depth; Finish Coat;};
    constexpr Fillet Mouth[]={{0,1.,0,Silver},{.56,1.18,0,Silver},
        {1.,1.18,0,Silver},{1.,1.075,.046,Edge},{1.,1.016,.215,Silver},
        {1.,1.,.52,Shadow},{1.,1.037,.716,Back},{1.,1.109,.701,Back},
        {1.,1.18,Wall,Back},{.56,1.18,Wall,Back},{0,1.,Wall,Back}};
    for (int K=0;K<Count;++K)
    {
        Loop(Mouth,4*Samples,[&](Fillet Ring,int J)
        {
            // Из прямоугольника в развёртке сектора строим каплевидный
            // проём. Скос и ширина плавно меняются вдоль длинной оси.
            const double T=2.*(J%Samples)/Samples-1.;
            const double U[]={T,1.,-T,-1.},V[]={-1.,T,1.,-T};
            const double X=U[J/Samples],Z=V[J/Samples],L=std::hypot(X,Z);
            // Суперэллипс оставляет прямые участки между скруглениями.
            const double Norm=Tico ? std::sqrt(std::hypot(X*X,Z*Z)) : L;
            const double U0=X/Norm,V0=Z/Norm;
            const double Slot=Tico ? 14.23+.91*Ring.Size*V0 : Lanos ? 12.35+3.14*Ring.Size*V0 :
                12.93+.44*U0+2.14*Ring.Size*V0*(1.+.34*U0);
            const double R=std::lerp(std::lerp(Inner,Outer,.5+.5*Z),Slot,Ring.Blend);
            const double Width=Tico ? .231 : Lanos ? .325+.037*V0 : .359;
            const double A=Phase+Pitch*(K+.5)+std::lerp(X*Pitch*.5,Width*Ring.Size*U0,Ring.Blend);
            return Polar(R,A,Dome(R)-Ring.Depth);
        });
    }
    // Контакт с конической полкой под канавкой обода. У вентиля
    // кромка плавно уходит внутрь, оставляя доступ к ниппелю.
    struct Step {double Radius,Height; Finish Coat;};
    const Step Rim[]={{Outer,Dome(Outer)-Wall,Back},{16.67,5.60,Back},
        {16.76,5.35,Back},{16.90,5.411,Shadow},{17.04,5.88,Shadow},
        {17.49,6.32,Silver},{17.47,6.61,Silver},{17.31,6.83,Edge},
        {17.06,6.91,Silver},{Outer,Dome(Outer),Silver}};
    Loop(Rim,Divisions,[&](Step Row,int J)
    {
        const double A=Builder::Circle*J/Divisions;
        const double S=Coachwork::Step(.045,.16,std::abs(A-2.));
        const double R=std::lerp(std::min(Row.Radius,16.96),Row.Radius,S);
        return Polar(R,A,Row.Height);
    });
    // Неглубокий пояс под круглой центральной выштамповкой.
    const Step Centre[]={{Inner,Dome(Inner),Silver},{Tico ? 9.65 : 7.05,Tico ? 8.17 : 8.03,Silver},
        {5.07,8.15,Silver},{4.58,8.14,Silver},{4.39,8.075,Shadow},
        {4.29,8.08,Silver},{4.16,8.24,Edge},{3.81,8.38,Silver},
        {2.94,8.45,Silver},{1.83,8.48,Silver},{0,8.5,Silver}};
    const Step Small[]={{Inner,Dome(Inner),Silver},{9.9,8.21,Edge},{9.51,8.26,Silver},{8.5,8.23,Silver},
        {8.28,8.10,Shadow},{8.10,8.06,Shadow},{7.93,8.21,Edge},{7.60,8.32,Silver},
        {6.32,8.47,Silver},{4.41,8.57,Silver},{2.53,8.59,Silver},{0,8.61,Silver}};
    if constexpr (Tico)
    {
        for (unsigned I=1;I<std::size(Small);++I)
        {
            const auto A=Small[I-1],D=Small[I];
            B.Band(A.Radius,A.Height,D.Radius,D.Height,Divisions,A.Coat);
        }
    }
    else for (unsigned I=1;I<std::size(Centre);++I)
    {
        const auto A=Centre[I-1],D=Centre[I];
        B.Band(A.Radius,A.Height,D.Radius,D.Height,Divisions,A.Coat);
    }
    Builder InsideFace{B.Mesh,-B.Side};
    InsideFace.Band(Inner,Wall-Dome(Inner),0.,-7.74,Divisions,Back);
}

template<int Model=PosadkaLineup::Matiz>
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
        // Кольцо на границе изгиба RIM_CONTACT. Иначе треугольники от
        // одной закраины до другой утянут за собой середину бочки.
        {18.90,-6.88,Inside},{18.90,5.40,Inside},{18.90,7.10,Inside},{19.10,7.525,Inside}};
    constexpr double Scale=PosadkaLineup::WheelScale(Model);
    constexpr bool Samara=PosadkaLineup::Samara(Model);
    constexpr double Bore=(Samara ? 2.93 : Model==PosadkaLineup::Lanos ? 2.83 : 3.455)/Scale;
    constexpr double Pitch=(Samara ? 4.9 : Model==PosadkaLineup::Lanos ? 5. : 5.715)/Scale;
    constexpr Step Plate[]={{10.40,4.30,Enamel},{9.95,4.47,Enamel},{9.44,4.50,Enamel},
        {8.99,4.36,Enamel},{8.49,3.89,Pressed},{8.03,3.28,Pressed},{7.64,3.11,Pressed},
        {Bore+.26,3.11,Pressed},{Bore,2.98,Inside},{Bore,2.47,Inside},{7.76,2.47,Inside},
        {8.49,2.78,Inside},{9.45,3.86,Inside},{9.95,3.83,Inside},{10.40,3.66,Inside}};
    const auto Turn=[](Builder& B,const auto& Shape)
    {
        for (unsigned I=1;I<std::size(Shape);++I)
        {
            const auto A=Shape[I-1],D=Shape[I];
            B.Band(A.Radius,A.Height,D.Radius,D.Height,VentCount<Samara>*VentSteps<Samara>,A.Coat);
        }
    };
    Turn(Barrel,Lip);
    Turn(Face,Plate);
    for (int K=0;K<VentCount<Samara>;++K) Vent<Samara>(Face,K);
    for (int I:{0,1}) for (auto& V:Next[I].Vertices)
        FactoryRim::Resize(V,Seats[2],Seats[Size]-Seats[2]);

    // Центровочное отверстие, пыльник ступицы и четыре крепления на штатной окружности.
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
    if constexpr (Samara)
    {
        // Углубления между болтами и кольцевой край штамповки под направляющие.
        for (int I=0;I<4;++I)
        {
            const double A=Builder::Circle*(I+.5)/4-.4;
            Hub.X=5.98*std::cos(A);
            Hub.Z=5.98*std::sin(A);
            Hub.Band(.92,3.09,.76,3.28,24,WheelTrim::Steel);
            Hub.Band(.76,3.28,.64,3.15,24,Zinc);
            Hub.Band(.64,3.15,0.,3.13,24,WheelTrim::Dark);
        }
        Hub.X=Hub.Z=0.;
    }
    Hub.Valve(Seats[Size]-1.22);
    if constexpr (!Samara)
        if (Size==2) WheelCover<Model>({Next[2],Side});
    Storage.swap(Next);
    Rim={Storage[0].View(14),Storage[1].View(15),Storage[2].View(1)};
    return true;
}
}
