// c++ -std=c++20 -O2 -Wall -Wextra Tests/HoodOverlap.cpp -o HoodOverlap
#include "../Source/Posadka35/PosadkaPanels.h"
#include <iostream>
#include <string_view>
#include <stdexcept>
namespace
{
using namespace PosadkaPanels;
struct Fence final : Scene
{
    bool Trace(Vec,Vec,Plane&) const override { return false; }
    bool TraceHood(Vec A,Vec B,unsigned Key,Plane& P) const override
    {
        if (Key!=17 || !(A.X>0. && B.X<0.)) return false;
        P={{0,A.Y,A.Z},{1,0,0}};
        return true;
    }
};
// Synthetic samples, with an imposed 230 mm interference at each new strike.
void Strike(HoodSlide& Sheet,double Z)
{
    const Vec Rest={0,0,Z};
    const Vec At=Rest+Sheet.Shift(Rest);
    Pose R;
    R.Origin={-.23-At.X,0,0};
    Sheet.Start({{{0,0,Z},{1,0,0}},17},40.);
    Sheet.Follow(Fence{},1./120.,R,[&](auto Visit)
    {
        Visit(Rest,At);
        return true;
    });
}
void Check(bool Ok) {if (!Ok) throw std::runtime_error("overlapping hood displacements");}
}
int main(int argc,char** argv)
{
    const bool Before=argc==2 && std::string_view(argv[1])=="--baseline";
    if (argc!=1 && !Before) return 2;
    HoodSlide S;
    Strike(S,-.081);
    Check(std::abs(S.Shift({0,0,-.081}).X-.205)<1.e-9);
    Strike(S,.081);
    Check(S.Version()==2);
    const auto X=[&](double U){return U+S.Shift({U,0,0}).X;};
    double Worst=1.;
    int Reversed=0;
    for (int I=-700;I<700;++I)
    {
        const double Ratio=(X((I+1)*.001)-X(I*.001))*1000.;
        Worst=std::min(Worst,Ratio);
        Reversed+=Ratio<0.;
    }
    const double Edge=(X(.31)-X(.30))*1000.;
    std::cout<<"reversed,min_ratio,edge_mm\n"<<Reversed<<','<<Worst<<','<<Edge<<'\n';
    if (Before) return 0;
    Check(Reversed==0 && Worst>=1.-1.5*.25/.43-1.e-8 && Edge>0.);
    // The footprints overlap but their steepest rings cannot coincide.
    for (double Half:{.45,.475})
    {
        HoodSlide Pair;
        for (double Z:{-Half,Half}) Strike(Pair,Z);
        for (double Z:{-Half,Half}) Check(std::abs(Pair.Shift({0,0,Z}).X-.205)<1.e-9);
    }
    // The middle mark touches both outside lobes, which are disjoint.
    HoodSlide Three;
    for (double Z:{-.90,.90,0.}) Strike(Three,Z);
    Check(Three.Version()==3);
    for (double Z:{-.90,.90,0.}) Check(std::abs(Three.Shift({0,0,Z}).X-.205)<1.e-9);
    HoodSlide Far;
    for (double Z:{-.57,.57}) Strike(Far,Z);
    for (double Z:{-.57,.57}) Check(std::abs(Far.Shift({0,0,Z}).X-.205)<1.e-9);
}
