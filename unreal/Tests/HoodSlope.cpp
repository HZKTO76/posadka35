// c++ -std=c++20 -O2 -ISource/Posadka35 Tests/HoodSlope.cpp -o slope
#include "PosadkaHoodSlide.h"
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace
{
using namespace PosadkaPanels;
struct Fixture final : Scene
{
    Vec N{};
    mutable int Calls=0;
    bool Trace(Vec,Vec,Plane&) const override {return false;}
    bool TraceHood(Vec A,Vec B,unsigned Key,Plane& Out) const override
    {
        const auto U=A.Dot(N),V=B.Dot(N);
        if (Key!=17 || !(U>0. && V<0.)) return false;
        Out={A+(B-A)*(U/(U-V)),N};
        ++Calls;
        return true;
    }
};
struct Axes
{
    Vec Origin,Right{1,0,0},Up{0,1,0},Forward{0,0,1};
    Vec Apply(Vec V) const {return V;}
};
// One stationary plane through world zero per strike. Move the deformed
// sample into the plane by 48.5 to 203.5 mm and measure actual response.
void Strike(HoodSlide& S,Vec P,Vec N,double Depth)
{
    Fixture PlaneTest;
    PlaneTest.N=N;
    const Vec At=P+S.Shift(P);
    const Axes R{N*(-Depth)-At};
    S.Start({{{},N},17},40.);
    S.Follow(PlaneTest,1./120.,R,[&](auto Visit){Visit(P,At);return true;});
    if (PlaneTest.Calls!=1 || !S.Version()) throw std::runtime_error("plane missing");
}
std::uint32_t Seed=35;
double Draw()
{
    Seed=1664525u*Seed+1013904223u;
    return double(Seed)/4294967296.;
}
struct Stats
{
    int Reversed=0;
    double Peak=0.,Min=1.;
    void Sample(Vec Edge,Vec Change)
    {
        const double Length2=Edge.Squared();
        const double Along=1.+Change.Dot(Edge)/Length2;
        const double Slope=std::sqrt(Change.Squared()/Length2);
        if (!std::isfinite(Along) || !std::isfinite(Slope)) throw std::runtime_error("invalid field");
        Reversed+=Along<0.;
        Min=std::min(Min,Along);
        Peak=std::max(Peak,Slope);
    }
};
}
int main(int argc,char** argv)
{
    const bool Before=argc==2 && std::string_view(argv[1])=="--baseline";
    if (argc!=1 && !Before) return 2;
    constexpr double Tau=2.*std::numbers::pi;
    Stats Total;
    std::cout<<"series,attempts,varied_normals,revisions,segments,reversed,min_ratio,peak_slope\n"<<std::setprecision(12);
    for (int I=0;I<2000;++I)
    {
        HoodSlide Sheet;
        const bool Varied=I%3!=0;
        const int Count=1+I%6;
        for (int J=0;J<Count;++J)
        {
            const double R=.45*Draw();
            const double Angle=Draw()*Tau;
            const double A=Varied ? Draw()*Tau:0.;
            const double Y=Varied ? .8*Draw()-.4:0.;
            const double H=std::sqrt(1.-Y*Y);
            Strike(Sheet,{R*std::cos(Angle),0,R*std::sin(Angle)},
                {H*std::cos(A),Y,H*std::sin(A)},.0485+.155*Draw());
        }
        Stats Row;
        for (int J=0;J<256;++J)
        {
            const double L=.001+.08*Draw();
            const double A=Draw()*Tau;
            const Vec P{1.5*Draw()-.75,0,1.5*Draw()-.75};
            const Vec Edge{L*std::cos(A),0,L*std::sin(A)};
            const auto Change=Sheet.Shift(P+Edge)-Sheet.Shift(P);
            Row.Sample(Edge,Change);
            Total.Sample(Edge,Change);
        }
        std::cout<<I<<','<<Count<<','<<Varied<<','<<Sheet.Version()<<",256,"<<Row.Reversed<<','<<Row.Min<<','<<Row.Peak<<'\n';
    }
    std::cerr<<"2000 runs, 512000 segments, reversed "<<Total.Reversed<<", min ratio "<<Total.Min<<", peak slope "<<Total.Peak<<'\n';
    if (Before) return Total.Reversed ? 0:1;
    return Total.Reversed || Total.Min<=0. || Total.Peak>=1.5*.26/.43+1.e-8;
}
