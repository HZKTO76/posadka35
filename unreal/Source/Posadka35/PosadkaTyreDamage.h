// Давление относительно номинала. Порядок углов FL, FR, RL, RR.
// Все величины в СИ. Интегрируется с частотой шасси, отдельно от кадров.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace PosadkaTyres
{
struct Damage
{
    unsigned Mask=0;
    std::array<double,4> Air{1.,1.,1.,1.};
    double Angle=0, Rate=0, Trip=0, Impact=0;
    bool Overturned=false;
    bool Pierce(int I)
    {
        if (I<0 || I>=4 || (Mask&(1u<<I)) || Overturned) return false;
        Mask|=1u<<I;
        return true;
    }
    double Flat(int I) const { return 1.-Air[I]; }
    // У разборного колеса диск ограничивает просадку даже без воздуха.
    // Измерения в ненагруженных координатах меша, до масштаба M150.
    std::array<double,2> RimRadius{};
    void SetRim(int Axle,int Diameter)
    {
        constexpr double Seats[]={21.9,23.7,18.9,21.3};
        if (Axle<0 || Axle>=int(RimRadius.size()) || Diameter<0 || Diameter>=4) return;
        RimRadius[Axle]=Seats[Diameter]+.2;
    }
    double Collapse(int I) const
    {
        return std::min(.215*Flat(I),1.-(RimRadius[I/2]+.35)/28.08);
    }
    double Grip(int I) const { return 1.-.79*Flat(I); }
    void Leak(double Dt,double Speed)
    {
        for (int I=0;I<4;++I)
            if (Mask&(1u<<I))
            {
                const double Flow=.54+.041*std::min(52.,std::abs(Speed));
                Air[I]=std::max(0.,Air[I]-Dt*Flow*std::sqrt(Air[I]));
            }
    }
    struct Resistance { double Drag=0, Torque=0; };
    Resistance Loss(double U,double FrontArm,double RearArm,double Front,double Rear) const
    {
        Resistance R;
        for (int I=0;I<4;++I)
        {
            const double A=(I<2 ? Front : Rear)*Flat(I)*std::clamp(U,-1.,1.)*(.24+.012*std::abs(U));
            R.Drag+=A;
            R.Torque+=(I%2 ? A : -A)*(I<2 ? FrontArm : RearArm);
        }
        return R;
    }

    // Центр масс поднимается по дуге относительно внешней кромки опоры.
    // Замедление на боковине гасит боковой снос. На диске колесо может
    // зацепиться, а энергия вращения ограничена скоростью скольжения.
    void Transfer(double Dt,double Ay,double FrontSlip,double RearSlip,double Speed,double Surface,
                  double HalfTrack,double CG,bool Supported)
    {
        Impact=0;
        if (Overturned || !Mask) return;
        const double Side=Ay>0 ? -1. : 1.;
        const int I=Side<0 ? 0 : 1;
        const double Scrub=std::max(std::abs(FrontSlip)*Flat(I),std::abs(RearSlip)*Flat(I+2));
        const double Leverage=std::abs(Ay)*CG/(HalfTrack*9.81);
        const double Rim=std::clamp((std::max(Flat(I),Flat(I+2))-.56)/.37,0.,1.);
        const double Energy=std::min(Scrub,std::abs(Speed)*.19);
        const double Moment=Supported ? Rim*Energy*Energy*Surface*Leverage : 0.;
        Trip+=(Side*Moment-Trip)*(1.-std::exp(-Dt*9.));
        const double Inertia=.28+CG*CG+HalfTrack*HalfTrack;
        const double Torque=std::abs(Trip)*.91+std::abs(Ay)*CG-9.81*HalfTrack;
        if (Torque>0. && Supported && Side*Trip>0. && Angle*Side>=0.)
            Rate+=Dt*Side*Torque/Inertia;
        else
            Rate-=Dt*(Angle*36.+Rate*7.);
        Angle+=Rate*Dt;
        if (std::abs(Angle)>.17 && Angle*Rate>0.)
        {
            // Для прохождения верхней точки нужна энергия m*g*дельта высоты.
            const double Barrier=9.81*(std::hypot(HalfTrack,CG)-CG);
            const double Available=.5*Rate*Rate*Inertia+.34*Energy*Energy*Rim;
            if (Available>Barrier && Supported)
            {
                Overturned=true;
                Rate=std::copysign(std::min(7.,std::sqrt(2.*Available/Inertia)),Angle);
            }
            else Rate=0;
        }
    }

    // После отрыва колёс шасси скользит. Раздельные контакты борта и крыши,
    // остаёмся на крыше до ремонта. Знак крена совпадает с FRotator::Roll.
    void Slide(double Dt,double& Vx,double& Vy,double& YawRate,double& Yaw,double Surface)
    {
        constexpr double Pi=std::numbers::pi;
        const double Speed=std::hypot(Vx,Vy);
        const double Factor=std::max(0.,1.-Dt*6.7*Surface/std::max(Speed,.001));
        Vx*=Factor; Vy*=Factor;
        YawRate*=std::exp(-1.7*Dt);
        Yaw+=YawRate*Dt;
        Impact=0;
        const double Before=std::abs(Angle);
        if (Before>=Pi) return;
        const double Side=Angle<0 ? -1. : 1.;
        Rate+=Side*Dt*(1.8-std::abs(Rate)*.43);
        Angle+=Dt*Rate;
        if (Before<Pi*.5 && std::abs(Angle)>=Pi*.5)
        {
            Impact=std::abs(Rate)*.94+Speed*.09;
            Rate*=.67;
        }
        if (std::abs(Angle)>=Pi)
        {
            Impact=std::abs(Rate)*1.12+Speed*.12;
            Rate=0;
            Angle=Side*Pi;
        }
    }
};
}
