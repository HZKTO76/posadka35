// ВАЗ-2114, переднее правое колесо. Два независимых заезда с наездом
// в районе вентиля после разрыва и схода борта. Стенд осмотра в сантиметрах.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <cstdio>

namespace
{
using namespace BeadTest;

void Run(bool Mod)
{
    constexpr int Id=PosadkaLineup::Torp,I=1;
    // С осадкой оболочки после пробоя меняется пройденный угол до
    // ступени. Выставляем колесо до первого удара, чтобы под прежней
    // ступенью на шагах 297 и 354 оказался именно вентиль.
    const double InitialSpin=Mod ? 1.18095 : 1.16858;
    Rig R(Id,1,0,Impact::Sidewall,9.,InitialSpin);
    auto& D=R.D;
    auto& T=D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    if (Mod)
    {
        T.SetRim(0,2);
        T.RimDesign[0]=5; // «Сетка», custom.slots[rims].options[5]
    }
    const int Step=Mod ? 353 : 296;
    const double Rise=Mod ? .0472 : .048;
    const double Phase=Mod ? .52-std::numbers::pi : 2.;
    for (int K=0;K<=Step;++K)
    {
        PosadkaDrive::Controls Keys;
        if (K>=60 && K<210) Keys.Steering=-1.;
        R.OnRoad(Keys,K==Step ? Rise : 0.);
        Check(!T.Overturned && (K==Step || !T.Rims[I].Count()),"early impact or roll");
    }
    const auto& Rim=T.Rims[I];
    const auto& W=R.Arch.Wheel[I];
    const auto& B=T.Bead[I];
    const auto Drop=PosadkaTyres::MaterialDrop(T,I);
    const auto Profile=T.RimProfile(I);
    Check(T.Air[I]==0. && B.Shift==1. && Rim.Count()==1 && Rim.Distance(Phase,Rim.Angle)<.001 &&
          Rim.Depth>.014 && W.RimImpulse>0. && W.RimWork>0.,"valve not at impact");
    std::printf("%s,%d,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,"
                "%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g",
                Mod ? "mod" : "stock",Step+1,(Step+1)*StepTime,T.Air[I],T.Grip(I),Drop,
                28.08+PosadkaTyres::StandTravel(D,Drop,0.),T.Carcass[I].Tear,T.Carcass[I].Angle,T.Flange(I),
                B.Shift,B.Angle,B.Arc,R.Spin[I],std::hypot(D.Vx,D.Vy)*3.6,Profile[0],Profile[1],Profile[2],
                W.RimImpulse,W.RimWork);
    for (std::size_t K=3;K<Profile.size();++K) std::printf(",%.10g",Profile[K]);
    std::printf(",%.10g,%.10g,%s,%s,%.10g,%.10g,%.10g\n",T.RimScale,PosadkaLineup::WheelWidthScale(Id),
                Mod ? "mod_rims_5_s2_r" : "stock_samara_rim2_r",Mod ? "mod_tyre_5_s2_r" : "stock_samara_tyre_r",
                Rise*1000.,Phase,Mod ? -7.*std::numbers::pi/8. : Phase);
    const int Design=T.RimDesign[0];
    const auto Flange=T.Flange(I);
    const decltype(T.RimProfile(I)) Empty{};
    ++T.RimDesign[0];
    Check(T.RimProfile(I)==Empty,"dent on replacement");
    T.RimDesign[0]=Design;
    Check(T.RimProfile(I)==Profile,"lost dent on cancel");
    T.Restore();
    Check(T.RimProfile(I)==Empty && !T.Damaged() && T.Air[I]==1. && !T.Bead[I].Shift &&
          T.RimDesign[0]==Design && T.Flange(I)==Flange,"repair left damage or reset equipment");
}
}

int main()
{
    std::puts("stage,tick,time_s,pressure,grip,drop_cm,hub_z_cm,tear,tear_angle_rad,flange_cm,bead_shift,"
              "bead_angle_rad,bead_half_arc_rad,spin,kmh,rim_cm,rim_angle,rim_arc,impulse_ns,work_j,"
              "rim2_cm,rim2_angle,rim2_arc,rim3_cm,rim3_angle,rim3_arc,rim4_cm,rim4_angle,rim4_arc,"
              "scale,width_scale,rim_name,tyre_name,rise_mm,valve_rad,mount_rad");
    Run(false);
    Run(true);
}
