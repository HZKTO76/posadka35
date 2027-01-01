#include "../Source/Posadka35/PosadkaLocomotion.h"
#include <cassert>
#include <cstdio>
using namespace PosadkaLocomotion;
int main()
{
    for(int Hz:{30,60,120})
    {
        State S;
        Root R{300000.,-100000.,0,179.};
        const float Dt=1.f/Hz;
        const auto Tick=[&](float V,float W=0.f,bool Jump=false,float Up=0.f)
        {
            R.X+=V*Dt;
            R.Yaw=std::remainder(R.Yaw+W*Dt,360.);
            S.Advance(R,Dt,Jump,Up);
            assert(S.Move>=0 && S.Move<=1 && S.Run>=0 && S.Run<=1 && S.Phase>=0 && S.Phase<1);
        };
        Tick(0);
        assert(S.Cut);
        for(int I=0;I<Hz;++I) Tick(0);
        Tick(50,120);
        assert(!S.Cut && S.Current==Mode::Start && S.YawStep>0);
        for(int I=0;I<Hz;++I) Tick(50);
        assert(S.Current==Mode::Walk);
        for(float V:{50,100,150,200,310,450,550})
        {
            for(int I=0;I<2*Hz;++I) Tick(V);
            float Path=0;
            for(int I=0;I<Hz;++I)
            {
                const float Old=S.Phase;
                Tick(V);
                const float Turn=std::remainder(S.Phase-Old,1.f);
                Path+=Turn*S.Move*PosadkaGait::Library::StrideCm(S.Run);
            }
            assert(std::abs(Path-V)<.02f);
            std::printf("%d,%.0f,%.5f,%.5f,%.5f\n",Hz,V,S.Move,S.Run,Path);
        }
        assert(S.Current==Mode::Run);
        Tick(0);
        assert(S.Current==Mode::Brake);
        for(int I=0;I<Hz;++I) Tick(0);
        assert(S.Move==0 && S.Current==Mode::Rest);
        Tick(0,180);
        assert(S.Current==Mode::Pivot);
        for(int I=0;I<Hz;++I) Tick(150,0,true,-330);
        assert(S.Current==Mode::Flight && S.Air==1);
        Tick(150);
        assert(S.Current==Mode::Land && S.Landing>0);
        for(int I=0;I<Hz;++I) Tick(150);
        assert(S.Landing==0 && S.Current==Mode::Walk && S.Air==0);
        const float Phase=S.Phase;
        R.X+=16.5;
        S.Advance(R,.11f,false,0);
        assert(!S.Cut && std::abs(S.Speed-150)<.01f && S.Current==Mode::Walk);
        assert(std::remainder(S.Phase-Phase,1.f)>.1f);
        R.X+=900;
        Tick(0);
        assert(S.Cut && S.Move==0 && S.Distance==0 && S.StepWeight==1);
        // Смена направления под движущейся капсулой. Корпус ещё
        // смотрит вперёд, фаза продолжает идти без обратного скачка.
        S=State{};
        R={};
        Tick(0);
        for(int I=0;I<Hz;++I) Tick(200);
        for(int I=0;I<Hz/6;++I)
        {
            const float Old=S.Phase;
            Tick(-200,420);
            assert(std::remainder(S.Phase-Old,1.f)>0);
        }
        assert(S.StepWeight>.09f && S.StepWeight<.2f && S.Amplitude<.8f);
        const float Held=S.Phase;
        S.Advance(R,0,false,0);
        assert(!S.Cut && S.Phase==Held);
        for(int I=0;I<Hz*2;++I) Tick(0);
        assert(S.StepWeight==1 && S.Amplitude==1 && S.Current==Mode::Rest);
    }
}
