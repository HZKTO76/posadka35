// №79. Измеряем положение билета относительно настоящих треугольников обивки.
#include "PosadkaHaltBody.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cassert>
#include <vector>

namespace X=PosadkaHalt;
struct Point {double X,Y,Z;};
struct Surface
{
    // На участке обивки под билетом индексируем треугольники по квадратам 1 см.
    std::array<std::array<std::vector<std::array<Point,3>>,32>,16> Grid;
    Surface()
    {
        const auto M=X::Part({},X::Cot);
        for (size_t I=0;I<M.Indices.size();I+=3)
        {
            std::array<Point,3> Tri{};
            for (int J=0;J<3;++J)
            {
                const auto [A,B,C]=M.Vertices[M.Indices[I+J]].Position;
                Tri[J]={A,B,C};
            }
            if (!std::all_of(Tri.begin(),Tri.end(),[](Point P) {
                return P.Z>59. && P.X>=18. && P.X<=34. && P.Y>23. && P.Y<55.;
            })) continue;
            const auto [A,B,C]=Tri;
            for (int X0=int(std::min({A.X,B.X,C.X}));X0<=int(std::max({A.X,B.X,C.X}));++X0)
                for (int Y0=int(std::min({A.Y,B.Y,C.Y}));Y0<=int(std::max({A.Y,B.Y,C.Y}));++Y0)
                    Grid.at(X0-18).at(Y0-23).push_back(Tri);
        }
    }
    double Height(double X0,double Y0) const
    {
        for (const auto& [A,B,C]:Grid.at(int(X0)-18).at(int(Y0)-23))
        {
            const auto Cross=[](Point P,Point Q,Point R)
            {
                return (Q.X-P.X)*(R.Y-P.Y)-(Q.Y-P.Y)*(R.X-P.X);
            };
            const Point Q{X0,Y0,0.};
            const double D=Cross(A,B,C);
            if (std::abs(D)<1.e-10) continue;
            const double U=Cross(A,B,Q)/D,V=Cross(A,Q,C)/D;
            if (std::min({U,V,1.-U-V})>-1.e-6) return A.Z+(B.Z-A.Z)*V+(C.Z-A.Z)*U;
        }
        assert(false);
        return 0.;
    }
};

int main()
{
    Surface Cot;
    X::Take V;
    V.Now=X::Phase::After;
    V.Pick=1;V.Caught=true;
    std::puts("hz,prop,first_contact_ms,min_cm,max_rest_cm,below_rest");
    for (auto Prop:{X::Ticket,X::TearOff})
    {
        const auto M=X::Part(V,Prop);
        for (int Hz:{30,60,120})
        {
            double Min=10.,Max=-10.;
            int Contact=-1,Below=0;
            for (int I=int(std::ceil(X::PaperRelease*Hz));I<=4*Hz;++I)
            {
                V.T=double(I)/Hz;
                const auto P=X::Place(V,Prop);
                const double A=X::Pitch(V,Prop)*std::numbers::pi/180.;
                const double C=std::cos(A),S=std::sin(A);
                const auto Q=X::Place(V,X::Ticket);
                assert(P.X==Q.X && P.Y==Q.Y && P.Z==Q.Z && X::Pitch(V,X::Ticket)==X::Pitch(V,Prop));
                // В покое, в полёте и на касании проверяем все вершины,
                // в том числе обратную сторону, печать, перфорацию и углы.
                const bool Rest=I==4*Hz;
                double Low=10.;
                for (const auto& U:M.Vertices)
                {
                    const auto [X0,Y0,Z0]=U.Position;
                    const auto W=X::Slip(V).Point({X0,Y0,Z0});
                    assert(std::abs(W.Z-(P.Z+X0*S+Z0*C))<1.e-5);
                    assert(X::Turn(V,Prop)==X::Turn(V,X::Ticket));
                    if (W.Z>70.) continue;
                    const double D=W.Z-Cot.Height(W.X,W.Y);
                    Low=std::min(Low,D);
                    if (Rest)
                    {
                        Max=std::max(Max,D);
                        Below+=D<0.;
                    }
                }
                Min=std::min(Min,Low);
                if (Low<=.06 && Contact<0) Contact=I;
            }
            std::printf("%d,%d,%d,%.5f,%.5f,%d\n",Hz,Prop,Contact<0 ? -1:Contact*1000/Hz,Min,Max,Below);
            std::fflush(stdout);
#ifndef P35_ACTING_BASELINE
            assert(Min>=0. && Min<.03 && Max<.40 && !Below);
            assert(Contact*1000==2700*Hz);
#endif
        }
    }
}
