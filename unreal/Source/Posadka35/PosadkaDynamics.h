// Динамика машин без зависимости от UE. Метры, секунды, радианы. X вперёд, Y вправо.
#pragma once

#include "PosadkaPower.h"
#include "PosadkaTyreDamage.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaDrive
{
constexpr double StepTime = 1.0 / 120.0;
constexpr double Gravity = 9.81;

struct StockSpec
{
    const char* Type;
    double Kg, Hp, Scale, Base, WheelRadius, MaxSpeed, Grip;
    bool FrontDrive;
    constexpr double Watts() const { return Hp * 745.7 * Scale; }
};

// Эталон «Сарая» для стенда, тюнинга и старых вызовов State{}.
inline constexpr StockSpec Sarai{"sarai",1060,92,1.62,2.43,.285,48,1,false};
constexpr double Wheelbase = Sarai.Base;
constexpr double Radius = Sarai.WheelRadius;
constexpr double Mass = Sarai.Kg;
constexpr double Power = Sarai.Watts();
constexpr double TopSpeed = Sarai.MaxSpeed;

inline double Smooth(double A, double B, double Value)
{
    const double T = std::clamp((Value - A) / (B - A), 0.0, 1.0);
    return T * T * (3.0 - 2.0 * T);
}

inline double Damp(double A, double B, double Rate)
{
    return B + (A - B) * std::exp(-Rate * StepTime);
}

struct Controls
{
    double Throttle = 0;
    double Steering = 0;
    bool Handbrake = false;
    bool Nitro = false;
};

struct Contact
{
    double X = 0;
    double Y = 0;
    double Height = 0;
    bool Hit = false;
    double MountHeight = 0; // Относительно начала шасси, с наклоном и деформацией.
};

struct Road
{
    int Count = 0;
    double Height = 0;
    double Pitch = 0;
    double Roll = 0;
    double Front = 0;
    double Rear = 0;
    std::array<bool,4> Touch{};

    // Front и Rear — суммарные доли опоры осей. При одном контакте
    // всю эту долю получает именно стоящее на дороге колесо.
    std::array<double,4> WheelLoads() const
    {
        const double F=Touch[0] && Touch[1] ? Front : 2.*Front;
        const double R=Touch[2] && Touch[3] ? Rear : 2.*Rear;
        return {Touch[0] ? F : 0., Touch[1] ? F : 0.,
                Touch[2] ? R : 0., Touch[3] ? R : 0.};
    }

    // Одна ось может уже висеть в воздухе. Тогда сохраняем последний наклон по этой оси.
    Road(const Contact (&W)[4], double LastPitch, double LastRoll)
    {
        double Rise = 0, Run = 0, Drop = 0, Span = 0;
        for (int I = 0; I < 2; ++I)
        {
            if (W[I].Hit && W[I + 2].Hit)
            {
                Rise += W[I].Height - W[I + 2].Height;
                Run += W[I].X - W[I + 2].X;
            }
            const int L = I * 2;
            if (W[L].Hit && W[L + 1].Hit)
            {
                Drop += W[L].Height - W[L + 1].Height;
                Span += W[L + 1].Y - W[L].Y;
            }
        }
        Pitch = Run > 0.1 ? std::atan2(Rise, Run) : LastPitch;
        Roll = Span > 0.1 ? std::atan2(Drop, Span) : LastRoll;
        for (int I = 0; I < 4; ++I)
        {
            if (!W[I].Hit) continue;
            Height += W[I].Height - W[I].X * std::tan(Pitch) + W[I].Y * std::tan(Roll);
            ++Count;
            Touch[I]=true;
            (I < 2 ? Front : Rear) += 0.5;
        }
        if (Count) Height /= Count;
    }
};

struct State
{
    PosadkaTyres::Damage Tyres;
    double HalfTrack=.705, MassHeight=.53;
    // Для стендов без геометрии задняя колея равна передней.
    double RearHalfTrack=0.;
    double RearArm() const { return RearHalfTrack>0. ? RearHalfTrack : HalfTrack; }
    double StaticBias() const { return Spec.FrontDrive ? .60 : .50; }
    double RollArm() const { return std::lerp(RearArm(),HalfTrack,StaticBias()); }
    bool AllWheelDrive=false;
    double Vx = 0, Vy = 0, Vz = 0;
    double Yaw = 0, YawRate = 0, Pitch = 0, Roll = 0;
    double Steer = 0, Pedal = 0, StopTime = -1;
    double BodyPitch = 0, BodyRoll = 0, PitchRate = 0, RollRate = 0;
    int Gear = 1;
    bool Braking = false, BrakingByPedal = false;
    double FrontToe = 0, RearToe = 0;
    // Фактическое занижение в метрах после ограничения арками и нижней кромкой.
    double Lowering = 0;
    PosadkaPerf::Build Equipment;
    double CamberFront=0, CamberRear=0, TrackFront=0, TrackRear=0;
    double Wing=0, Canards=0;
    double Rpm=850, Shift=0, ShiftGuard=0, Slip=0, AxleAcceleration=0;
    double FrontSkid=0, RearSkid=0;
    double Tank=1;
    bool Boost=false;
    double Wetness=0, TargetWetness=0;
    StockSpec Spec=Sarai;

    void SetRoadWetness(double Value, bool Snap=false)
    {
        TargetWetness=std::isfinite(Value) ? std::clamp(Value,0.,1.) : 0.;
        if (Snap) Wetness=TargetWetness;
    }

    double SurfaceGrip() const
    {
        if (Wetness==0) return 1.;
        // ENV.grip из js/game.js. При слое воды на скорости 54–144 км/ч
        // дополнительно теряем до 14% сцепления, в том числе при боковом сносе.
        const double Film=Wetness*Wetness;
        const double Fast=Smooth(15.,40.,std::sqrt(Vx*Vx+Vy*Vy));
        return 1.-Film*(.16+.14*Film*Fast);
    }

    double Compression() const { return std::max(.030, .085 - .42 * std::clamp(Lowering, 0., .12)); }
    double Rebound() const { return .125 - .067 * std::clamp(Lowering / .12, 0., 1.); }

    // Высокая ступенька под одним колесом может оказаться выше усреднённой
    // плоскости дороги на весь ход стойки. Учитываем упор до расчёта сцепления.
    void Support(Road& Ground,const Contact (&Points)[4],double Vertical,double Height) const
    {
        for (const auto& P : Points)
            if (P.Hit) Ground.Height=std::max(Ground.Height,P.Height-P.MountHeight-Compression()*Vertical);
        const double MinReach=std::max(Height,Ground.Height)-Rebound()*Vertical;
        Ground.Front=Ground.Rear=0.;
        for (int I=0; I<4; ++I)
        {
            const auto& P=Points[I];
            Ground.Touch[I]=P.Hit && P.Height-P.MountHeight>=MinReach;
            if (Ground.Touch[I]) (I<2 ? Ground.Front : Ground.Rear)+=.5;
        }
    }

    // Ход в сантиметрах относительно смещённого крепления. Колесо прижато
    // к дороге, пока хватает отбоя. Полное сжатие передаётся кузову.
    double RestStroke(double GroundDelta, double MountZ, bool Contacted) const
    {
        return Contacted ? GroundDelta-MountZ : -100.*Rebound();
    }

    double ResolveStrokes(double (&Travel)[4]) const
    {
        const double Bump=100.*Compression(), Extension=100.*Rebound();
        double Rise=0.;
        for (double Stroke : Travel) Rise=std::max(Rise,Stroke-Bump);
        for (double& Stroke : Travel) Stroke=std::clamp(Stroke-Rise,-Extension,Bump);
        return Rise;
    }

    double Forward() const { return Vx * std::cos(Yaw) + Vy * std::sin(Yaw); }
    double Right() const { return Vy * std::cos(Yaw) - Vx * std::sin(Yaw); }

    double WheelAngle(double Side) const
    {
        // На малой скорости внутреннее колесо поворачивается сильнее внешнего.
        const double Angle = std::atan2(Spec.Base * std::sin(Steer),
                                        Spec.Base * std::cos(Steer) - Side * std::sin(Steer));
        return Angle + (Steer - Angle) * Smooth(3, 15, std::abs(Forward()));
    }

    double WheelSpeed(double X, double Y, double Angle) const
    {
        const bool Driven=AllWheelDrive || (Spec.FrontDrive ? X>0 : X<0);
        const double Lock=Driven ? std::max(0.,Equipment.H(8)) : 0.;
        const double RollSpeed=(Forward()-YawRate*Y*(1-Lock))*std::cos(Angle)+
                               (Right()+YawRate*X)*std::sin(Angle);
        const double Rolling=RollSpeed*(1-(X<0 ? RearSkid : FrontSkid));
        return (Driven ? Rolling+Slip : Rolling)/Spec.WheelRadius;
    }

    // Угол рулевой рейки задаёт исходная колея. Точку качения и схождение меняет удар.
    double HubSpeed(const Contact& Hub, double Side, double Toe) const
    {
        return WheelSpeed(Hub.X,Hub.Y,Toe+(Hub.X>0 ? WheelAngle(Side) : 0.));
    }

    // Переход вперёд/назад только через полную остановку и паузу, как в pedals().
    void Pedals(double Input,double Speed)
    {
        const int Direction=Input<0 ? -1 : 1;
        Braking=false;
        if (Input!=0 && Direction*Gear<0)
        {
            if (Speed*Direction<-.10) StopTime=0;
            else if (StopTime>=0) StopTime+=StepTime;
            if (StopTime>=0 && StopTime<.16)
            {
                Braking=true;
                Pedal=0;
                return;
            }
            Gear=Direction;
            Shift=ShiftGuard=Pedal=Slip=0;
        }
        StopTime=-1;
        const double Rate=Input==0 ? 13. : Input<0 ? 9. : 6.;
        Pedal+=std::clamp(Input-Pedal,-Rate*StepTime,Rate*StepTime);
    }

    static double Ratio(int G)
    {
        constexpr double Ratios[]={0.,3.6,2.02,1.38,1.,.8};
        return G<0 ? -3.4 : Ratios[G];
    }

    double DriveForce(const Controls& Input,const Tuning& M,double U,double Grip,double Driven)
    {
        Pedals(Input.Throttle,U);
        const double Speed=std::abs(U);
        const bool Spray=Input.Nitro && M.Nitrous>0 && Gear>0 && Input.Throttle>0 &&
                         !Input.Handbrake && !Braking && Driven>0;
        Boost=Spray && Tank>0;
        // При пустом баллоне не чередуем перезаправку и впрыск каждый второй шаг.
        if (Boost) Tank=std::max(0.,Tank-StepTime/M.Duration);
        else if (!Spray) Tank=std::min(1.,Tank+StepTime*M.Recharge);

        const double G=Ratio(Gear)*M.FinalDrive;
        const double R=Spec.WheelRadius;
        const double Shaft=std::abs((U*(1-(Spec.FrontDrive ? FrontSkid : RearSkid))+Slip)*G)*9.549/R;
        const double Start=2300-1700*Smooth(3,5.5,Speed);
        const double Free=850+std::abs(Pedal)*Start;
        Shift=std::max(0.,Shift-StepTime);
        ShiftGuard=std::max(0.,ShiftGuard-StepTime);
        Rpm=std::clamp(Shift>0 ? Damp(Rpm,Shaft,9.) : std::max(Shaft,Free),850.,6500.);
        const double Cap=Spec.MaxSpeed*(1+.36*(M.Engine-1))*(Boost ? 1.2 : 1.);
        const double Base=std::max(Speed,2.6);
        const double Kappa=Slip/Base;
        if (Shift==0 && Gear>0 && !Input.Handbrake)
        {
            // Обороты на буксующей оси могут уже соответствовать следующей
            // ступени, а дорожная скорость ещё нет. Не даём коробке «охотиться».
            const double RoadRpm=Speed*G*9.549/R;
            if (Gear<5 && Pedal>0 && Driven>0 &&
                ((Rpm>3300+2750*Pedal && RoadRpm>.82*Rpm) || U>.91*Cap))
            {
                ++Gear;
                Shift=.20*M.ShiftTime;
                ShiftGuard=.8;
            }
            else if (Gear>1 && (RoadRpm<1450 || Rpm<(ShiftGuard>0 ? 1500 : 1700+1300*Pedal)))
            {
                --Gear;
                Shift=.13*M.ShiftTime;
            }
        }
        const bool Locked=Input.Handbrake && !Spec.FrontDrive;
        if (Braking || Locked || Gear<0 || Pedal<=0)
        {
            Slip=Locked || Braking ? 0. : Damp(Slip,0.,24.);
            if (Gear<0 && !Braking) return Driven*Spec.Kg*Pedal*3.6*Smooth(-9,-8,U);
            return 0.;
        }

        // Кривая момента, главная пара и запуск сцеплением из js/phys.js.
        // Запас на первой передаче уходит в разгон колёс, а не в разгон кузова.
        const double Curve=Rpm<3600 ? .66+.34*Smooth(700,3600,Rpm) : 1-.28*Smooth(4300,6400,Rpm);
        const double Lc=Speed<17 || M.Launch<0 ? M.Launch : 0.;
        const double Assist=1-.62*M.Control*(1+.45*Lc)*Smooth(.22-.10*Lc,.55-.24*Lc,Kappa);
        const double Torque=Spec.Watts()/586/.80*M.Engine*Pedal*Curve*Assist*(Boost ? 1+.5*M.Nitrous : 1.);
        const double Drive=Torque*G/R*.96*(Shift>0 ? .10 : 1.)*
                           Smooth(Cap,.95*Cap,U)*Smooth(6500,6350,Shaft);
        const double Unload=std::min(1.,std::abs(YawRate*U)/Gravity);
        const double Diff=1-(1-M.Differential)*std::min(1.,.30*Unload+2*(1-Driven));
        // У переднеприводных 60% веса спереди (GCar.bias), при разгоне часть
        // нагрузки уходит назад. Высота центра масс 47 см, как в js/phys.js.
        const double Load=Spec.FrontDrive ? std::clamp(.60-.47*AxleAcceleration/(Gravity*Spec.Base),0.,1.) : .60;
        const double Limit=Driven*Spec.Kg*Grip*Load*(Spec.FrontDrive ? M.FrontGrip : M.RearGrip)*M.Traction*Diff;
        // Суммарная инерция колёс и отражённая через редуктор инерция мотора.
        // Неявный шаг по жёсткости шины устойчив на малой скорости при 120 Гц.
        constexpr double B=2.166, Peak=.115;
        const auto Tire=[&](double S){return Limit*std::sin(1.38*std::atan(B*S/(Peak*Base)));};
        const double Stiffness=Slip>.0001 ? Tire(Slip)/Slip : Limit*1.38*B/(Peak*Base);
        const double Inertia=(2*.95+.11*G*G)/(R*R);
        Slip+=StepTime*(Drive-Tire(Slip)-Inertia*AxleAcceleration)/(Inertia+StepTime*Stiffness);
        Slip=std::clamp(Slip,0.,std::max(0.,6500*R/(G*9.549)-U));
        return Tire(Slip);
    }

    // На каждой оси усилие колодок ограничено нагрузкой на шины и работой ABS.
    double BrakeForce(const Tuning& M,double Speed,double Grip,double Front,double Rear,bool Hand,double Surface)
    {
        const double Limit=1+.14*(M.Abs-.35);
        const double F=.90*M.Brake*(.62+M.Bias), R=.90*M.Brake*(.38-M.Bias);
        const double FMax=.62*M.FrontGrip*Limit, RMax=.38*M.RearGrip*Limit;
        // Частичная блокировка под педалью влияет на вращение колёс и обороты вала.
        const auto Skid=[&](double Demand)
        {
            return Smooth(.2,2.,std::abs(Speed))*(.115*std::min(1.,Demand)+
                   (1-M.Abs)*Smooth(1.,1.5,Demand));
        };
        // Давление в тормозах прежнее, порог блокировки на воде ниже.
        // В продольном усилии покрытие уже учтено через Grip.
        FrontSkid=Skid(F/(FMax*Surface));
        RearSkid=Skid(R/(RMax*Surface));
        const double Cap=Grip*(Front*std::min(F,FMax)+Rear*std::min(R+(Hand ? .30*M.Hand : 0.),RMax));
        return -Spec.Kg*std::clamp(Speed/StepTime,-Cap,Cap);
    }

    void Advance(const Controls& Input, const Road& Ground, double& Z)
    {
        constexpr double H = StepTime;
        const Tuning M(Equipment,CamberFront,CamberRear,TrackFront,TrackRear,Wing,Canards);
        const double C = std::cos(Yaw), S = std::sin(Yaw);
        double U = Forward(), V = Right();
        const double Speed = std::abs(U), Sign = U < 0 ? -1.0 : 1.0;
        if (Wetness!=TargetWetness)
        {
            Wetness=Damp(Wetness,TargetWetness,5.);
            if (std::abs(TargetWetness-Wetness)<.0001) Wetness=TargetWetness;
        }
        const double Surface=SurfaceGrip();
        const double Grip = .98*std::max(.2*Gravity,Gravity + M.Downforce*(U*U+V*V)/Spec.Kg)*M.Grip*
                            (1. + .9 * std::clamp(Lowering, 0., .12))*Surface*Spec.Grip;
        if (Tyres.Mask) Tyres.Leak(H,Speed);
        if (Tyres.Overturned)
        {
            Tyres.Slide(H,Vx,Vy,YawRate,Yaw,Surface);
            if (Ground.Count) { Z=Ground.Height; Pitch=Ground.Pitch; Roll=Ground.Roll; Vz=0.; }
            else { Vz-=Gravity*H; Z+=Vz*H; }
            Pedal=Slip=AxleAcceleration=0.;
            Rpm=Damp(Rpm,0.,4.);
            Boost=Braking=BrakingByPedal=false;
            return;
        }
        const double Limit = (0.62 - 0.49 * Smooth(4, 34, Speed))*M.Range;
        const double Assist = U > 5 ? 0.75 * M.Counter * std::clamp(std::atan2(V, Speed), -0.5, 0.5) : 0.0;
        Steer = Damp(Steer, std::clamp(Input.Steering * Limit + Assist, -0.74, 0.74),
                     (Input.Steering != 0 ? 7 : 10)*M.Response);

        const bool Supported = Ground.Count && Z <= Ground.Height + std::min(.10, Rebound());
        const auto Loads=Supported ? Ground.WheelLoads() : std::array<double,4>{};
        const double Front=.5*(Loads[0]*Tyres.Grip(0,Wetness)+Loads[1]*Tyres.Grip(1,Wetness));
        const double Rear=.5*(Loads[2]*Tyres.Grip(2,Wetness)+Loads[3]*Tyres.Grip(3,Wetness));
        const double Load = (Front + Rear) * 0.5;
        const bool Fwd=Spec.FrontDrive;
        const double Thrust=DriveForce(Input,M,U,Grip,AllWheelDrive ? Load : Fwd ? Front : Rear);
        const double Pull=!Braking ? Thrust*std::sin(Steer)*(AllWheelDrive ? .5 : Fwd ? 1. : 0.) : 0.;
        double Force=AllWheelDrive ? Thrust*(1.+std::cos(Steer))*.5 : Fwd ? Thrust*std::cos(Steer) : Thrust;
        FrontSkid=RearSkid=0;
        if (Braking) Force=BrakeForce(M,U,Grip,Front,Rear,Input.Handbrake,Surface);
        BrakingByPedal = Braking;
        Braking = Braking || Input.Handbrake;
        if (Input.Handbrake && Rear > 0)
        {
            // Трос блокирует задние колёса. У переднеприводных остаётся
            // тяга спереди, но тормоз сам по себе не толкает машину назад.
            RearSkid=1;
            const double Hand=Grip*std::min(.30*M.Hand,.38*M.RearGrip);
            if (!BrakingByPedal && Fwd)
                Force-=Spec.Kg*std::clamp(U/H+Force/Spec.Kg,-Hand*Rear,Hand*Rear);
            else if (!BrakingByPedal) Force=-Spec.Kg*std::clamp(U/H,-Hand,Hand)*Rear;
            if (Speed < 0.1 && (!Fwd || Thrust==0)) Force = -Spec.Kg * U / H;
        }
        Force -= Load * (14 * U + Spec.Kg * 0.012 * Gravity * std::clamp(U, -1.0, 1.0));
        Force -= (.42+M.Drag) * U * Speed;

        // Две оси и нелинейный увод шин из js/car.js. Ручник срывает заднюю ось.
        const double Bias=StaticBias();
        const double Nose=Spec.Base*(1-Bias), Tail=Spec.Base*Bias;
        const double Blend = Smooth(1.2, 4, Speed);
        const double Af = std::atan2(V + YawRate * Nose, std::max(Speed, 1.5)) - (Steer+FrontToe) * Sign;
        const double Ar = std::atan2(V - YawRate * Tail, std::max(Speed, 1.5)) - RearToe * Sign;
        double RearGrip=M.RearGrip, FrontGrip=M.FrontGrip;
        double& DrivenGrip=Fwd ? FrontGrip : RearGrip;
        DrivenGrip*=1-.07*M.Lock*std::max(0.,Pedal);
        if (Input.Handbrake) RearGrip*=std::clamp(1-.66*M.Hand,.16,.85);
        else if (BrakingByPedal)
        {
            if (U>9 && std::abs(Input.Steering)>.3) RearGrip*=1-.20*M.Breakaway;
            RearGrip*=1+std::min(0.,M.Bias)*1.7;
            FrontGrip*=1-std::max(0.,M.Bias)*1.3;
        }
        if (!BrakingByPedal && (!Input.Handbrake || Fwd))
            DrivenGrip*=1-.55*Smooth(.04,.34,Slip/std::max(Speed,2.6));
        const double Scale = -Spec.Kg * Grip * Blend;
        const double Ff = Scale * Bias * Front * FrontGrip * std::sin(1.35 * std::atan(9.5 * Af));
        const double Fr = Scale * (1-Bias) * Rear * RearGrip * std::sin(1.35 * std::atan(9.5 * Ar));
        double Ax = (Force - Ff * std::sin(Steer) * Sign) / Spec.Kg;
        const double FrontSide=Ff * std::cos(Steer) + Pull;
        const double Ay = (FrontSide + Fr) / Spec.Kg;
        if (Tyres.Mask)
        {
            const double CG=std::max(.28,MassHeight-Lowering);
            Tyres.Transfer(H,Ay,U*std::sin(Af),U*std::sin(Ar),Speed,Surface,RollArm(),CG,Loads);
            if (Supported)
            {
                const auto Loss=Tyres.Loss(U,HalfTrack,RearArm(),Loads);
                Ax-=Loss.Drag;
                YawRate+=Loss.Torque*H/1.35;
                if (Tyres.Overturned)
                {
                    const double Energy=Tyres.Rate*Tyres.Rate*(.28+CG*CG+RollArm()*RollArm());
                    const double Factor=std::sqrt(std::max(0.,1.-Energy/std::max(1.,U*U+V*V)));
                    U*=Factor; V*=Factor;
                }
            }
        }
        if (Supported)
        {
            Pitch = Damp(Pitch, Ground.Pitch, 14);
            Roll = Damp(Roll, Ground.Roll, 14);
            if (!Braking || Speed > 0.1) Ax -= Gravity * std::sin(Pitch);
            const double Moment=Fwd ? Nose*FrontSide-Tail*Fr : Nose*(FrontSide-Fr);
            YawRate += Moment / (Spec.Kg * 1.35) * H;
            YawRate *= 1 - H * (9 - 8.45 * Blend)*M.Stability;
            YawRate += (U * std::tan(Steer) / Spec.Base - YawRate) * (1 - Blend) * Front;
            V *= 1 - (1 - Blend) * H * 14;
        }
        AxleAcceleration=Ax;
        U += Ax * H;
        if (Supported && std::abs(U) < 0.04 && !Pedal && std::abs(Pitch) < 0.015) U = 0;
        V += Ay * H;
        Vx = C * U - S * V;
        Vy = S * U + C * V;
        Yaw += YawRate * H;

        Vz -= Gravity * H;
        Z += Vz * H;
        if (Ground.Count && Z <= Ground.Height)
        {
            Z = Ground.Height;
            Vz = U * std::tan(Ground.Pitch) - V * std::tan(Ground.Roll);
        }
        // В js/phys.js k = нагрузка / ход отбоя. Столько же добавляем к
        // возвращающему моменту, сохраняя относительное демпфирование.
        const double Travel=.125/Rebound();
        const double Spring=Travel*M.Springs;
        const double RollSpring=Spring*(1+.42*(M.Bar-1));
        const double Damping=9*std::sqrt(Travel)*M.Damping;
        PitchRate += (70 * (std::clamp(Ax * 0.0065, -0.07, 0.06) - Spring * BodyPitch) - Damping * PitchRate) * H;
        RollRate += (70 * (std::clamp(-Ay * 0.0085, -0.09, 0.09) - RollSpring * BodyRoll) - Damping * RollRate) * H;
        BodyPitch += PitchRate * H;
        BodyRoll += RollRate * H;
    }

    // Импульс в системе отсчёта препятствия с учётом плеча до пятна контакта.
    void Impact(double Nx, double Ny, double Rx, double Ry,double OtherX=0.,double OtherY=0.)
    {
        const double Arm = Rx * Ny - Ry * Nx;
        const double Closing = (Vx-OtherX) * Nx + (Vy-OtherY) * Ny + YawRate * Arm;
        if (Closing >= 0) return;
        const double Delta = -1.12 * Closing / (1 + Arm * Arm / 1.35);
        Vx += Nx * Delta;
        Vy += Ny * Delta;
        YawRate = std::clamp(YawRate + Arm * Delta / 1.35, -3.0, 3.0);
    }
};
}
