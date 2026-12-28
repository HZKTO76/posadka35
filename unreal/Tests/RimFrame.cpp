// Контрольные состояния переднего правого колеса 2114 на стенде BeadDrive с резким поворотом.
// Одна дорожная кромка, без второго препятствия. Выгрузка для Blender.
// --trace даёт все 360 физических шагов для синхронизации с RimSound.
// hub_z_cm — центр на ровном стенде для осмотра, без подскока шасси.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <cstdio>
#include <string_view>

int main(int Argc,char** Argv)
{
    using namespace BeadTest;
    const bool Trace=Argc==2 && std::string_view(Argv[1])=="--trace";
    if (Argc!=1 && !Trace) return 2;
    Rig R(3,1,0,Impact::Sidewall);
    auto& D=R.D;
    auto& T=D.Tyres;
    constexpr int I=1;
    T.RimScale=PosadkaLineup::WheelScale(3);
    std::puts("stage,tick,time_s,pressure,grip,drop_cm,hub_z_cm,tear,tear_angle_rad,flange_cm,bead_shift,bead_angle_rad,bead_half_arc_rad,spin,kmh,rim_cm,rim_angle,rim_arc,impulse_ns,work_j");
    for (int K=0;K<360;++K)
    {
        PosadkaDrive::Controls Keys;
        if (K>=60 && K<210) Keys.Steering=-1.;
        R.OnRoad(Keys,K==216 ? .04 : 0.);
        const bool Capture=K==215 || K==216;
        if (!Capture && !Trace) continue;
        const auto& Wheel=R.Arch.Wheel[I];
        const auto& Rim=T.Rims[I];
        const auto& Bead=T.Bead[I];
        const auto Drop=PosadkaTyres::MaterialDrop(T,I);
        std::printf("%s,%d,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,"
                    "%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g\n",
                    K==215 ? "before" : K==216 ? "after" : "drive",K+1,(K+1)*StepTime,T.Air[I],T.Grip(I),Drop,
                    28.08+PosadkaTyres::StandTravel(D,Drop,0.),T.Carcass[I].Tear,T.Carcass[I].Angle,T.Flange(I),
                    Bead.Shift,Bead.Angle,Bead.Arc,R.Spin[I],std::hypot(D.Vx,D.Vy)*3.6,T.DentCM(I),
                    Rim.Angle,Rim.Arc,Wheel.RimImpulse,Wheel.RimWork);
        if (!Capture) continue;
        Check(T.Air[I]==0. && Bead.Shift>0. && !T.Overturned,"unseating fixture");
        Check(K==215 ? !Rim.Depth : Rim.Depth>0. && Wheel.RimImpulse>0.,"missing rim impact");
    }
}
