// c++ -std=c++20 -O2 Tests/HoodWork.cpp -o HoodWork
#include "../Source/Posadka35/PosadkaPanels.h"
#include <iostream>
#include <stdexcept>

namespace
{
using namespace PosadkaPanels;
struct Stop final : Scene
{
    mutable int Calls=0;
    bool Trace(Vec,Vec,Plane&) const override {return false;}
    bool TraceHood(Vec A,Vec B,unsigned Key,Plane& P) const override
    {
        ++Calls;
        if (Key!=17 || !(A.X>0. && B.X<0.)) return false;
        P={{0,A.Y,A.Z},{1,0,0}};
        return true;
    }
};
void Check(bool Ok) {if (!Ok) throw std::runtime_error("invalid work at hood edge");}
}

int main()
{
    constexpr double Dt=1./120.;
    const HoodStop Wall={{{},{1,0,0}},17};
    Stop World;
    Pose R;
    HoodSlide Contact;
    auto Sample=[&](double Depth)
    {
        Contact.Follow(World,Dt,R,[&](auto Visit)
        {
            Visit(Vec{},Vec{-Depth,0,0});
            return true;
        });
    };
    // Positive chassis closing speed but the measured point is moving away.
    Panel Leaf;
    Leaf.Rate=4.;
    Contact.Start(Wall,Leaf.HitRaised({0,0,1},{0,1,0},2.));
    Sample(.05);
    Check(!Contact.Active() && !Leaf.Moving && !World.Calls);
    Contact.Start(Wall,3.);
    for (int I=0;I<30;++I) Sample(.05);
    // 7 kg, 3 m/s, 2100 N. Multiple traces cannot spend more than 31.5 J.
    const double Travel=Contact.Shift({}).X;
    Check(Travel>.0148 && Travel<=.015000001 && !Contact.Active());
    Check(Contact.Shift({0,0,.7}).Squared()==0.);
    Check(Contact.Shift({0,.01,0}).X==Travel);
    Contact.Start(Wall,13.);
    const auto Count=Contact.Version();
    for (int I=0;I<30;++I) Sample(-.003);
    Check(!Contact.Active() && Contact.Version()==Count);
    Sample(.05);
    Check(Contact.Shift({}).X==Travel);
    for (int I=0;I<10;++I)
    {
        Contact.Start(Wall,40.);
        Sample(.23);
    }
    Check(std::abs(Contact.Shift({}).X-.205)<1.e-6);
    // A pre-existing overlap only buys travel on the very first tick.
    auto Entered=Wall;
    Entered.InitialDepth=.04;
    Contact={};
    Contact.Start(Entered,13.);
    Sample(.2);
    const double First=Contact.Shift({}).X;
    Check(First>.148 && First<.150);
    Sample(.2);
    const double Additional=Contact.Shift({}).X-First;
    Check(Additional>0. && Additional<=Dt*std::sqrt(13.*13.-2.*First*2100./7.)+1.e-9);
    Contact={};
    Contact.Start(Entered,3.);
    Sample(.2);
    Check(std::abs(Contact.Shift({}).X-.015)<1.e-9);
    Contact={};
    Contact.Start(Entered,13.);
    Sample(-.001);
    Check(!Contact.Version());
    Sample(.2);
    Check(std::abs(Contact.Shift({}).X-Dt*13.)<1.e-9);
    // A single sample gets only the rounding allowance. A nearby sample
    // can account for a crossing edge, a remote one must have no effect.
    for (double Z:{0.,.025,.055})
    {
        Contact={};
        Contact.Start(Wall,13.);
        Contact.Follow(World,Dt,R,[&](auto Visit)
        {
            Visit(Vec{},Vec{-.04,0,0});
            if (Z>0.) Visit(Vec{0,0,Z},Vec{-.035,0,Z});
            return true;
        });
        Check(std::abs(Contact.Shift({}).X-(Z==.025 ? .043:.0415))<1.e-9);
    }
    std::cout<<"Separating hinge, first-step overlap, work limit, locality, idle contact and crease cap OK\n";
}
