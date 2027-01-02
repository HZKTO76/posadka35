// №61. В каждой точке нажимаем E в копии заезда. Основной заезд
// проходит все три зоны без съёмки. --measure позволяет сверить старую версию.
#include "PosadkaCylinderRun.h"
#include <cassert>
#include <cstdio>
#include <string_view>

int main(int Count,char** Args)
{
    using namespace PosadkaCylinder;
    const bool Measure=Count==2 && std::string_view(Args[1])=="--measure";
    std::puts("hz,frames,zones,early,late,kinematic");
    for (int Hz:{30,60,120})
    {
        Run Trip;
        Trip.Start(1,Home);
        int Zones=0,Early=0,Late=0,Speed=0;
        const int Frames=int(std::ceil(Arc().back()*Hz/10.));
        for (int F=1;F<=Frames;++F)
        {
            const auto Position=Along(10.*F/Hz);
            auto Replay=Trip;
            const bool Shown=Trip.Framed();
            Replay.Observe(1./Hz,Position,36.,true);
            Trip.Observe(1./Hz,Position,36.,false);
            assert(Replay.Running() && Trip.Running());
            Early+=!Shown && Replay.Good;
            Late+=Shown && !Replay.Good;
            Zones+=Shown;
        }
        assert(Zones>0 && Trip.Finish() && Trip.Seen==7 && !Trip.Good);
        // Меняем скорость между отрисовкой и чтением кнопки, в том числе
        // проходим границу задним ходом. Допуск проверяется по показанному кадру.
        constexpr double Samples[]={13.999,14.,42.,42.001,-35.};
        for (int I=1;I<=3;++I) for (double Before:Samples) for (double After:Samples)
        {
            Run Probe;
            Probe.Start(1,Home);
            Probe.S=Arc().back()*I*.25;
            Probe.Last=Along(Probe.S);
            Probe.Seen=(1<<(I-1))-1;
            Probe.Observe(1./Hz,Probe.Last,Before,false);
            assert(Probe.Framed());
            Probe.Observe(1./Hz,Probe.Last,After,true);
            Speed+=(Probe.Good!=0)!=(Before>=14. && Before<=42.);
        }
        std::printf("%d,%d,%d,%d,%d,%d\n",Hz,Frames,Zones,Early,Late,Speed);
        if (!Measure) assert(!Early && !Late && !Speed);
    }
}
