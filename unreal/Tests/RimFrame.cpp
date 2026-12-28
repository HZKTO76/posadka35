// Контрольные состояния переднего правого колеса 2114 на стенде BeadDrive с резким поворотом.
// --pair добавляет вторую кромку и выгружает все четыре профиля для Blender.
// --stages выводит целую шину и три состояния после бокового удара.
// --trace даёт все 360 физических шагов для синхронизации с RimSound.
// hub_z_cm — центр на ровном стенде для осмотра, без подскока шасси.
#include "BeadRig.h"
#include "../Source/Posadka35/PosadkaTyreSeat.h"
#include <cstdio>
#include <string_view>

int main(int Argc,char** Argv)
{
    using namespace BeadTest;
    bool Trace=false,Pair=false,Stages=false;
    for (int K=1;K<Argc;++K)
    {
        const std::string_view Option(Argv[K]);
        if (Option=="--trace") Trace=true;
        else if (Option=="--pair") Pair=true;
        else if (Option=="--stages") Stages=Pair=true;
        else return 2;
    }
    const int CaptureAt=Pair ? 311 : 216;
    Rig R(3,1,0,Impact::Sidewall);
    if (Stages && Trace) return 2;
    constexpr int I=1;
    R.D.Tyres.RimScale=PosadkaLineup::WheelScale(3);
    std::printf("stage,tick,time_s,pressure,grip,drop_cm,hub_z_cm,tear,tear_angle_rad,flange_cm,bead_shift,bead_angle_rad,bead_half_arc_rad,spin,kmh,rim_cm,rim_angle,rim_arc,impulse_ns,work_j%s\n",
                Pair ? ",rim2_cm,rim2_angle,rim2_arc,rim3_cm,rim3_angle,rim3_arc,rim4_cm,rim4_angle,rim4_arc" : "");
    const auto Write=[&](const Rig& State,const char* Name,int Tick)
    {
        const auto& D=State.D;
        const auto& T=D.Tyres;
        const auto& Wheel=State.Arch.Wheel[I];
        const auto& Rim=T.Rims[I];
        const auto& Bead=T.Bead[I];
        const auto Drop=PosadkaTyres::MaterialDrop(T,I);
        std::printf("%s,%d,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,"
                    "%.10g,%.10g,%.10g,%.10g,%.10g,%.10g,%.10g",
                    Name,Tick,Tick*StepTime,T.Air[I],T.Grip(I),Drop,
                    28.08+PosadkaTyres::StandTravel(D,Drop,0.),T.Carcass[I].Tear,T.Carcass[I].Angle,T.Flange(I),
                    Bead.Shift,Bead.Angle,Bead.Arc,State.Spin[I],std::hypot(D.Vx,D.Vy)*3.6,T.DentCM(I),
                    Rim.Angle,Rim.Arc,Wheel.RimImpulse,Wheel.RimWork);
        if (Pair)
            for (int J=1;J<Rim.Limit;++J)
                std::printf(",%.10g,%.10g,%.10g",T.DentCM(I,J),Rim.Sector(J).Angle,Rim.Sector(J).Arc);
        std::puts("");
    };
    if (Stages) Write(Rig(3,1,0,Impact::Stock),"stock",0);
    for (int K=0;K<360;++K)
    {
        PosadkaDrive::Controls Keys;
        if (K>=60 && K<210) Keys.Steering=-1.;
        R.OnRoad(Keys,K==216 ? .04 : Pair && K==311 ? .045 : 0.);
        const bool Capture=K==CaptureAt-1 || K==CaptureAt;
        if (Stages)
        {
            if (K==23 || K==215 || K==311) Write(R,K==23 ? "flat" : K==215 ? "bead" : "folds",K+1);
        }
        else if (Capture || Trace) Write(R,K==CaptureAt-1 ? "before" : K==CaptureAt ? "after" : "drive",K+1);
        if (!Capture) continue;
        const auto& T=R.D.Tyres;
        const auto& Rim=T.Rims[I];
        const auto& Wheel=R.Arch.Wheel[I];
        Check(T.Air[I]==0. && T.Bead[I].Shift>0. && !T.Overturned,"unseating fixture");
        Check(Rim.Count()==int(Pair)+int(K==CaptureAt),"wrong number of dents");
        Check((K==CaptureAt)==(Wheel.RimImpulse>0. && Wheel.RimWork>0.),"missing rim impact");
    }
}
