// №47. Торможение перед очередью и движение с двумя остановками на буксире.
#include "../Source/Posadka35/PosadkaConvoyTraffic.h"
#include <cassert>
#include <cstdio>

namespace C=PosadkaConvoy;
using C::Leg;
static PosadkaTraffic::Pose Parked(double At)
{
    const auto A=C::Place(At);
    return {A.X,A.Y,A.Yaw};
}

static double Queue(int Hz)
{
    C::Trip Van;
    Van.Resume(Leg::First);
    const double Dt=1./Hz;
    const auto Obstacle=Parked(110.);
    int Wait=0;
    double Stop=0.;
    for (int I=0;I<50*Hz;++I)
    {
        const bool Busy=Wait<2*Hz;
        const double Before=Van.At,Speed=Van.Speed;
        const double Free=Busy ? C::Free(Before,Obstacle):30.;
        Van.Tick(Dt);
        Van.Drive(Dt,Before<13. ? C::Road::Ready:C::Mark(Before-13.),Free);
        assert(Van.At>=Before && Van.At<=Before+Free+.001);
        assert(Van.Speed>=0. && Van.Speed-Speed<=2.2*Dt+1.e-8);
        assert(Speed-Van.Speed<=3.8*Dt+1.e-8);
        if (Busy)
        {
            assert(!PosadkaTraffic::Touch(Obstacle,C::Cab(Van.At,Van.Speed)));
            if (Van.Blocked && !Van.Speed)
            {
                if (!Wait) Stop=Van.At;
                ++Wait;
                assert(Van.At==Stop && Stop>104. && Stop<105.);
            }
        }
        if (Van.Phase==Leg::Change)
        {
            assert(!Busy && Van.Called && Van.At==C::Road::Swap && !Van.Speed);
            return Stop;
        }
    }
    assert(false);
    return 0.;
}

static void Tow(int Hz,double Offset)
{
    C::Trip Van;
    Van.Resume(Leg::Hook);
    double At=Van.At+Offset,Speed=0.;
    Van.Hitch(C::Mark(At));
    Van.Tick(4.);
    const double Dt=1./Hz;
    for (int I=0;I<50*Hz;++I)
    {
        // Задержка после зацепа, остановка на дороге и повторный разгон.
        const bool Hold=I<3*Hz || (I>=10*Hz && I<16*Hz);
        const double Left=C::End()-At;
        const double Request=Hold ? 0.:std::min({4.2,std::sqrt(2.9*Left),3.*Left});
        const double Next=Speed+std::clamp(Request-Speed,-3.2*Dt,1.65*Dt);
        At+=std::min(Left,.5*(Next+Speed)*Dt);
        Speed=Next;
        const double Before=Van.At,OldSpeed=Van.Speed;
        Van.Tick(Dt);
        Van.Drive(Dt,C::Mark(At),C::Free(Before,Parked(At)));
        assert(Van.At>=Before && Van.Speed-OldSpeed<=1.75*Dt+1.e-8);
        assert(OldSpeed-Van.Speed<=3.8*Dt+1.e-8);
        assert(At-Van.At>7.2 && At-Van.At<11. && !Van.Slack);
        if (I<3*Hz) assert(Van.At==C::Road::Failure && !Van.Speed);
        if (I>=15*Hz && I<16*Hz) assert(Van.Speed<.005);
        if (Van.Phase==Leg::Review)
        {
            assert(!Van.Speed && Van.At==C::End()-8.5 && Van.Playing==C::Cue::Finish);
            return;
        }
    }
    assert(false);
}

static void LastHitch(int Hz)
{
    C::Trip Van;
    Van.Resume(Leg::Hook);
    Van.At=C::End()-11.;
    Van.Hitch(C::Mark(Van.At+9.));
    Van.Tick(4.);
    for (int I=0;I<8*Hz && Van.Phase==Leg::Haul;++I)
    {
        const double At=C::End()-std::max(0.,2.-double(I)/Hz);
        Van.Tick(1./Hz);
        Van.Drive(1./Hz,C::Mark(At),C::Free(Van.At,Parked(At)));
    }
    assert(Van.Phase==Leg::Review && Van.At==C::End()-8.5);
}

int main()
{
    double Min=1.e8,Max=0.;
    for (int Hz:{20,30,60,90,120,144})
    {
        const double At=Queue(Hz);
        Min=std::min(Min,At);Max=std::max(Max,At);
        for (double Offset:{7.65,9.,10.35}) Tow(Hz,Offset);
        LastHitch(Hz);
    }
    assert(Max-Min<.001);
    std::printf("ConvoyMotion: 6 queue stops (spread %.6f m), 18 tow runs, 6 late hitches\n",Max-Min);
}
