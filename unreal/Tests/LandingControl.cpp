// Границы управления №89. Двойная точность автономного прогона и float от UE.
#include "PosadkaLandingRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaLanding;
Take At(Phase P)
{
    Take V;
    V.Signal=2;
    V.Cut(P);
    return V;
}

void Edges()
{
    for (const double Dt:{0.,-.1,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        for (const auto P:Order::Steps)
        {
            auto V=At(P);
            V.Advance(Dt,1,true,true);
            assert(V.Now==P && V.Clock==0. && !V.T);
        }
    for (int D:{-1,1}) for (int Dir:{-1,1}) for (bool Far:{false,true}) for (bool Fast:{false,true})
    {
        auto V=At(Phase::Trail);
        V.Speed=Dir*(.25+.000001*Fast);
        V.Metres=Cargo+D*(Margin+.000001*Far);
        const bool Good=!Far && !Fast;
        assert(V.AtCargo()==Good);
        V.Advance(1./30.,0,true);
        assert((V.Now==Phase::Found)==Good);
        assert((V.Hint>0.)==!Good);
    }
    auto V=At(Phase::Choice);
    V.Advance(.05,3,false);
    assert(V.Now==Phase::Choice && !V.Pick);
    V.Witness=true;
    V.Advance(.05,3,true);
    assert(V.Now==Phase::Choice);
    V.Advance(.05,3,false);
    assert(V.Now==Phase::Aim && V.Pick==3 && V.Radio());
    for (double Repeat:{0.,3.,99.,600.}) for (double Limit:{Open,Close}) for (double E:{-.0001,0.,.0001})
    {
        auto W=V;
        W.T=Repeat+Limit+E;
        const bool Good=Limit+E>=Open && Limit+E<Close;
        assert(W.Window()==Good);
        W.Advance(.01,0,true);
        assert((W.Now==Phase::Pull)==Good);
        assert((W.Hint>0.)==!Good);
    }
    V.Advance(90.,0,false);
    assert(V.Now==Phase::Aim && V.T==.1);
    V.Advance(.01,0,false,true);
    assert(V.Now==Phase::Choice && !V.Pick);
    V=At(Phase::Entry);
    V.Advance(90.,0,true);
    assert(V.T==3. && V.Part()==1);
}

template<class Time>
void Route(int Hz)
{
    const double Dt=Time(1./Hz);
    auto V=At(Phase::Trail);
    for (int I=0;I<8*Hz;++I) V.Advance(Dt,1,false);
    assert(V.Metres==Reach && V.Speed==0.);
    for (int I=0;I<8*Hz;++I) V.Advance(Dt,2,false);
    assert(V.Metres==0. && V.Speed==0.);
    for (int I=0;I<Hz*9/2;++I) V.Advance(Dt,1,false);
    assert(!V.AtCargo());
    V.Advance(Dt,0,true);
    assert(V.Now==Phase::Trail && V.Hint>0.);
    for (int I=1;I<Hz*3/2;++I) V.Advance(Dt,0,false);
    assert(V.AtCargo() && V.Hint==0.);
    const auto X=V.Metres,S=V.Speed;
    assert(std::abs(X-7.42498876)<.000002 && S<.00008);
    V.Advance(Dt,0,true);
    assert(V.Now==Phase::Found && V.AtStop==X);
    for (int I=0;I<12*Hz;++I) V.Advance(Dt,0,false);
    assert(V.Now==Phase::Signal && V.Metres==Cargo);
    V.Advance(Dt,0,true,true);
    assert(V.WantsFriend());
    V.Advance(Dt,0,false,true);
    assert(!V.WantsFriend() && V.Now==Phase::Distress);
    for (int I=0;I<9*Hz;++I) V.Advance(Dt,0,false);
    V.Advance(Dt,1,false);
    assert(V.Now==Phase::Aim);
    V.Advance(Dt,0,true);
    assert(V.Hint>0.);
    int First=-1,Last=-1,Count=0;
    for (int I=1;I<3*Hz;++I)
    {
        if (V.Window())
        {
            if (First<0) First=I;
            Last=I;
            ++Count;
        }
        V.Advance(Dt,0,false);
    }
    assert(First==std::ceil(Open*Hz) && Last+1==std::ceil(Close*Hz));
    assert(Count==Last-First+1 && !V.Hint);
    for (int I=0;I<Hz*3/2;++I) V.Advance(Dt,0,false);
    V.Advance(Dt,0,true);
    assert(V.Now==Phase::Pull && V.Pick==1);
    for (int I=0;I<15*Hz;++I) V.Advance(Dt,0,false);
    assert(V.Ready());
    std::printf("%d,%zu,%.8f,%.8f,%d,%d,%d\n",Hz,sizeof(Time)*8,X,S,First,Last,Count);
}
}

int main()
{
    Edges();
    std::puts("hz,dt_bits,stop_m,speed_mps,first_frame,last_frame,window_frames");
    for (int Hz:{30,60,120})
    {
        Route<float>(Hz);
        Route<double>(Hz);
    }
}
