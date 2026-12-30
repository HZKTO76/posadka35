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
    std::cout<<"Separating hinge, work limit, locality, idle contact and crease cap OK\n";
}
