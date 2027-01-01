// №88. Проверки на реальных float-шагах UE и дробных остатках времени.
// Нельзя попасть в створ только за счёт зависания или преждевременного нажатия.
#include "../Source/Posadka35/PosadkaRotorRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace PosadkaRotor;
    std::puts("hz,float_dt,at_s,offset_m,smooth,stable_s");
    for (int Hz:{30,60,120}) for (bool AsFloat:{true,false})
    {
        const double Dt=AsFloat ? 1.f/Hz:1./Hz;
        Take V; V.Cut(Phase::Hover);
        for (double Bad:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
            V.Advance(Bad,1,true);
        assert(V.T==0 && !V.Locked() && V.Speed==0. && V.Offset==3.6);
        for (int Sign:{-1,1})
        {
            auto A=V;
            A.Offset=Sign*Margin;A.Speed=.42;assert(A.Aligned());
            A.Offset=Sign*(Margin+.00001);assert(!A.Aligned());
            A.Offset=0.;A.Speed=-Sign*.42001;assert(!A.Aligned());
            A.Speed=0.;A.Advance(2.,0,false);assert(!A.Locked() && A.Steady<=.10001);
            A.Steady=0.;
            for (int N=0;N<int(std::ceil(Hold*Hz-1.e-6))-1;++N) A.Advance(Dt,0,false);
            assert(!A.Locked());A.Advance(Dt,0,false);assert(A.Locked());
            A.Advance(Dt,Sign==1 ? 1:2,false);
            assert(!A.Locked());
        }
        for (int N=0;N<Hz*3/2;++N) V.Advance(Dt,1,false);
        assert(V.Offset>.57 && V.Offset<.61 && V.Speed< -2.38);
        assert(std::abs(V.Offset+.25*V.Speed)<.00001);
        // Любой из этих запусков должен позволить дождаться отставших.
        for (int N=Hz*3/2;N<=Hz*15/2+1;++N)
        {
            if (N>=Hz*15/2-1)
            {
                auto A=V; A.Advance(Dt,0,true);
                assert(A.Now==Phase::Call && A.Smooth==(N<Hz*15/2));
                std::printf("%d,%d,%.6f,%.6f,%d,%.3f\n",Hz,AsFloat,V.T,V.Offset,A.Smooth,V.Steady);
                A.Advance(9.,0,false);A.Advance(Dt,1,false);
                assert(A.Pick==1 && A.Now==Phase::After);
            }
            V.Advance(Dt,0,false);
        }
        V.Advance(Dt,0,true);assert(V.Now==Phase::Call && !V.Smooth);
    }
}
