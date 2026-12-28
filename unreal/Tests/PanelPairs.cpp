// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic Tests/PanelPairs.cpp -o PanelPairs
// ./PanelPairs
// Встречный удар и трение на паре свободных деталей. Независимый SAT
// для произвольного наклона и крена обеих коробок, включая оси рёбер.
#include "../Source/Posadka35/PosadkaPanelContact.h"
#include <cstdint>
#include <iostream>
#include <stdexcept>

namespace
{
using namespace PosadkaContact;
constexpr double Step=1./480.;
double Norm(Vec V) { return std::sqrt(V.Squared()); }
Vec Unit(Vec V) { return V*(1./Norm(V)); }

void Check(bool Pass,const char* What)
{
    if (!Pass) throw std::runtime_error(What);
}

std::uint32_t Seed=353514;
double Uniform()
{
    Seed=1664525u*Seed+1013904223u;
    return Seed*(1./4294967296.);
}
Vec Triple() { return {2.*Uniform()-1.,2.*Uniform()-1.,2.*Uniform()-1.}; }

struct Box
{
    Vec Axis[3]={{1,0,0},{0,1,0},{0,0,1}};
    double Half[3]={.5,.5,.5};
    Hull Body;
    explicit Box(Vec Centre,bool Random=false)
    {
        if (Random)
        {
            Axis[0]=Unit(Triple());
            Axis[1]=Unit(Cross(Axis[0],Triple()));
            Axis[2]=Cross(Axis[0],Axis[1]);
            for (double& H:Half) H=.035+Uniform()*.66;
        }
        Body.Position=Centre;
        Body.InverseMass=.5;
        Body.InverseInertia=3.;
        for (int I=0;I<8;++I)
        {
            Vec V;
            for (int J=0;J<3;++J) V=V+Axis[J]*(I&(1<<J) ? Half[J]:-Half[J]);
            Body.Add(V);
        }
    }
    double Radius(Vec D) const
    {
        double R=0.;
        for (int I=0;I<3;++I) R+=Half[I]*std::abs(D.Dot(Axis[I]));
        return R;
    }
};

// Положительный зазор хотя бы на одной из 15 осей разделяет коробки.
double Gap(const Box& A,const Box& B)
{
    double Max=-1.e9;
    const auto Test=[&](Vec D)
    {
        if (D.Squared()<1.e-18) return;
        D=Unit(D);
        const double Distance=std::abs(D.Dot(A.Body.Position-B.Body.Position));
        Max=std::max(Max,Distance-A.Radius(D)-B.Radius(D));
    };
    for (auto U:A.Axis)
    {
        Test(U);
        for (auto V:B.Axis) Test(Cross(U,V));
    }
    for (auto V:B.Axis) Test(V);
    return Max;
}

double Energy(const Hull& H)
{
    return .5*(H.Velocity.Squared()/H.InverseMass+H.Omega.Squared()/H.InverseInertia);
}

void Impulse(Hull& A,Hull& B,const Touch& T)
{
    // Для баланса момента на такте удара используем плечи до
    // геометрической коррекции, которая не входит в импульс.
    const auto RA=A.Position-T.At,RB=B.Position-T.At;
    const auto Momentum=[](const Hull& H){return H.Velocity*(1./H.InverseMass);};
    const auto Moment=[&](const Hull& H,Vec R){return Cross(R,Momentum(H))+H.Omega*(1./H.InverseInertia);};
    const Vec Total=Momentum(A)+Momentum(B),Angular=Moment(A,RA)+Moment(B,RB);
    const Vec Centre=A.Position*(1./A.InverseMass)+B.Position*(1./B.InverseMass);
    const double Initial=Energy(A)+Energy(B);
    Resolve(A,B,T,Step);
    Check(Norm(Momentum(A)+Momentum(B)-Total)<1.e-9,"linear momentum");
    Check(Norm(Moment(A,RA)+Moment(B,RB)-Angular)<1.e-9,"angular momentum");
    Check(Norm(A.Position*(1./A.InverseMass)+B.Position*(1./B.InverseMass)-Centre)<1.e-9,"centre of mass");
    Check(Energy(A)+Energy(B)<=Initial+1.e-9,"kinetic energy gain");
}

void Analytic()
{
    Touch T;
    const Hull Cube=Box({}).Body;
    Check(!Contact({},Cube,T) && !Contact(Cube,{},T),"empty hull");
    Check(Contact(Cube,Cube,T) && T.Depth>1.,"coincident cubes");
    Check(!Contact(Cube,Box({1.+2.*Skin,0,0}).Body,T),"separate faces");
    Check(!Contact(Cube,Box({1.+.8*Skin,1.+.8*Skin,0}).Body,T),"diagonal clearance");
    Check(Contact(Cube,Box({1.+.5*Skin,1.+.5*Skin,0}).Body,T),"rounded edge");
    for (bool Moving:{false,true})
    {
        const Vec At=Moving ? Vec{1140.,-2.,-731.}:Vec{};
        const Vec V=Moving ? Vec{7.,-3.,1.}:Vec{};
        auto A=Box(At-Vec{.49,0,0}).Body,B=Box(At+Vec{.49,0,0}).Body;
        A.Velocity=V+Vec{5.,0,0};
        B.Velocity=V-Vec{5.,0,0};
        Check(Contact(A,B,T) && Norm(T.Normal-Vec{1,0,0})<1.e-5 &&
              Norm(T.At-At)<1.e-5 && std::abs(T.Depth-.02-Skin)<1.e-5,"centred face contact");
        Impulse(A,B,T);
        Check(Norm(A.Velocity-V+Vec{.8,0,0})<1.e-4 && Norm(B.Velocity-V-Vec{.8,0,0})<1.e-4 &&
              Norm(A.Omega)+Norm(B.Omega)<1.e-4,"symmetric impact generated spin");
    }

    for (double Slip:{.1,40.})
    {
        auto A=Box({-.49,0,0}).Body,B=Box({.49,0,0}).Body;
        A.Velocity={5.,Slip,0};
        B.Velocity={-5.,0,0};
        Impulse(A,B,{{1,0,0},{},.02});
        const double Left=A.Speed({.49,0,0}).Y-B.Speed({-.49,0,0}).Y;
        Check(Left>=-1.e-9 && Left<Slip && A.Omega.Z<0. && B.Omega.Z<0.,"sliding friction");
        if (Slip<1.) Check(std::abs(Left)<1.e-9,"sticking contact");
        else Check(std::abs(B.Velocity.Y-.48*5.8)<1.e-9,"Coulomb limit");
    }

    auto A=Box({-.49,0,0}).Body,B=Box({.49,0,0}).Body;
    A.Velocity={-3.,1.,0};
    Impulse(A,B,{{1,0,0},{},.02});
    Check(Norm(B.Velocity)+Norm(A.Omega)+Norm(B.Omega)<1.e-10,"impulse on separation");
    A.Velocity={4.,0,0};
    Impulse(A,B,{{1,0,0},{0,.3,0},.02});
    Check(A.Omega.Z>0. && B.Omega.Z<0.,"off-centre impact");
    A=Cube;
    A.Velocity={0,-5.,0};
    B=Box({0,-.98,0}).Body;
    B.InverseMass=B.InverseInertia=0.;
    Resolve(A,B,{{0,-1,0},{0,-.49,0},.02},Step);
    Check(std::abs(A.Velocity.Y-.8)<1.e-9 && B.Position.Y==-.98 && B.Velocity.Squared()==0.,"fixed support");
}

void Scatter()
{
    int Hits=0,Misses=0,Border=0;
    for (int I=0;I<1000000;++I)
    {
        Box A({},true),B(Triple()*1.3,true);
        const double D=Gap(A,B);
        // Толщина контактной оболочки и допуск уточнения портала (10 мкм).
        if (std::abs(D)<=Skin+1.e-5) { ++Border; continue; }
        Touch T,Reverse;
        const bool Hit=Contact(A.Body,B.Body,T);
        if (Hit!=(D<0.) || Contact(B.Body,A.Body,Reverse)!=Hit)
        {
            std::cerr<<"OBB sample "<<I<<" gap_m "<<D<<'\n';
            throw std::runtime_error("SAT mismatch");
        }
        if (!Hit) { ++Misses; continue; }
        ++Hits;
        Check(T.Depth>0. && std::abs(Norm(T.Normal)-1.)<1.e-9 &&
              T.Normal.Dot(B.Body.Position)>0. && std::isfinite(T.At.Squared()),"contact orientation");
        B.Body.InverseMass=.15;
        B.Body.InverseInertia=.7;
        A.Body.Velocity={4.,-3.,1.};
        A.Body.Omega={.3,1.,2.};
        B.Body.Velocity={-2.,.4,0};
        B.Body.Omega={-1.,.1,-3.};
        Impulse(A.Body,B.Body,T);
    }
    Check(Hits>200000 && Misses>700000,"insufficient SAT coverage");
    std::cout<<"OBB hits "<<Hits<<" separated "<<Misses<<" excluded "<<Border<<" mismatches 0\n";
}
}
int main()
try
{
    Analytic();
    Scatter();
    return 0;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
