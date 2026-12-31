// №51. Пробуем нажать на каждом кадре индикатора, в том числе на границах.
// Ожидание и остановка времени не расходуют окно.
#include "PosadkaStudioRun.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace PosadkaStudio;
    std::puts("hz,assisted,first_frame,last_frame,hits,misses,timeout");
    for (int Hz:{30,60,120}) for (bool Assist:{false,true})
    {
        const int WidthMs=Assist ? 680:240;
        Take Base;
        Base.Heard=3;Base.Assisted=Assist;Base.Cut(Phase::Desk);
        Base.Advance(1./Hz,1,false);
        assert(Base.Now==Phase::Cue && Base.T==0.);
        int First=-1,Last=-1,Hits=0;
        for (int Frame=0;Frame<3*Hz;++Frame)
        {
            assert(Base.Now==Phase::Cue);
            // Проверка в целых мс*Гц, не зависящая от реализации InRange.
            const bool Expected=std::abs(1000*(Frame-2*Hz))<=WidthMs*Hz;
            auto Trial=Base;
            for (double Stop:{0.,-1.,std::numeric_limits<double>::infinity(),
                             std::numeric_limits<double>::quiet_NaN()})
            {
                Trial.Advance(Stop,0,true);
                assert(Trial.Now==Phase::Cue && Trial.T==Base.T && Trial.Clock==Base.Clock);
            }
            Trial.Advance(1./Hz,0,true);
            assert(Trial.Now==(Expected ? Phase::Mix:Phase::Miss) && !Trial.Mixed);
            if (Expected)
            {
                if (First<0) First=Frame;
                Last=Frame;++Hits;
            }
            else assert(Trial.Assisted);
            Base.Advance(1./Hz,0,false);
        }
        assert(Base.Now==Phase::Miss && Base.Assisted && !Base.Mixed);
        assert(Last-First+1==Hits && Last+First==4*Hz);
        for (int N=0;N<2*Hz;++N) Base.Advance(1./Hz,0,true);
        assert(Base.Now==Phase::Desk && Base.Heard==3);
        Base.Advance(1./Hz,2,false);
        assert(Base.Now==Phase::Mix);
        for (int N=0;N<8*Hz;++N) Base.Advance(1./Hz,3,true);
        assert(Base.Now==Phase::Choose && Base.Mixed && !Base.Pick);
        std::printf("%d,%d,%d,%d,%d,%d,1\n",Hz,int(Assist),First,Last,Hits,3*Hz-Hits);
    }
}
