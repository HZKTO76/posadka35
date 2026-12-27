// g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic unreal/Tests/Spray.cpp -o spray
#include "../Source/Posadka35/PosadkaSpray.h"
#include <cassert>
#include <chrono>
#include <iostream>

using namespace PosadkaSpray;

namespace
{
using Wheels=std::array<Wheel,4>;
constexpr Vec X{1,0,0}, Y{0,1,0};

Wheels At(Vec Position, Vec Direction=X, int Contact=15, int Dirt=0, Vec Slope={})
{
    Wheels W{};
    for (int I=0; I<4; ++I)
    {
        Vec Ground=Position+Vec{I<2 ? 127.5 : -115.5,I%2 ? 70. : -70.,0};
        Ground.Z+=Slope.Dot2(Ground);
        W[I]={Ground,Direction,(Contact&(1<<I))!=0,(Dirt&(1<<I))!=0};
    }
    return W;
}

void Close(Vec A,Vec B,double Eps=1.e-6)
{
    const Vec D=A-B;
    assert(std::abs(D.X)+std::abs(D.Y)+std::abs(D.Z)<Eps);
}

void Equal(const Plume& A,const Plume& B)
{
    assert(A.Particles().size()==B.Particles().size());
    for (std::size_t I=0; I<A.Particles().size(); ++I)
    {
        const auto& L=A.Particles()[I];
        const auto& R=B.Particles()[I];
        Close(L.Center,R.Center);
        Close(L.Velocity,R.Velocity);
        assert(std::abs(L.Radius-R.Radius)<1.e-7 && std::abs(L.Alpha-R.Alpha)<1.e-7);
        assert(L.Source==R.Source && L.Soil==R.Soil && L.Mist==R.Mist);
    }
}

Plume Run(int Fps,Vec V,double Wet=1.,int Contact=15,int Soil=0,Vec Slope={},double Budget=1.)
{
    Plume P;
    for (int K=0; K<=Fps*2; ++K)
    {
        const auto W=At(V*(double(K)/Fps),X,Contact,Soil,Slope);
        P.Tick(1./Fps,Wet,W,Budget);
        assert(P.Particles().size()<=Plume::Limit);
    }
    return P;
}

void CheckWake(const Plume& P,Vec V)
{
    std::array<int,4> Sources{};
    int Mist=0, Out=0, Far=0, Falling=0;
    const auto Current=At(V*2);
    for (const Particle& D : P.Particles())
    {
        assert(D.Center.Finite() && D.Velocity.Finite() && D.Center.Z>0. && D.Center.Z<110.);
        assert(D.Alpha>0. && D.Alpha<=1. && D.Radius>0. && D.Radius<15.);
        assert(!D.Soil && (D.Mist ? D.Radius>2.7 : D.Radius<.7));
        assert(D.Source>=0 && D.Source<4);
        ++Sources[D.Source];
        const Vec Offset=D.Center-Current[D.Source].Ground;
        if (Offset.Y*(D.Source%2 ? 1 : -1)>0) ++Out;
        if (Offset.Dot2(V)<-100.*std::sqrt(V.Dot2(V))) ++Far;
        if (D.Velocity.Z<0) ++Falling;
        if (D.Mist) ++Mist;
    }
    const int N=int(P.Particles().size());
    for (int Count : Sources) assert(Count>N/7);
    assert(Mist>N*.35 && Mist<N*.8 && Far>N*.50 && Falling>N*.1);
    if (V.Y==0) assert(Out>N*.75);
}

void Braking()
{
    // Положение колеса застыло, но каждая порция воды должна продолжать лететь.
    // Сверяем баллистику отдельной капли и облака по их скорости на двух кадрах.
    auto P=Run(120,X*2400.);
    const auto Old=P;
    P.Tick(0.,0.,At({}));
    Equal(P,Old);
    constexpr double Dt=1./120.;
    const auto Stop=At(X*4800.);
    P.Tick(Dt,1.,Stop);
    assert(P.Particles().size()<=Old.Particles().size());
    bool Mist=false, Drop=false;
    for (int K=1;K<=15;++K)
    {
        const auto& A=Old.Particles()[Old.Particles().size()-K];
        const auto& B=P.Particles()[P.Particles().size()-K];
        const double Decay=B.Velocity.X/A.Velocity.X, Drag=-std::log(Decay)/Dt;
        const double Travel=(1.-Decay)/Drag;
        assert(A.Mist==B.Mist && A.Source==B.Source && Decay<1.);
        assert(A.Mist ? Drag>=5. && Drag<=9. : Drag>=.78 && Drag<=2.6);
        Close(B.Center,A.Center+A.Velocity*Travel-Vec{0,0,981.*(Dt-Travel)/Drag});
        Close(B.Velocity,A.Velocity*Decay-Vec{0,0,981.*Travel});
        if (B.Mist) { Mist=true; assert(B.Radius>A.Radius); }
        else { Drop=true; assert(B.Radius==A.Radius); }
    }
    assert(Mist && Drop);
    for (int K=0;K<70;++K) P.Tick(Dt,1.,Stop);
    assert(P.Particles().empty());
}

void LostContact()
{
    auto P=Run(60,X*1800.);
    for (int K=1;K<=35;++K) P.Tick(1./60.,1.,At(X*(3600.+30*K),X,13));
    assert(!P.Particles().empty());
    for (const auto& D : P.Particles()) assert(D.Source!=1);
    for (int K=1;K<=35;++K) P.Tick(1./60.,1.,At(X*(4650.+30*K),X,0));
    assert(P.Particles().empty());
    P.Tick(1./60.,1.,At(X*5700.));
    assert(P.Particles().empty());
    P.Tick(1./60.,1.,At(X*5730.));
    assert(!P.Particles().empty());
    P.Tick(1./60.,1.,At(Y*20000.));
    assert(P.Particles().empty());
    P.Tick(1./60.,1.,At(Y*20030.,Y));
    assert(!P.Particles().empty());
    for (const auto& D : P.Particles()) assert(D.Center.Y>19000);
    P.Tick(.6,1.,At(Y*20050.));
    assert(P.Particles().empty());
    P.Tick(1./60.,1.,At(Y*20080.,Y));
    assert(!P.Particles().empty());
    P.Reset();
    assert(P.Particles().empty());
    P.Tick(1./60.,1.,At(X*40000.));
    assert(P.Particles().empty());
}

void Ground()
{
    const Vec Slope{.15,-.08,0};
    const auto P=Run(60,X*2600.,1.,15,5,Slope);
    int Mud=0, Water=0;
    for (const auto& D : P.Particles())
    {
        assert(D.Center.Z>Slope.Dot2(D.Center));
        assert(D.Soil==(D.Source%2==0));
        if (D.Soil) ++Mud; else ++Water;
    }
    assert(Mud>100 && Water>100);
    auto Drying=Run(60,X*2600.);
    for (int K=1;K<=35;++K) Drying.Tick(1./60.,0.,At(X*(5200.+45*K)));
    assert(Drying.Particles().empty());
}

void Stress()
{
    Plume P;
    std::size_t Peak=0;
    constexpr int Frames=3600;
    const auto Start=std::chrono::steady_clock::now();
    for (int I=0;I<Frames;++I)
    {
        const double T=double(I)/120.;
        const auto W=At({245000.+5000.*T,-154000.+2000.*T,1000.},X,15,(I/250)%2 ? 15 : 0);
        P.Tick(1./120.,1.,W);
        Peak=std::max(Peak,P.Particles().size());
        assert(Peak<=Plume::Limit);
    }
    assert(Peak>650);
    const auto Ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-Start).count();
    std::cout<<"Peak "<<Peak<<"/"<<Plume::Limit<<", "<<Ms/Frames<<" ms/tick (120 Hz)\n";
}
}

int main()
{
    assert(Run(60,{}).Particles().empty());
    assert(Run(60,X*225.).Particles().empty());
    assert(Run(60,X*2500.,.39).Particles().empty());
    const Vec V=X*2350.;
    const auto Base=Run(120,V);
    for (int Fps : {15,24,25,30,50,60,90,144,240}) Equal(Base,Run(Fps,V));
    const auto Traffic=Run(60,V,1.,15,0,{},.3);
    Equal(Traffic,Run(25,V,1.,15,0,{},.3));
    assert(Traffic.Particles().size()>Base.Particles().size()*.25);
    assert(Traffic.Particles().size()<Base.Particles().size()*.35);
    assert(Run(60,V,1.,15,0,{},0.).Particles().empty());
    const auto Light=Run(60,V,.65), Slow=Run(60,X*550.);
    assert(Slow.Particles().size()>10 && Slow.Particles().size()<Light.Particles().size());
    assert(Light.Particles().size()<Base.Particles().size()*.65);
    CheckWake(Base,V);
    CheckWake(Run(60,V*(-1.)),V*(-1.));
    const Vec Slide={-400.,1800.,0.};
    CheckWake(Run(60,Slide),Slide);
    Braking();
    LostContact();
    Ground();
    std::cout<<"Particles at 84.6 km/h: wet="<<Base.Particles().size()<<" damp="<<Light.Particles().size()
             <<" traffic="<<Traffic.Particles().size()<<", at 19.8 km/h wet="<<Slow.Particles().size()
             <<". Same at 15-240 FPS.\n";
    Stress();
}
