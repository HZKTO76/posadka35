// Исход 6. Отдельно от окна первого удара на мосту и передачи управления.
#include "PosadkaSummitRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace PosadkaSummit;
    using namespace PosadkaChapters;
    using P=Phase;
    std::puts("hz,answered,inputs,accepted,quiet,restarts,cue_changes");
    for (int Hz:{30,60,120}) for (bool Answered:{false,true})
    {
        const double Dt=1./Hz;
        Take V;
        V.Past={Trust::InSync,Profile::Clean,GarageTarget-1};
        V.Answered=Answered;
        V.Now=P::Wave;V.Pass=true;V.Pick=2;V.WaveEnding=6;
        assert(V.CanReach() && !V.CanMeet());
        for (int I=0;I<12*Hz;++I) V.Advance(Dt,0,I==1,false);
        assert(V.Now==P::Shore && V.TriedBeat && !V.Rhythm && !V.Knocked);
        int Heard=0,Resets=0,Changes=0;
        // Перебираем момент единственного нажатия, включая оба края,
        // опоздание во второй половине и полное бездействие.
        for (int Input=-1;Input<6*Hz;++Input)
        {
            auto A=V;
            const bool Answer=Input>=(Answered ? 1:2)*Hz/5 && Input<=13*Hz/5;
            for (int I=0;I<6*Hz;++I)
            {
                const bool First=I<3*Hz;
                assert(A.Now==(First ? P::Shore:P::Reply) && A.Cue()==(First ? 38:Answer ? 40:39));
                assert(A.AtShore() && !A.AtWave() && !A.AtYears() && A.Pass && !A.Loop());
                assert(A.Reached() && A.Pick==2 && A.Speak().Actor<0 && !A.Decide(1,true,true));
                assert(std::abs(A.ShoreTime()-I*Dt)<1.e-6);
                assert(!A.Advance(0.,0,true,false) && !A.Advance(std::numeric_limits<double>::infinity(),0,true,false));
                if (Input==-1 || Input==Hz)
                {
                    auto R=A;
                    assert(R.Arrive() && R.Pass && R.Answered==Answered && !R.Knocked && !R.Reached() && !R.AtShore() && !R.TriedBeat);
                    ++Resets;
                }
                const bool Change=A.Advance(Dt,0,I==Input,false);
                assert(A.Knocked==(Answer && I>=Input));
                assert(Change==(I+1==3*Hz || I+1==6*Hz));
                Changes+=Change;
            }
            assert(A.Now==P::LastFrame && A.AtShore() && A.ShoreTime()==6. && !A.Arrive());
            Heard+=A.Knocked;
        }
        const int Count=6*Hz+1;
        assert(Heard==(Answered ? 12:11)*Hz/5+1 && Resets==12*Hz && Changes==2*Count);
        std::printf("%d,%d,%d,%d,%d,%d,%d\n",Hz,Answered,Count,Heard,Count-Heard,Resets,Changes);
    }
}
