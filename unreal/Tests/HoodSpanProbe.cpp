// c++ -std=c++20 -O2 Tests/HoodSpanProbe.cpp -o HoodSpanProbe
// An untrusted sweep hit must never impart an impulse by itself. Metres.
#include "../Source/Posadka35/PosadkaHoodFace.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
using PosadkaSoft::Vec;
using namespace PosadkaPanels;
enum Case { Centre, Left, Right, NoPost, Phantom, Lateral, Vertical, Recessed, WrongFace,
            WrongSpan, Invalid, ChangedDepth, Earlier, Count };
void Require(bool Valid)
{
    if (!Valid) throw std::runtime_error("unexpected strip or confirmation");
}

void Probe(Case Kind,int Side,double Slope,double Turn)
{
    // Horizontal tangent and ascending axis in a possibly tilted face.
    HoodFace Face{};
    const double Horizontal=std::sqrt(1.-Slope*Slope);
    const Vec N{Horizontal*std::cos(Turn),Slope,Horizontal*std::sin(Turn)};
    const Vec Across{std::sin(Turn),0.,-std::cos(Turn)};
    const Vec Up{-Slope*std::cos(Turn),Horizontal,-Slope*std::sin(Turn)};
    Face.At={-.53,.28,1.94};
    Face.Normal=N;
    const Vec Base=Face.At+Up*.69;
    const double Wanted=Side*(Kind==Earlier ? .345:.545);
    const Vec Target=Base+Across*Wanted;
    const double Top=Base.Y+(Kind==Vertical ? .0004:.23);
    const double CentreT=Wanted+(Kind==Lateral ? .0196:0.);
    const double Depth=Kind==Earlier ? .045:.025;
    const double Recess=Kind==Recessed ? .0245:.010;
    int Sweeps=0,Extra=0,Traces=0;
    Face.Locate=[&](Vec A,Vec B,Vec& Hint)
    {
        Require(++Sweeps==1 && Traces==28);
        Require(std::abs(A.Y-Base.Y)<1.e-10 && std::abs(B.Y-Base.Y)<1.e-10);
        Require(std::abs((A-Base).Dot(N))<1.e-10 && std::abs((B-Base).Dot(N))<1.e-10);
        Require((B-A).Dot(Across)>.99);
        if (Kind==NoPost) return false;
        Hint=Target+Across*(Kind==Left ? -.020:Kind==Right ? .020:0.)-N*Recess;
        if (Kind==WrongFace) Hint=Target-N*.06;
        if (Kind==WrongSpan) Hint=Target+Across*3.;
        if (Kind==Invalid) Hint.Z=std::numeric_limits<double>::quiet_NaN();
        return true;
    };
    Face.Covered=[&](Vec P,double D)
    {
        Require(++Traces<=32 && std::abs((P-Base).Dot(N))<1.e-10);
        if (Sweeps) Require(++Extra<=4);
        if (Kind==Phantom || P.Y>Top || std::abs((P-Base).Dot(Across)-CentreT)>.02) return false;
        const double Actual=Kind==ChangedDepth ? Depth+.0004:Recess;
        if (D+.001<Actual) return false;
        Face.Confirmed={{P-N*Actual,N},17,D-Actual};
        return true;
    };
    HoodFootprint Strip;
    const auto Add=[&](double T,double D){Strip.Consider(Face,Base+Across*T-N*D);};
    for (int I=0;I<24;++I) Add((I-11.5)*.03,.045);
    for (double T:{.385,.425,.465,.505,.545,.585,.625,.665}) Add(Side*T,.025);
    Vec Point;
    const bool Found=Strip.Find(Face,Point);
    Require(Found==(Kind==Earlier || Kind<=Right));
    Require(Sweeps==int(Kind!=Earlier));
    if (Found)
    {
        Require((Point-Target).Squared()<1.e-20);
        Require((Face.Confirmed.Surface.At-(Target-N*Recess)).Squared()<1.e-20);
        Require(std::abs(Face.Confirmed.InitialDepth+Recess-Depth)<1.e-10);
    }
}
}
int main()
{
    for (int I=0;I<Count;++I) for (int Side:{-1,1})
        for (double Slope:{-.28,0.,.27}) for (double Turn:{-.22,0.,.18})
            Probe(Case(I),Side,Slope,Turn);
    std::cout<<Count*18<<" tilted strip checks passed\n";
}
