// №77–79. При 30, 60 и 120 Гц пробуем первое E на каждом видимом кадре.
// Один и тот же сигнал идёт в HUD, записанную метку и исход эпизода.
#include "PosadkaLotRun.h"
#include "PosadkaSpoolRun.h"
#include "PosadkaHaltRun.h"
#include <cassert>
#include <cstdio>

namespace
{
void Sweep(int Chapter,int Hz,auto Cue,int FirstMs,int EndMs,int SpanMs,auto Hit)
{
    const auto Phase=Cue.Now;
    const double Dt=1.f/Hz;
    int Frames=0,Shown=0,Accepted=0;
    for (;Cue.Now==Phase;++Frames)
    {
        assert(Frames<5*Hz);
        const int Tick=Frames*1000;
        const bool Expected=FirstMs*Hz<=Tick && Tick<EndMs*Hz;
        assert(Cue.Window()==Expected);
        Shown+=Cue.Window();
        auto Press=Cue;
        Press.Advance(Dt,0,true);
        assert(Hit(Press)==Expected && Press.Hit==(Expected ? Cue.T:-1.));
        if (Expected)
        {
            ++Accepted;
            // Вторая команда не сдвигает уже поставленную метку.
            Press.Advance(Dt,0,true);
            assert(Press.Hit==Cue.T);
        }
        // Провал кадров с уже нарисованной подсказкой. Принятое нажатие
        // важнее повтора. До появления подсказки повтор допустим лишь раз.
        if (Tick==FirstMs*Hz || Tick==(FirstMs-100)*Hz)
        {
            auto Stall=Cue;
            Stall.Advance(.9,0,true);
            assert(Hit(Stall)==Expected && Stall.Repeated!=Expected);
            if (!Expected)
            {
                assert(Stall.T==0. && Stall.Hit<0.);
                Stall.Advance(5.,0,false);
                assert(Stall.Now!=Phase && !Hit(Stall));
            }
        }
        Cue.Advance(Dt,0,false);
    }
    assert(Frames*1000==SpanMs*Hz && Shown*1000==(EndMs-FirstMs)*Hz && Accepted==Shown && !Hit(Cue));
    std::printf("%d,%d,%d,%d,%d,%d,%d\n",Chapter,Hz,Frames,Shown,Accepted,FirstMs*Hz/1000,EndMs*Hz/1000-1);
}
}

int main()
{
    std::puts("chapter,hz,frames,shown,accepted,first_frame,last_frame");
    for (int Hz:{30,60,120})
    {
        PosadkaLot::Take Door;
        Door.Cut(PosadkaLot::Phase::Buzz);
        Sweep(77,Hz,Door,1000,1700,2800,[](const auto& V){return V.Muted;});
        PosadkaSpool::Take Studio;
        Studio.Cut(PosadkaSpool::Phase::Listen);
        Sweep(78,Hz,Studio,1500,2200,4000,[](const auto& V){return V.Caught;});
        PosadkaHalt::Take Hut;
        Hut.Cut(PosadkaHalt::Phase::Lift);
        Sweep(79,Hz,Hut,1000,1700,3600,[](const auto& V){return V.Caught;});
    }
}
