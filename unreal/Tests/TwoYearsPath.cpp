// №93. Право на встречу, выбор, последний кадр и повтор после прерывания.
#include "PosadkaSummitRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace PosadkaChapters;
    using namespace PosadkaSummit;
    using P=Phase;
    std::puts("hz,routes,eligible,arrivals,frames,restarts,below,at,above");
    for (const int Hz:{30,60,120})
    {
        const double Dt=1./Hz;
        int Routes=0,Eligible=0,Arrivals=0,Frames=0,Restarts=0;
        int Funds[3]{};
        for (const Trust Bond:{Trust::Split,Trust::Partners,Trust::InSync})
        for (const Profile Record:{Profile::Violent,Profile::Clean})
        for (const bool Tower:{true,false})
        for (int Delta:{-1,0,1})
        {
            Take Base;
            Base.Past={Bond,Record,GarageTarget+Delta};
            Base.Now=P::Done;
            Base.Bond=Bond;
            Base.Split=Bond==Trust::Split;
            Base.DealMade=Tower;
            const bool CanOpen=!Tower && Bond==Trust::InSync && Record==Profile::Clean && Delta>=0;
            assert(Base.CanMeet()==CanOpen && !Base.AtYears());
            Eligible+=CanOpen;
            for (int Pick=1;Pick<=int(Base.Options().size());++Pick)
            {
                ++Routes;
                Take V=Base;
                assert(V.Arrive());
                while (V.Now==P::Arrival)
                {
                    assert(V.Clock<10.);
                    V.Advance(Dt,0,false,false);
                }
                if (V.SwitchBack()) V.Pass=false;
                assert(V.Decide(Pick,false,false));
                assert(!V.Decide(0,true,false) && !V.Reunited());
                assert(V.Decide(0,false,true) && !V.AtYears());
                assert(V.Decide(Pick,false,false));
                while (!V.CanAgree())
                {
                    assert(V.Clock<11.);
                    V.Advance(Dt,0,false,false);
                }
                assert(V.Decide(0,true,false));
                const bool Visit=CanOpen && Pick==2;
                assert(V.Reunited()==Visit && !V.AtYears());
                int Seen=0,Swim=0;
                while (V.Now!=P::LastFrame)
                {
                    assert(V.Clock<41.);
                    Swim+=V.AtWave();
                    if (V.AtYears())
                    {
                        assert(Visit && V.Now==P::Years && !V.AtWave() && Swim==12*Hz);
                        assert(V.Cue()==37 && V.Speak().Actor<0 && !V.Loop());
                        assert(!V.Decide(1,true,true) && V.Pick==2);
                        for (const double Invalid:{0.,-Dt,std::numeric_limits<double>::quiet_NaN()})
                            assert(!V.Advance(Invalid,1,true,true));
                        assert(std::abs(V.YearsTime()-Seen*Dt)<1.e-7);
                        Take Retry=V;
                        assert(Retry.Arrive() && Retry.Now==P::Arrival && Retry.CanMeet());
                        assert(!Retry.AtYears() && !Retry.Reunited() && !Retry.AtWave() && Retry.Pick==0);
                        ++Restarts;
                        ++Seen;
                    }
                    V.Advance(Dt,1,true,true);
                }
                assert(Seen==(Visit ? 12*Hz:0) && V.AtYears()==Visit);
                if (Visit)
                {
                    assert(!V.AtWave() && V.YearsTime()==12. && !V.Arrive());
                    assert(!V.Advance(Dt,1,true,true) && V.YearsTime()==12.);
                    ++Funds[Delta+1];
                    ++Arrivals;
                }
                Frames+=Seen;
            }
        }
        assert(Routes==96 && Eligible==2 && Arrivals==2 && Frames==24*Hz && Restarts==Frames);
        assert(Funds[0]==0 && Funds[1]==1 && Funds[2]==1);
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d\n",Hz,Routes,Eligible,Arrivals,Frames,Restarts,
                    Funds[0],Funds[1],Funds[2]);
    }
}
