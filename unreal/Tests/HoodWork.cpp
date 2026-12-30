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

// Thin post at X=0. The first point is 4 mm clear, the second lies
// behind the plane but outside the post. Only their segment may hit it.
struct Strip final : Scene
{
    enum Surface {Continuous,Missing,Reversed,Step,Recess};
    Surface Kind=Continuous;
    int Side=1;
    double Left=-.012;
    mutable int Calls=0;
    bool Trace(Vec,Vec,Plane&) const override {return false;}
    bool TraceHood(Vec A,Vec B,unsigned Key,Plane& P) const override
    {
        ++Calls;
        Check(Calls<=6 && Key==17 && A.X>0. && B.X<0. && A.Z==B.Z);
        const double Z=Side*A.Z;
        if (Z<Left || Z>Left+.04) return false;
        const bool Mid=Z<0.;
        if (Mid && Kind==Missing) return false;
        const double X=Mid ? (Kind==Step ? -.006:Kind==Recess ? -.002:0.):0.;
        P={{X,A.Y,A.Z},Mid && Kind==Reversed ? Vec{-1,0,0}:Vec{1,0,0}};
        return true;
    }
};

void CheckSpan(int Side)
{
    Strip World;
    World.Side=Side;
    const auto Test=[&](double Depth,bool Narrow=true,double RestY=0.,double LiveY=0.,
                        double Extra=0.,double Approach=13.)
    {
        World.Calls=0;
        HoodSlide Slide;
        Slide.Start({{{},{1,0,0}},17,0.,Narrow},Approach);
        Slide.Follow(World,1./120.,Pose{},[&](auto Visit)
        {
            Visit(Vec{.004,0,.003*Side},Vec{.004,0,.003*Side});
            Visit(Vec{-Depth,RestY,-.018*Side},Vec{-Depth,LiveY,-.018*Side});
            if (Extra>0.) Visit(Vec{-Extra,0,-.038*Side},Vec{-Extra,0,-.038*Side});
            return true;
        });
        const double D=Slide.Shift({}).X;
        Check(Slide.Version()==unsigned(D>0.));
        return D;
    };
    Check(Test(.021,false)==0. && World.Calls==2);
    const double Original=Test(.021);
    Check(std::abs(Original-.021)<1.e-9 && World.Calls==3);
    // Both candidate edges exceed the 22 mm interpolation cap. The
    // shallower, more distant neighbour must not steal the deeper edge.
    Check(Test(.021,true,0.,0.,.019)==Original && World.Calls==4);
    Check(std::abs(Test(.021,true,0.,0.,0.,3.)-.015)<1.e-9);
    Check(Test(-.002)==0. && Test(.005)==0.);
    Check(Test(.021,true,.08)==0. && Test(.021,true,0.,.08)==0.);
    World.Left=.008;
    Check(Test(.021)==0.); // both samples miss
    World.Left=-.012;
    for (auto Kind:{Strip::Missing,Strip::Reversed,Strip::Step,Strip::Recess})
    {
        World.Kind=Kind;
        Check(Test(Kind==Strip::Recess ? .009:.021)==0. && World.Calls==3);
    }

    // The 17 mm gap lies outside the normal 12 mm search margin.
    // A nearby sample only keeps a narrow contact alive, never loads it.
    World.Kind=Strip::Continuous;
    for (bool Narrow:{false,true}) for (bool Close:{false,true})
    {
        HoodSlide Slide;
        Slide.Start({{{},{1,0,0}},17,0.,Narrow},13.);
        for (int I=0;I<24;++I)
        {
            World.Calls=0;
            Slide.Follow(World,1./120.,Pose{},[&](auto Visit)
            {
                const Vec A{.017,0,.003*Side},B{Close ? .004:.014,0,-.018*Side};
                Visit(A,A);
                Visit(B,B);
                return true;
            });
            if (!I) Check(Slide.Active()==(Narrow && Close) && World.Calls==(Close ? (Narrow ? 2:1):0));
        }
        Check(!Slide.Active() && !Slide.Version());
    }

    // Occupy all six bins. An extra midpoint ray is legal only while
    // there is still a free slot. The sixth ordinary ray may not spawn a seventh.
    World.Left=-.079;
    for (int Earlier:{3,4})
    {
        World.Calls=0;
        HoodSlide Slide;
        Slide.Start({{{},{1,0,0}},17,0.,true},13.);
        Slide.Follow(World,1./120.,Pose{},[&](auto Visit)
        {
            const auto Add=[&](double X,double Z){Visit(Vec{X,0,Z*Side},Vec{X,0,Z*Side});};
            for (int I=0;I<Earlier;++I) Add(-.009,.05-.02*I);
            Add(-.016,-.03);
            Add(.004,-.05);
            return true;
        });
        Check(World.Calls==6 && Slide.Version()==unsigned(Earlier==3));
    }
}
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
    for (int Side:{-1,1}) CheckSpan(Side);
    std::cout<<"Narrow post support, edge gaps and six-ray limit OK\n";
    std::cout<<"Separating hinge, first-step overlap, work limit, locality, idle contact and crease cap OK\n";
}
