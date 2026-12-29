// Прямой контакт с навесным листом в его текущей позе. Координаты
// кузова в метрах. Передачу движения стойки через Mount считаем отдельно.
#pragma once
#include "PosadkaDebris.h"

namespace PosadkaPanels
{
struct LeafContact
{
    Vec At{},Normal{};
    double Width=0.,Facing=0.;

    // Обрезаем один и тот же отрезок контакта по всем границам.
    // Независимые проекции ширины на оси завышают перекрытие на углу.
    static bool Clip(double A,double D,double Low,double High,double& First,double& Last)
    {
        if (std::abs(D)<1.e-9) return A>=Low && A<=High;
        const double L=(Low-A)/D,R=(High-A)/D;
        First=std::max(First,std::min(L,R));
        Last=std::min(Last,std::max(L,R));
        return First<=Last;
    }
    template<class Basis>
    bool Locate(const Basis& Pose,Vec Point,Vec Inward,double Radius,bool Boot,
                Vec Center,Vec Half,double Belt)
    {
        const auto Back=[&](Vec V){ return Vec{V.Dot(Pose.Right),V.Dot(Pose.Up),V.Dot(Pose.Forward)}; };
        const Vec P=Back(Point-Pose.Origin);
        Normal=Back(Inward);
        const double Len=std::hypot(Inward.X,Inward.Z);
        const Vec D=Len>1.e-8 ? Back({Inward.Z/Len,0.,-Inward.X/Len}):Vec{};
        // Два участка штамповки по тому же перегибу, что Sheet::Build.
        const double Top=Center.Y+Half.Y,Bottom=Center.Y-Half.Y;
        const double Bend=Boot && Top<=Belt+.25 ? Top-.06:Belt;
        const double Side=Center.X<0. ? -1.:1.;
        const double Reach=Boot ? Half.X:Half.Z;
        double Nearest=Radius+1.;
        for (int Upper=0;Upper<2;++Upper)
        {
            const double Slope=!Upper ? 0. : Boot ? 2.*Half.Z/(Top-Bend) : -.38*Center.X;
            const double Scale=1./std::hypot(Slope,1.);
            const Vec Face=Boot ? Vec{0.,-Slope,1.}*Scale:Vec{-Side,Side*Slope,0.}*Scale;
            const Vec Origin{Center.X,Bend,Center.Z-(Boot ? Half.Z:0.)};
            double A=-Radius,B=Radius;
            // У седана полка почти горизонтальна. Одна толщина по
            // нормали продолжила бы плоскость за замок и за петли.
            if (Boot && !Clip(P.Z,D.Z,Center.Z-Half.Z-.05,Center.Z+Half.Z+.05,A,B)) continue;
            if (!Clip(P.Y,D.Y,Upper ? Bend-.035:Bottom-.045,Upper ? Top+.045:Bend+.035,A,B) ||
                !Clip(Boot ? P.X:P.Z-Center.Z,Boot ? D.X:D.Z,-Reach-.035,Reach+.035,A,B) ||
                !Clip((P-Origin).Dot(Face),D.Dot(Face),-.107,.107,A,B)) continue;
            const double T=std::clamp(0.,A,B);
            if (std::abs(T)>Nearest ||
                (std::abs(T)==Nearest && std::abs(Normal.Dot(Face))<=std::abs(Facing))) continue;
            Nearest=std::abs(T);
            At=P+D*((A+B)*.5);
            Width=(B-A)*.5;
            Facing=Normal.Dot(Face);
        }
        return Nearest<=Radius;
    }
};

// Проверяем путь кромок от предыдущей позы вместе с перемещением и
// поворотом машины. Дверь может достать столб, который прошёл мимо кузова.
struct LeafTrail
{
    Vec Last[4]{};
    bool Ready=false;
    double Pause=0.;

    template<class ToWorld,class ToBody,class Strike>
    void Sweep(const Scene& World,double Dt,const Vec (&Points)[4],ToWorld Place,ToBody Back,Strike Hit)
    {
        struct Crossing { int Index; Vec Force; double Speed; };
        Crossing Found[4];
        int Count=0;
        for (int I=0;I<4;++I)
        {
            const Vec End=Place(Points[I]),Start=Last[I],Delta=End-Start;
            Last[I]=End;
            // Не выводим скорость из телепорта или смены сцены. Один
            // контакт за проход даже при пересечении нескольких лучей.
            if (!Ready || Pause>0. || Delta.Squared()<4.*Dt*Dt ||
                Delta.Squared()>100.*100.*Dt*Dt) continue;
            Plane Face;
            if (!World.Trace(Start,End,Face)) continue;
            const double Speed=-Face.Normal.Dot(Delta)/Dt;
            if (Speed<=2. || (Face.At-Start).Dot(Delta)<=0.) continue;
            // Быстрое скольжение вдоль листа не должно маскировать
            // попадание в соседнюю точку. Нагружаем петли один раз.
            int J=Count++;
            while (J && Found[J-1].Speed<Speed) { Found[J]=Found[J-1]; --J; }
            Found[J]={I,Back(Face.Normal),Speed};
        }
        Ready=true;
        Pause=std::max(0.,Pause-Dt);
        for (int I=0;I<Count;++I)
        {
            const auto& C=Found[I];
            if (!Hit(Points[C.Index],C.Force,std::min(40.,C.Speed))) continue;
            Pause=.025;
            break;
        }
    }
};
}
