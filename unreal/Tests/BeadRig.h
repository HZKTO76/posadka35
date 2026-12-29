// Ровная дорога, два передних колеса и пять манёвров. Описание в BeadDrive.cpp.
#pragma once
#include "../Source/Posadka35/PosadkaWheelhouse.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include <array>
#include <stdexcept>

namespace BeadTest
{
using namespace PosadkaDamage;
using PosadkaDrive::StepTime;
constexpr int Seconds=6,Steps=120*Seconds;
constexpr double EntrySpeed=75./3.6;
enum class Impact { Stock, Sidewall, Kerb, Spike };
constexpr const char* Names[]={"stock","sidewall","kerb","spike"};

inline void Check(bool Pass,const char* Why)
{
    if (!Pass) throw std::runtime_error(Why);
}

struct Rig
{
    PosadkaDrive::State D;
    Wheelhouse Arch;
    Point H[4]{};
    double X=0.,Y=0.,Z=0.,Travel[4]{},Spin[4]{},Brake=0.;
    int I;
    double Slip=0.,Ay=0.,Load=0.;
    bool Supported=false;

    Rig(int Id,int Side,int Wet,Impact Hit,double NormalSpeed=9.,double InitialSpin=0.): I(Side>0 ? 1 : 0)
    {
        Spin[I]=InitialSpin;
        D.Spec=PosadkaLineup::Cars[Id].Spec;
        D.AllWheelDrive=PosadkaLineup::Offroad(Id);
        D.MassHeight=D.AllWheelDrive ? .72 : Id==19 ? .47 : .53;
        D.Gear=3;
        D.Vx=EntrySpeed;
        D.SetRoadWetness(Wet,true);
        for (int Axle=0;Axle<2;++Axle)
        {
            if (!Id || PosadkaLineup::SplitRims(Id))
                D.Tyres.SetRim(Axle,PosadkaFactory::Diameter(Id!=0));
            else
                D.Tyres.StockFlange[Axle]=PosadkaLineup::Cars[Id].Source==1 ? 19.1 : 22.1;
            if (PosadkaLineup::Rim14(Id)) D.Tyres.StockFlange[Axle]=20.37;
        }
        for (int K=0;K<4;++K)
        {
            H[K]=StockHub(Id,K)*.01;
            Arch.Wheel[K].Side=H[K].Y;
            Arch.Wheel[K].Width=Id ? 8.925*PosadkaLineup::WheelWidthScale(Id) : 10.2;
            Arch.RoadHit(D,K,0.,true,Spin[K]);
        }
        D.HalfTrack=H[1].Y;
        D.RearHalfTrack=H[3].Y;
        if (Hit==Impact::Sidewall)
        {
            // Удар по внешней боковине на высоте ступицы. Продольная
            // скорость машины и нормальная скорость препятствия независимы.
            const double Width=Arch.Wheel[I].Width*.01;
            const auto P=H[I]+Point{.86*D.Spec.WheelRadius,Side*Width,0.};
            for (int K=0;K<4;++K)
                Wheelhouse::StrikeAt(D,K,H[K],P,{0.,-double(Side),0.},Width,NormalSpeed,.10,Spin[K],0.);
        }
        if (Hit==Impact::Spike) D.Tyres.Pierce(I);
    }

    // Знак руля в осях шасси. У штатного тормоза есть только состояния
    // нажат/отпущен. Плавно повышаем долю нажатых подшагов за секунду.
    PosadkaDrive::Controls Input(int Tick,int Turn)
    {
        PosadkaDrive::Controls Keys;
        const double T=Tick*StepTime-.5;
        if (T<0.) return Keys;
        if (Turn==0 && D.Forward()>.10)
        {
            Brake+=.80*PosadkaDrive::Smooth(0.,1.,T);
            if (Brake>=1.) { Brake-=1.; Keys.Throttle=-1.; }
        }
        if (std::abs(Turn)==1 && T<1.5)
            Keys.Steering=Turn*.10*std::sin(std::numbers::pi*T/1.5);
        if (std::abs(Turn)==2 && T<1.25) Keys.Steering=Turn*.5;
        return Keys;
    }

    Point Offset(int K) const
    {
        const double S=std::sin(D.Pitch),C=std::cos(D.Pitch),L=H[K].Y*std::sin(D.Roll);
        return {H[K].X*C+L*S,H[K].Y*std::cos(D.Roll),H[K].X*S-L*C};
    }

    void Step(int Tick,int Turn,Impact Hit)
    {
        // Поперечная острая кромка высотой 8 см под одним колесом.
        OnRoad(Input(Tick,Turn),Hit==Impact::Kerb && Tick==0 ? .08 : 0.);
    }

    // Высота дороги под выбранным передним колесом в метрах до просадки.
    void OnRoad(const PosadkaDrive::Controls& Keys,double Edge)
    {
        // Нормаль ровной опоры вертикальна даже при крене на спущенной
        // шине. На старом заголовке для сравнения доступна только оценка.
        const auto Measure=[&](auto& Sensor,int K,double Height,bool Down)
        {
            if constexpr (requires { Sensor.RoadHit(D,K,Height,Down,Spin[K],0.); })
                Sensor.RoadHit(D,K,Height,Down,Spin[K],0.);
            else Sensor.RoadHit(D,K,Height,Down,Spin[K]);
        };
        // Поддерживаем сравнение с историческим шасси в BeadPath.
        const auto BareRadius=[&](const auto& Tyres,int K)
        {
            if constexpr (requires { Tyres.Bare(K); })
                if (Tyres.Bare(K)) return Tyres.RollingRadius(K,D.Spec.WheelRadius);
            return 0.;
        };
        PosadkaDrive::Contact P[4];
        bool Touch[4]{};
        const double Up=std::cos(D.Pitch)*std::cos(D.Roll);
        for (int K=0;K<4;++K)
        {
            const auto Q=Offset(K);
            // Q.Z учитывает наклон. В вертикальном положении центр открытого
            // диска должен оказаться над дорогой на высоте его закраины.
            const double Radius=BareRadius(D.Tyres,K);
            const double Drop=Radius>0. ? H[K].Z-Radius : D.Tyres.Collapse(K)*D.Spec.WheelRadius;
            P[K]={Q.X,Q.Y,(K==I ? Edge : 0.)-Drop,true,Q.Z};
        }
        PosadkaDrive::Road Road(P,D.Pitch,D.Roll);
        D.Support(Road,P,Up,Z);
        for (int K=0;K<4;++K)
        {
            Touch[K]=!D.Tyres.Overturned && P[K].Height-P[K].MountHeight>=std::max(Z,Road.Height)-D.Rebound()*Up;
            Measure(Arch,K,K==I ? Edge : 0.,Touch[K]);
        }
        const double OldX=D.Vx,OldY=D.Vy,Heading=D.Yaw;
        D.Advance(Keys,Road,Z);
        const double Angle=D.WheelAngle(H[I].Y);
        Slip=(D.Right()+P[I].X*D.YawRate)*std::cos(Angle)-(D.Forward()-P[I].Y*D.YawRate)*std::sin(Angle);
        Supported=Touch[I] && !D.Tyres.Overturned;
        // Оценка нормальной нагрузки переднего колеса по данным на входе Step.
        const double CG=std::max(.28,D.MassHeight-D.Lowering);
        const double Bias=D.StaticBias()-D.AxleAcceleration*CG/(D.Spec.Base*PosadkaDrive::Gravity);
        const double Lateral=std::clamp(-D.BodyRoll/.0085,-14.,14.);
        const double Side=(I ? -1. : 1.)*Lateral*CG/(D.HalfTrack*PosadkaDrive::Gravity);
        Load=Supported ? std::max(0.,.5*D.Spec.Kg*PosadkaDrive::Gravity*Bias*(1.+Side)+
            210.*std::clamp(Travel[I],-12.,9.)) : 0.;
        Arch.Step(D,P,Touch,Travel,Spin,Keys.Handbrake);
        Ay=((D.Vy-OldY)*std::cos(Heading)-(D.Vx-OldX)*std::sin(Heading))/(StepTime*PosadkaDrive::Gravity);
        const double Vertical=std::cos(D.Pitch)*std::cos(D.Roll);
        for (int K=0;K<4;++K)
        {
            const double Radius=BareRadius(D.Tyres,K);
            if (Radius>0.) P[K].Height=(K==I ? Edge : 0.)-(H[K].Z-Radius);
            // Как в конце Step. После Advance уточняем ход по новой
            // высоте разорванной шины, если модель учитывает её осадку.
            const auto Settling=[](const auto& Tyres,int Wheel)
            {
                if constexpr (requires { Tyres.Yielding(Wheel); }) return Tyres.Yielding(Wheel);
                return false;
            };
            if (!Radius && Settling(D.Tyres,K))
                P[K].Height=(K==I ? Edge : 0.)-D.Tyres.Collapse(K)*D.Spec.WheelRadius;
            const double Hub=D.HubSpeed(P[K],H[K].Y,0.);
            const auto Rate=[&](const auto& Tyres)
            {
                if constexpr (requires { Tyres.SpinRate(K,Hub,D.Spec.WheelRadius); })
                    return Tyres.SpinRate(K,Hub,D.Spec.WheelRadius);
                return Radius>0. ? Hub*D.Spec.WheelRadius/Radius : Hub/(1.-Tyres.Collapse(K));
            };
            const double W=Rate(D.Tyres);
            if (!D.Tyres.Overturned && !(Keys.Handbrake && K>=2))
                Spin[K]=std::remainder(Spin[K]+Arch.Wheel[K].Roll*W*StepTime,2.*std::numbers::pi);
            Travel[K]=D.RestStroke(100.*(P[K].Height-Z-Offset(K).Z)/Vertical,0.,true);
        }
        Z+=D.ResolveStrokes(Travel)*Vertical*.01;
        X+=D.Vx*StepTime;
        Y+=D.Vy*StepTime;
    }
};
}
