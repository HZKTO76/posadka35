// Одинаковый вход в a62f6ed и текущий расчёт. Тест использует только
// поля исходной версии. Из unreal см. Docs/Handoff/Bead.md.
#include "BeadRig.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <string_view>

namespace
{
using namespace BeadTest;
double Run(bool Write)
{
    double Total=0.;
    for (bool Wet:{false,true})
    for (int Turn:{0,-1,-2,2})
    {
        Rig R(3,1,Wet,Impact::Sidewall);
        const auto& D=R.D;
        for (int K=0;K<Steps;++K)
        {
            R.Step(K,Turn,Impact::Sidewall);
            if (Write)
                std::printf("%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.9f,%.8f,%.8f,%.8f,%d\n",Wet,Turn,K+1,
                    StepTime*(K+1),R.X,R.Y,3.6*std::hypot(D.Vx,D.Vy),D.Yaw,D.Tyres.Grip(1),
                    D.Tyres.Air[1],D.Tyres.Loss(D.Forward(),D.HalfTrack,D.RearArm(),1.,1.).Drag,R.Slip,int(D.Tyres.Overturned));
        }
        Total+=R.X+R.Y+D.Vx+D.Vy;
    }
    return Total;
}
}

int main(int Argc,char** Argv)
{
    if (Argc==1)
    {
        std::puts("wet,turn,tick,s,x_m,y_m,kmh,yaw_rad,grip_fr,pressure_fr,tyre_drag_mps2,slip_mps,overturned");
        Run(true);
        return 0;
    }
    if (Argc!=2 || std::string_view(Argv[1])!="--cost") return 2;
    using Clock=std::chrono::steady_clock;
    std::array<double,21> Us{};
    double Total=Run(false);
    for (auto& T:Us)
    {
        constexpr int Trials=4;
        const auto Start=Clock::now();
        for (int K=0;K<Trials;++K) Total+=Run(false);
        T=std::chrono::duration<double,std::micro>(Clock::now()-Start).count()/(Trials*8*BeadTest::Steps);
    }
    std::sort(Us.begin(),Us.end());
    std::puts("sample_batches,substeps_per_batch,median_us,p95_us,checksum");
    std::printf("%zu,%d,%.6f,%.6f,%.8f\n",Us.size(),4*8*BeadTest::Steps,Us[10],Us[19],Total);
}
