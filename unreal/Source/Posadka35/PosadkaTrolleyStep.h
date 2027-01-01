// Тележка ФАПа. Шаги хранятся только в текущем дубле. Единицы X и Y —
// сантиметры вдоль поручня и по ходу каталки, один вызов на такт 120 Гц.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaTrolley
{
struct Boot
{
    double X=0,Y=0,Lift=0,Roll=0;
};
struct Steps
{
    Boot Feet[2]{{14.,0},{-14.,0}};
    Boot Start{},End{};
    double DXdt=0,DYdt=0,Height=0,Toe=0;
    int Swing=-1,Next=-1,Settle=0;
    double F=0,Phase=0,Effort=0,Sway=0,Up=0;

    void Advance(double DX,double DY)
    {
        // Вычитаем фактическое смещение, в том числе откат после заклинивания.
        // Верх тела смотрит на поручень. Вторая нога остаётся в точке опоры.
        const double VX=DX*120.,VY=DY*120.,Speed=std::hypot(VX,VY);
        const double Width=14.+6.5*std::min(1.,std::abs(VX)/78.);
        const double Period=.33-.10*std::min(1.,std::max(std::abs(VX)/90.,std::abs(VY)/210.));
        Effort+=(std::min(1.,Speed/165.)-Effort)*.105;
        for (Boot& B:Feet) {B.X-=DX;B.Y-=DY;}
        if (Swing<0)
        {
            // Двойная опора во время переноса веса с ноги на ногу.
            if (Settle>0) {--Settle;return;}
            const double L=std::hypot(Feet[0].X-14.,Feet[0].Y);
            const double R=std::hypot(Feet[1].X+14.,Feet[1].Y);
            if (Speed<21. && std::max(L,R)<9.) {Next=-1;return;}
            // Первый шаг в сторону делает наружная нога. После торможения
            // подтягиваем только отставшую, не стягиваем обе одновременно.
            Swing=Speed<21. ? int(R>L):Next>=0 ? Next:int(VX<0.);
            Next=1-Swing;
            Start=Feet[Swing];
            F=DXdt=DYdt=Height=Toe=0;
        }
        else
        {
            Start.X-=DX;Start.Y-=DY;
            End.X-=DX;End.Y-=DY;
        }
        const double S=Swing ? -1.:1.;
        if (F<.66)
        {
            // Фиксируем точку перед касанием. Смена команды не дёргает
            // опускающийся ботинок и не переносит его за вторую ногу.
            const double Ahead=Period*(1.5-F)+.022;
            const double Other=Feet[1-Swing].X;
            const double Target=Width*S+VX*Ahead;
            End.X=Other+S*std::clamp((Target-Other)*S,18.,68.);
            End.Y=VY*Ahead;
        }
        // Перестраиваем остаток кривой Эрмита от текущей скорости ботинка.
        // Резкий удар колеса не меняет направление маха за один кадр.
        const double Left=(1.-F)*Period,U=std::min(1.,1./(120.*Left));
        const auto AdvanceAxis=[&](double& X,double Goal,double& Velocity)
        {
            const double D=Goal-X;
            X+=D*U*U*(3.-2.*U)+Velocity*Left*U*(1.-U)*(1.-U);
            Velocity=6.*D*U*(1.-U)/Left+Velocity*(1.-U)*(1.-3.*U);
        };
        Boot& B=Feet[Swing];
        AdvanceAxis(B.X,End.X,DXdt);
        AdvanceAxis(B.Y,End.Y,DYdt);
        const double Gain=F>0. ? .16:1.;
        Height+=Gain*(std::min(9.,.123*std::hypot(End.X-Start.X,End.Y-Start.Y))-Height);
        Toe+=Gain*(std::clamp((End.Y-Start.Y)*.0028,-.24,.24)-Toe);
        F=std::min(1.,F+1./(120.*Period));
        const double Arc=16.*F*F*(1.-F)*(1.-F);
        B.Lift=Height*Arc;
        B.Roll=Toe*(1.-2.*F)*Arc;
        Sway=-S*Arc;
        Up=Arc;
        Phase=(Swing+F)*.5;
        if (F>=1.) {Swing=-1;Settle=4;}
    }
};
}
