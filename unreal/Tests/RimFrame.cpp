// Контрольные состояния переднего правого колеса 2114 на стенде BeadDrive с резким поворотом.
// Одна дорожная кромка, без второго препятствия. Выгрузка для Blender.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <cstdio>

int main()
{
    using namespace BeadTest;
    Rig R(3,1,0,Impact::Sidewall);
    auto& D=R.D;
    auto& T=D.Tyres;
    constexpr int I=1;
    T.RimScale=PosadkaLineup::WheelScale(3);
    std::puts("stage,tick,time_s,pressure,grip,drop_cm,hub_z_cm,tear,tear_angle_rad,flange_cm,bead_shift,bead_angle_rad,bead_half_arc_rad,spin,kmh,rim_cm,rim_angle,rim_arc,impulse_ns,work_j");
    for (int K=0;K<217;++K)
    {
        PosadkaDrive::Controls Keys;
        if (K>=60 && K<210) Keys.Steering=-1.;
        R.OnRoad(Keys,K==216 ? .04 : 0.);
        if (K<215) continue;
        const auto& Wheel=R.Arch.Wheel[I];
        const auto& Rim=T.Rims[I];
        const auto& Bead=T.Bead[I];
        const auto Drop=PosadkaTyres::MaterialDrop(T,I);
        std::printf("%s,%d,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,"
                    "%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g\n",
                    K==215 ? "before":"after",K+1,(K+1)*StepTime,T.Air[I],T.Grip(I),Drop,
                    28.08+PosadkaTyres::StandTravel(D,Drop,0.),T.Carcass[I].Tear,T.Carcass[I].Angle,T.Flange(I),
                    Bead.Shift,Bead.Angle,Bead.Arc,R.Spin[I],std::hypot(D.Vx,D.Vy)*3.6,T.DentCM(I),
                    Rim.Angle,Rim.Arc,Wheel.RimImpulse,Wheel.RimWork);
        Check(T.Air[I]==0. && Bead.Shift>0. && !T.Overturned,"unseating fixture");
        Check(K==215 ? !Rim.Depth : Rim.Depth>0. && Wheel.RimImpulse>0.,"missing rim impact");
    }
}
