// Из unreal — g++ -std=c++20 -O3 Tests/Belt.cpp -o Saved/Belt
#include "../Source/Posadka35/PosadkaTyreDamage.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace PosadkaTyres;
    Damage T;
    T.SetRim(0,2);
    assert(T.Strike(1,Failure::Sidewall,10.,300.,.09,1.));
    T.Air[1]=0.;
    auto& Belt=T.Belt[1];
    auto& Seat=T.Bead[1];
    auto& Cord=T.Carcass[1];
    const double R=T.RollingRadius(1,.285);
    double Spin=0.;
    const auto Steps=[&](int N,double Load,double Sweep,double SlipJ=0.)
    {
        for (int I=0;I<N;++I)
        {
            const double Old=Belt.Wear;
            Belt.Roll(Cord,Seat,T.Air[1],Load,.175,R,Spin,Sweep,SlipJ,0.);
            Spin=std::remainder(Spin+Sweep,TreadBelt::Tau);
            assert(Old<=Belt.Wear && Belt.Wear<=1.);
        }
    };
    Steps(6000,3200.,.5);
    assert(Belt.Wear==0.);
    Seat.Shift=1.;Seat.Arc=1.;
    Steps(6000,3200.,.5);
    assert(Belt.Wear==0.);
    Seat.Arc=BeadSeat::Pi;
    T.Air[1]=.30;
    Steps(6000,3200.,.5);
    T.Air[1]=0.;
    Steps(6000,0.,.5,5.);
    Steps(6000,3200.,0.);
    assert(Belt.Wear==0.);
    const auto Previous=Cord;
    Cord={};
    Steps(6000,3200.,.5);
    assert(Belt.Wear==0.);
    Cord=Previous;
    Steps(6000,3200.,0.,100.);
    assert(!T.Bare(1) && Belt.Wear>0. && Belt.Wear<=4./TreadBelt::Count+1.e-6);
    std::cout<<"locked,"<<Belt.Wear<<'\n';
    Steps(800,3200.,.5);
    const double Mid=Belt.Wear;
    Steps(7200,3200.,0.);
    assert(!T.Bare(1) && Mid==Belt.Wear);
    Steps(3000,3200.,-.5);
    assert(T.Bare(1) && T.Grip(1)<.1155 && T.Grip(1,1.)<T.Grip(1) &&
           !T.Bare(0) && T.Grip(0)==1. && std::abs(T.RollingRadius(1,.285)-.191)<1.e-9);
    for (float V:Belt.Damage) assert(V==1.);
    const auto Held=T.Loss(9.,.7,.7,1.,1.);
    assert(Held.Drag>0. && Held.Drag==-T.Loss(-9.,.7,.7,1.,1.).Drag);
    // Одинаковый уступ, скорость и фаза. Голый обод воспринимает больший удар.
    RimDamage A,B;
    const auto H=A.Edge(.05,12.,0.,R,19.1,0,1.,1.,0.,Seat,300.,540.);
    const auto U=B.Edge(.05,12.,0.,.191,19.1,0,1.,1.,0.,Seat,300.,540.,1.,true);
    assert(U.Impulse>H.Impulse && U.Work>H.Work && U.Work<=U.Impulse*(12.-.5*U.Impulse/540.));
    std::cout<<"partial,"<<Mid<<"\nimpact_ns,"<<H.Impulse<<','<<U.Impulse<<"\nfold_j,"<<H.Work<<','<<U.Work<<'\n';
    T.Restore();
    assert(!T.Damaged() && !T.Bare(1) && T.Air[1]==1. && Belt.Wear==0. && std::abs(T.Flange(1)-19.1)<1.e-9);
}
