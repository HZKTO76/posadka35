// Штатное пятиветвевое литьё. Сохраняем ступицу, наружную полку и заднюю бочку.
// У каждого окна непрерывная фаска, в том числе на дугах между соседними спицами.
#pragma once
#include "P35Refine.h"
#include <array>
#include <numbers>

namespace PosadkaBake::CastSpokes
{
constexpr double Degree=std::numbers::pi/180.;
struct Station { double R,Half; };
// Радиус и угловая полуширина ветви. Касательная на концах переходит
// в окружность. Шаг 4,5° на примыкающих кольцах совпадает с исходной сеткой.
constexpr Station Profile[]={
    {6.15,18},{6.20,16.3},{6.34,15.1},{6.6,14.2},{7.22625,13.8},
    {9.37875,12.6},{11.53125,11.4},{13.68375,10.2},{14.76,9.6},
    {15.375,9.25},{15.83625,9},{16.9125,8.4},{17.4,8.35},{17.95,8.85},
    {18.42,9.9},{18.75,11.6},{18.94,13.7},{19.035,15.8},{19.065,18}};
constexpr int Steps=std::size(Profile)-1,Across=8;
inline double Smooth(double X)
{
    X=std::clamp(X,0.,1.);
    return X*X*(3.-2.*X);
}
inline double Height(double R,double S)
{
    const double Q=R/20.5;
    const double Dish=.675+3.*Q*Q+1.8*Smooth(4.*Q-3.);
    return Dish+(1.-S*S)*Smooth((R-6.15)/2.65)*Smooth((19.065-R)/2.99);
}

// Вычисляем нормаль по производным продольного и поперечного профилей.
// Перед обеими полками выпуклость гаснет, на стыках нет ступеньки по высоте.
inline FVertex Top(int Side,int I,double Centre,double S)
{
    const auto [R,Half]=Profile[I];
    const auto [R0,A0]=Profile[std::max(I-1,0)];
    const auto [R1,A1]=Profile[std::min(I+1,Steps)];
    constexpr double E=.0001;
    const double Phi=(Centre+S*Half)*Degree,C=std::cos(Phi),D=std::sin(Phi);
    const double H=Height(R,S);
    const double Arc=(Height(R,S+E)-Height(R,S-E))/(2.*E*R*Half*Degree);
    const double Slope=(Height(R+E,S)-Height(R-E,S))/(2.*E)-Arc*R*S*Degree*(A1-A0)/(R1-R0);
    const double L=std::hypot(1.,Slope,Arc);
    return {{float(Side*R*C),float(Side*H),float(R*D)},
            {float(Side*(Arc*D-Slope*C)/L),float(Side/L),float((-Arc*C-Slope*D)/L)},
            {-12.30f,-12.83f},{128,128,128,255}};
}

inline bool Build(FRefinedSection& Mesh,int Side)
{
    // P35M хранит по три независимые вершины на грань. Переписываем только
    // известные лицевые грани и стенки, оставляя адреса остальных без изменений.
    std::vector<std::uint32_t> Original;
    for (unsigned I=0;I<Mesh.Indices.size();I+=3)
    {
        bool Spoke=true;
        for (unsigned J=I;J<I+3;++J)
        {
            if (Mesh.Indices[J]!=J) return false;
            const auto& V=Mesh.Vertices[J];
            const double R=std::hypot(V.Position[0],V.Position[2]);
            Spoke&=(V.Color[0]==96 || V.Color[0]==128) && R>6.149 && R<19.066;
        }
        if (Spoke) Original.insert(Original.end(),{I,I+1,I+2});
    }
    if (Original.size()!=5*12*10*6) return false;
    unsigned Used=0;
    auto Put=[&](const FVertex& V)
    {
        if (Used<Original.size()) Mesh.Vertices[Original[Used++]]=V;
        else
        {
            Mesh.Indices.push_back(std::uint32_t(Mesh.Vertices.size()));
            Mesh.Vertices.push_back(V);
        }
    };
    auto Quad=[&](const FVertex& A,const FVertex& B,const FVertex& C,const FVertex& D)
    {
        Put(A); Put(B); Put(C);
        Put(C); Put(B); Put(D);
    };

    for (int K=0;K<5;++K)
    {
        const double Centre=72.*K;
        FVertex Face[Steps+1][Across+1];
        for (int I=0;I<=Steps;++I)
        for (int J=0;J<=Across;++J)
            Face[I][J]=Top(Side,I,Centre,2.*J/Across-1.);
        for (int I=0;I<Steps;++I)
        for (int J=0;J<Across;++J)
            Quad(Face[I][J],Face[I+1][J],Face[I][J+1],Face[I+1][J+1]);

        // Замкнутый контур окна. Фаска шириной 1,3 мм и глубиной 1,6 мм
        // обращена внутрь отверстия. Стенка продолжается до штатной глубины 24 мм.
        constexpr int Count=2*(Steps+Across);
        std::array<FVertex,Count> Border,Bevel,Back;
        for (int I=0;I<Steps;++I)
        {
            Border[I]=Face[I][Across];
            Border[Steps+Across+I]=Top(Side,Steps-I,Centre+72.,-1.);
        }
        for (int J=0;J<Across;++J)
        {
            Border[Steps+J]=Top(Side,Steps,Centre+36.,2.*J/Across-1.);
            Border[2*Steps+Across+J]=Top(Side,0,Centre+36.,1.-2.*J/Across);
        }
        for (int I=0;I<Count;++I)
        {
            const auto* P=Border[(I+Count-1)%Count].Position;
            const auto* Q=Border[I].Position;
            const auto* T=Border[(I+1)%Count].Position;
            const double L0=std::hypot(Q[0]-P[0],Q[2]-P[2]),L1=std::hypot(T[0]-Q[0],T[2]-Q[2]);
            const double X=(Q[0]-P[0])/L0+(T[0]-Q[0])/L1,Z=(Q[2]-P[2])/L0+(T[2]-Q[2])/L1;
            const double L=std::hypot(X,Z),NX=-Side*Z/L,NZ=Side*X/L;
            auto& B=Bevel[I];
            B=Border[I];
            B.Position[0]+=float(.13*NX);
            B.Position[1]-=float(Side*.16);
            B.Position[2]+=float(.13*NZ);
            B.Normal[0]=float(NX); B.Normal[1]=0; B.Normal[2]=float(NZ);
            B.Color[0]=B.Color[1]=B.Color[2]=96;
            Back[I]=B;
            Back[I].Position[1]=float(Q[1]-Side*2.4);
        }
        for (int I=0;I<Count;++I)
        {
            const int J=(I+1)%Count;
            Quad(Border[I],Border[J],Bevel[I],Bevel[J]);
            Quad(Bevel[I],Bevel[J],Back[I],Back[J]);
        }
    }
    return Used==Original.size();
}
}
