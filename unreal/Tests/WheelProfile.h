// Профиль вращения по треугольникам P35M. Общий для обода, тормоза и привода.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>
namespace WheelProfile
{
constexpr int Resolution=100; // полосы 0,1 мм
constexpr int Count=26*Resolution;
constexpr double Big=100.;
using Profile=std::array<double,Count>;

struct Point
{
    double X,Y,Z,Travel=0.;
    double R2() const { return X*X+Z*Z; }
    Point At(Point B,double H) const
    {
        const double T=(H-Y)/(B.Y-Y);
        return {X+(B.X-X)*T,H,Z+(B.Z-Z)*T,Travel+(B.Travel-Travel)*T};
    }
};

struct Polygon
{
    Point V[8]{};
    int N=0;
    Polygon Clip(double H,bool Above) const
    {
        Polygon Out;
        Point A=V[N-1];
        for (int I=0;I<N;++I)
        {
            const Point B=V[I];
            if ((A.Y<H && B.Y>H) || (A.Y>H && B.Y<H)) Out.V[Out.N++]=A.At(B,H);
            if (Above ? B.Y>=H : B.Y<=H) Out.V[Out.N++]=B;
            A=B;
        }
        return Out;
    }

    // В плоскости XZ минимум может оказаться внутри ребра или всей
    // грани. Радиусы трёх исходных вершин для этого недостаточны.
    std::pair<int,int> Span() const
    {
        double L=1.e8,H=0.,Margin=0.;
        bool AllPositive=N>=3,AllNegative=N>=3;
        auto A=V[N-1];
        for (int I=0;I<N;++I)
        {
            const auto B=V[I];
            Margin=std::max(Margin,B.Travel);
            const double Side=A.X*B.Z-A.Z*B.X;
            AllPositive&=Side>0.;
            AllNegative&=Side<0.;
            const double DX=B.X-A.X,DZ=B.Z-A.Z,Len=DX*DX+DZ*DZ;
            const double D=-(DX*A.X+DZ*A.Z);
            L=std::min(L,D>0. && D<Len ? Side*Side/Len : B.R2());
            H=std::max(H,B.R2());
            A=B;
        }
        const int First=AllPositive || AllNegative ? 0 : std::max(0,int(std::floor((std::sqrt(L)-Margin)*Resolution-1.e-7)));
        return {First,int(std::floor((std::sqrt(H)+Margin)*Resolution+1.e-7))};
    }
};

template<std::size_t Size>
void Add(std::array<double,Size>& Face,const Polygon& Tri,bool Rim)
{
    const auto [A,B,C]=std::array{Tri.V[0].Y,Tri.V[1].Y,Tri.V[2].Y};
    const double Low=std::min({A,B,C}),High=std::max({A,B,C});
    const auto [First,Last]=Tri.Span();
    if (Last>=int(Size) || First>Last || Low<-40. || High>40.) throw std::runtime_error("bad profile");
    const double Bound=Rim ? Low : -High;
    // Все полосы уже загорожены более близкой к соседней детали стенкой.
    if (std::all_of(Face.begin()+First,Face.begin()+Last+1,[&](double D){return D<=Bound;})) return;
    const int Start=int(std::floor(Low*Resolution)),End=int(std::floor(High*Resolution));
    for (int K=Start;K<=End;++K)
    {
        const double Min=double(K)/Resolution,Max=double(K+1)/Resolution;
        auto P=Tri;
        if (Min>Low) P=P.Clip(Min,true);
        if (Max<High && P.N) P=P.Clip(Max,false);
        if (!P.N) continue;
        const auto [Lo,Hi]=P.Span();
        const double Depth=Rim ? std::max(Min,Low) : -std::min(Max,High);
        if (Lo<0 || Hi>=int(Size)) throw std::runtime_error("bad clipped triangle");
        for (int J=Lo;J<=Hi;++J) Face[J]=std::min(Face[J],Depth);
    }
}
}
