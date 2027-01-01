// №93. Общак на Читырку. Загрузка мастерской до выбора и показ после моста.
#include "PosadkaSummitRun.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaChapters;
using PosadkaSummit::Take;
using P=PosadkaSummit::Phase;

void Choose(Take& V,int Pick,int Hz)
{
    const double Dt=1./Hz;
    assert(V.Arrive() && V.Now==P::Arrival && V.Pass && !V.Pick && !V.WaveEnding);
    assert(!V.MoneyForCar && !V.AtLegacy() && !V.AtWave() && !V.TriedBeat && !V.Rhythm);
    for (int I=0;I<9*Hz;++I) V.Advance(Dt,0,false,false);
    assert(V.Now==P::Select);
    if (V.SwitchBack()) V.Pass=false;
    // Передумать можно до подтверждения. Ранний Enter не фиксирует исход.
    assert(V.Decide(1,false,false) && !V.Decide(0,true,false));
    assert(V.Decide(0,false,true) && V.Now==P::Select && !V.Pick && !V.MoneyForCar);
    assert(V.Decide(Pick,false,false));
    for (int I=0;I<2*Hz/5;++I)
    {
        assert(!V.Decide(0,true,false) && !V.MoneyForCar && !V.WaveEnding && !V.AtLegacy());
        V.Advance(Dt,0,false,false);
    }
    assert(V.Decide(0,true,false) && V.Now==P::Answer);
}

int Run(Take V,int Pick,int Hz,Take* Replay)
{
    const auto End=Resolve(V.DealMade ? Vitya::Deal:Vitya::Shoot,V.Options()[Pick-1],V.Past);
    assert(End);
    // Попадание в ритм при первом проходе и пропуск при повторе.
    const bool Sync=Replay!=nullptr;
    const bool Car=End->MoneyForCar;
    const bool Fatal=End->Id==Ending::NoSurrender || End->Id==Ending::FailedSwim;
    assert(Car==(Fatal && V.Past.GarageDollars>=2'000'000));
    Choose(V,Pick,Hz);
    const int Wave=V.AtBridge() ? int(End->Id):0;
    const double Dt=1./Hz;
    int Seen=0;
    const auto Play=[&](P Phase,int Seconds)
    {
        for (int I=0;I<Seconds*Hz;++I)
        {
            assert(V.Now==Phase && V.Duration()==Seconds && std::abs(V.T-I*Dt)<1.e-7);
            assert(V.Pick==Pick && V.WaveEnding==Wave && V.MoneyForCar==Car && !V.Loop());
            assert(V.AtWave()==(Phase==P::Wave) && V.AtLegacy()==(Phase==P::Legacy));
            assert((V.Cue()==52)==V.AtLegacy());
            if (V.AtWave()) assert(V.Cue()==23+Wave && V.WaveTime()==V.T);
            if (V.AtLegacy())
            {
                assert(Car && V.CanLegacy() && V.Pass && V.Speak().Actor<0 && V.LegacyTime()==V.T);
                assert(!V.AtYears() && !V.AtShore() && !V.AtApart() && !V.AtTape() && !V.AtBog() && !V.AtStay());
                assert(!V.Decide(1,true,true) && V.Rhythm==Sync);
                const double Before=V.Clock,Time=V.LegacyTime();
                for (double Bad:{0.,-Dt,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
                    assert(!V.Advance(Bad,1,true,true) && V.Clock==Before && V.LegacyTime()==Time);
                // На любом кадре, включая последний до склейки, можно начать заново.
                auto Retry=V;
                assert(Retry.Arrive() && Retry.CanLegacy() && !Retry.MoneyForCar && !Retry.AtLegacy());
                assert(Retry.Now==P::Arrival && !Retry.Pick && !Retry.WaveEnding && !Retry.TriedBeat && !Retry.Rhythm);
                if (Replay && I+1==Seconds*Hz) *Replay=V;
                ++Seen;
            }
            const bool Hit=V.AtLegacy() || (Sync && V.OnWaveBeat());
            assert(V.Advance(Dt,1,Hit,true)==(I+1==Seconds*Hz));
        }
    };
    Play(P::Answer,6);
    if (V.AtBridge()) Play(P::Wave,12);
    if (V.AtTower()) Play(P::Stairs,9);
    switch (End->Id)
    {
    case Ending::Bog:Play(P::Bog,6);break;
    case Ending::Sacrifice:Play(P::Order,3);Play(P::Departure,6);break;
    case Ending::Defend:Play(P::Tape,6);break;
    case Ending::NoSurrender:
    case Ending::FailedSwim:if (Car) Play(P::Legacy,6);break;
    case Ending::TakeBlame:Play(P::Shore,3);Play(P::Reply,3);break;
    case Ending::TwoYearsLater:Play(P::Years,12);break;
    case Ending::LeaveAlone:
    case Ending::CoverUtyug:
    case Ending::GoSeparateWays:Play(P::Apart,9);break;
    }
    assert(V.Now==P::LastFrame && !V.Cue() && !V.Arrive() && !V.Decide(1,true,true));
    assert(!V.Advance(Dt,1,true,true) && V.Pick==Pick && V.WaveEnding==Wave && V.MoneyForCar==Car);
    assert(V.Now==P::LastFrame && !V.Cue() && V.AtLegacy()==Car && V.AtWave()==(Fatal && !Car));
    assert(V.AtShore()==(End->Id==Ending::TakeBlame) && V.AtYears()==(End->Id==Ending::TwoYearsLater));
    assert(V.AtApart()==V.Split && V.AtBog()==(End->Id==Ending::Bog));
    assert(V.AtStay()==(End->Id==Ending::Sacrifice) && V.AtTape()==(End->Id==Ending::Defend));
    if (Car) assert(V.LegacyTime()==6. && Seen==6*Hz);
    if (V.AtWave()) assert(V.WaveTime()==12.);
    return Seen;
}
}

int main()
{
    std::puts("hz,routes,preflight,charge,failed_swim,below,at,above,legacy_frames,replays");
    for (int Hz:{30,60,120})
    {
        int Routes=0,Preflight=0,Funds[3]{},Charge=0,Swim=0,Frames=0,Replays=0;
        for (auto Bond:{Trust::Split,Trust::Partners,Trust::InSync})
        for (auto Record:{Profile::Clean,Profile::Violent})
        for (bool Tower:{true,false})
        for (int Delta:{-1,0,1})
        {
            Take V;
            V.Now=P::Done;
            V.Bond=Bond;
            V.Split=Bond==Trust::Split;
            V.DealMade=Tower;
            V.Past={Bond,Record,2'000'000+Delta};
            const bool Eligible=!Tower && !V.Split && Delta>=0;
            assert(V.CanLegacy()==Eligible && !V.AtLegacy() && !V.MoneyForCar);
            assert(V.NeedsCar()==(Eligible || V.CanMeet()));
            if (Eligible)
            {
                Take Invalid=V;
                Invalid.Past.Record=Profile(9);
                assert(!Invalid.CanLegacy());
            }
            Preflight+=Eligible;
            for (int Pick=1;Pick<=int(V.Options().size());++Pick)
            {
                Take Replay;
                ++Routes;
                const int Seen=Run(V,Pick,Hz,&Replay);
                if (!Seen) continue;
                Frames+=Seen;
                ++Funds[Delta+1];
                if (Pick==1) ++Charge;
                else ++Swim;
                // Новый выбор после прерывания. При чистом профиле вместо
                // мастерской должен появиться берег или встреча через два года.
                assert(Replay.Now==P::Legacy && std::abs(Replay.LegacyTime()+1./Hz-6.)<1.e-7);
                const int Again=Run(Replay,3-Pick,Hz,nullptr);
                assert(Again==(Record==Profile::Violent ? 6*Hz:0));
                ++Replays;
            }
        }
        assert(Routes==96 && Preflight==8 && Charge==8 && Swim==4 && Replays==12);
        assert(Funds[0]==0 && Funds[1]==6 && Funds[2]==6 && Frames==72*Hz);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Routes,Preflight,Charge,Swim,
                    Funds[0],Funds[1],Funds[2],Frames,Replays);
    }
}
