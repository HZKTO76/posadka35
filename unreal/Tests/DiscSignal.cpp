// Границы ввода и выход из неудачной попытки без перемотки боя.
#include "../Source/Posadka35/PosadkaSummitRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    namespace X=PosadkaSummit;
    using P=X::Phase;
    std::puts("hz,heard,failures,half_ms,first_ms,last_ms,frames");
    for (int Hz:{30,60,120}) for (bool Heard:{false,true}) for (int Prior:{0,1,2})
    {
        const double Dt=1./Hz;
        const int Ms=Prior>=2 ? 400:Heard ? 300:210;
        X::Take Start;
        Start.Pass=true;Start.Phone=Heard;Start.Tries=Prior;Start.Cut(P::Choice);
        assert(Start.CanDistract()==(Heard || Prior>=2));
        for (double Bad:{0.,-Dt,std::numeric_limits<double>::quiet_NaN()})
        {
            assert(!Start.Advance(Bad,-1,true,false));
            assert(Start.Now==P::Choice && Start.T==0.);
        }
        assert(Start.Advance(Dt,-1,false,false) && Start.Now==P::Chime);
        for (int Sign:{-1,1})
        {
            auto V=Start;
            V.T=1.65+Sign*.001*Ms;assert(V.OnSignal());
            V.T+=Sign*.001;assert(!V.OnSignal());
        }
        int Count=0,First=0,Last=0;
        for (int Tap=0;Tap<3*Hz;++Tap)
        {
            auto V=Start;
            const bool Ok=std::abs(1000*Tap-1650*Hz)<=Hz*Ms;
            for (int I=0;I<3*Hz;++I)
            {
                assert(V.Now==P::Chime);
                V.Advance(Dt,0,I>=Tap,false);
            }
            assert(V.Now==(Ok ? P::Grab:P::Choice));
            assert(V.Signal==Ok && V.Tries==Prior+int(!Ok) && V.WantsFriend());
            assert(std::abs(V.SignalAt-(Ok ? Tap*Dt:0.))<1.e-6);
            if (Ok)
            {
                if (!Count) First=Tap;
                Last=Tap;++Count;
            }
            else if (V.CanDistract())
            {
                assert(V.Advance(Dt,1,false,false) && V.Now==P::Grab && V.Distract);
                assert(!V.Pressed && !V.Signal);
            }
        }
        assert(Count==Last-First+1 && Count>0);
        std::printf("%d,%d,%d,%d,%.3f,%.3f,%d\n",Hz,int(Heard),Prior,Ms,First*1000.*Dt,Last*1000.*Dt,Count);
    }
}
