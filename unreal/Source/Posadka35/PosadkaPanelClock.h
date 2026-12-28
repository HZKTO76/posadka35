// Общий шаг кузова и навесных деталей в трафике и на стенде.
// Игрок на дороге уже использует этот шаг внутри PosadkaCar::Tick.
#pragma once
#include "PosadkaDynamics.h"
#include "PosadkaPanels.h"

namespace PosadkaPanels
{
// Вращение вокруг вертикали интерполируем по короткой дуге.
// Угловая и поступательная скорости заданы симулятором после удара.
inline Frame Between(const Frame& From,const Frame& To,double T)
{
    if ((To.Place()-From.Place()).Squared()>25.) return To;
    Frame F=To;
    // Даже у равномерного движения разные разбиения на кадры дают
    // расхождение в несколько ULP. У торца грани оно меняет порядок
    // контактов. Округляем только интерполированные метры до 10 нм.
    const auto Coordinate=[T](double A,double B){return std::round((A+(B-A)*T)*1.e8)*1.e-8;};
    F.X=Coordinate(From.X,To.X);
    F.Y=Coordinate(From.Y,To.Y);
    F.Z=Coordinate(From.Z,To.Z);
    F.Yaw=From.Yaw+std::remainder(To.Yaw-From.Yaw,6.283185307179586)*T;
    const auto Mix=[T](Vec A,Vec B){return A+(B-A)*T;};
    F.Bank.Origin=Mix(From.Bank.Origin,To.Bank.Origin);
    const Vec Ahead=Mix(From.Bank.Forward,To.Bank.Forward);
    const Vec Across=Cross(Mix(From.Bank.Up,To.Bank.Up),Ahead);
    if (Across.Squared()>1.e-10)
    {
        F.Bank.Forward=Ahead*(1./Norm(Ahead));
        F.Bank.Right=Across*(1./Norm(Across));
        F.Bank.Up=Cross(F.Bank.Forward,F.Bank.Right);
    }
    return F;
}

inline bool Advance(double& Remainder,double Elapsed,PosadkaSoft::Body& Shell,Rack& Panels,
                    const Frame& From,const Frame& To,const Scene& World)
{
    if (!(Elapsed>0.)) return false;
    constexpr double Dt=PosadkaDrive::StepTime;
    Elapsed=std::min(Elapsed,.1);
    Remainder+=Elapsed;
    bool Changed=false;
    while (Remainder+1.e-12>=Dt)
    {
        Remainder=std::max(0.,Remainder-Dt);
        if (Shell.Active())
        {
            Shell.Step(Dt);
            Changed=true;
        }
        if (Panels.Active() || Panels.HasDebris())
            Panels.Step(Dt,Shell,Between(From,To,1.-Remainder/Elapsed),&World);
    }
    return Changed;
}
}
