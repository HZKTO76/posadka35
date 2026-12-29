// Давление относительно номинала. Порядок углов FL, FR, RL, RR.
// Все величины в СИ. Интегрируется с частотой шасси, отдельно от кадров.
#pragma once
#include "PosadkaTyreFailure.h"
#include "PosadkaTyreResponse.h"
#include "PosadkaRimImpact.h"
#include "PosadkaTyreBelt.h"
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
    std::array<Casing,4> Carcass{};
    std::array<BeadSeat,4> Bead{};
    std::array<RimDamage,4> Rims{};
    std::array<TreadBelt,4> Belt{};
    std::array<RadialResponse,4> Radial{};
    bool Bare(int I) const { return Belt[I].Gone() && Flange(I)>0.; }
    double RimScale=1.;
    int RimDesign[2]{};
    void Restore()
    {
        // Посадочные размеры и выбранные диски не меняются при ремонте.
        Damage Clean;
        Clean.RimRadius=RimRadius;
        Clean.StockFlange=StockFlange;
        Clean.RimScale=RimScale;
        for (int K=0;K<2;++K) Clean.RimDesign[K]=RimDesign[K];
        *this=Clean;
    }
    double DentCM(int I,int Sector=0) const
    {
        return Rims[I].Matches(Flange(I),RimDesign[I/2]) ? Rims[I].Sector(Sector).Depth*100./RimScale : 0.;
    }
    // CPD 8–19. После ремонта и при смене диска обнуляем и невидимые
    // сектора, чтобы прежняя деформация не вернулась со сменой материала.
    using RimData=std::array<float,3*RimDamage::Limit>;
    RimData RimProfile(int I) const
    {
        RimData Profile{};
        const auto& Rim=Rims[I];
        if (Rim.Matches(Flange(I),RimDesign[I/2]))
            for (int K=0;K<RimDamage::Limit && Rim.Sector(K).Depth>0.;++K)
            {
                const auto& Dent=Rim.Sector(K);
                Profile[3*K]=float(Dent.Depth*100./RimScale);
                Profile[3*K+1]=float(Dent.Angle);
                Profile[3*K+2]=float(Dent.Arc);
            }
        return Profile;
    }
    bool Damaged() const
    {
        return Mask || std::any_of(Carcass.begin(),Carcass.end(),[](const auto& C){ return C.Fatigue>=.01; });
    }
    bool Strike(int I,Failure Why,double NormalSpeed,double Mass,double Section,double AngleAtHit)
    {
        if (I<0 || I>=4 || Overturned || Belt[I].Gone() ||
            !Carcass[I].Strike(Why,NormalSpeed,Mass,Section,Air[I],AngleAtHit)) return false;
        Mask|=1u<<I;
        return true;
    }
    void Crush(int I,double Compression,double Section,double LocalAngle)
    {
        if (Compression>Section && Section>0. && !Overturned &&
            Carcass[I].Rupture(Failure::Pinch,1.+(Compression-Section)/.025,LocalAngle))
            Mask|=1u<<I;
    }
    void Work(int I,double Turns,double LoadRatio,double AbrasionJ,double FloorAngle,
              double Sweep,double PinchOffset)
    {
        if (!Overturned && Carcass[I].Work(Turns,LoadRatio,Air[I],AbrasionJ,FloorAngle,Sweep,PinchOffset))
            Mask|=1u<<I;
    }
    bool Leaking() const
    {
        for (int I=0;I<4;++I) if ((Mask&(1u<<I)) && Air[I]>0.) return true;
        return false;
    }
    double Flat(int I) const { return 1.-Air[I]; }
    // У разборного колеса диск ограничивает просадку даже без воздуха.
    // Измерения в ненагруженных координатах меша, до масштаба M150.
    std::array<double,2> RimRadius{},StockFlange{};
    double Flange(int I) const
    {
        return StockFlange[I/2]>0. ? StockFlange[I/2] : RimRadius[I/2];
    }
    void SetRim(int Axle,int Diameter)
    {
        constexpr double Seats[]={21.9,23.7,18.9,21.3};
        if (Axle<0 || Axle>=int(RimRadius.size()) || Diameter<0 || Diameter>=4) return;
        StockFlange[Axle]=0.;
        RimRadius[Axle]=Seats[Diameter]+.2;
    }
    double RestCollapse(int I) const
    {
        const double Rim=Flange(I);
        const double Extra=Rim>0. ? .16*std::max(Carcass[I].Widest(),Bead[I].Loss()) : 0.;
        return std::min((.215+Extra*Flat(I))*Flat(I),1.-(Rim+.35)/28.08);
    }
    bool Yielding(int I) const { return Carcass[I].Tear>0. || Bead[I].Shift!=0.; }
    double Collapse(int I) const
    {
        if (Bare(I)) return 1.-(Flange(I)-.40)/28.08;
        const double Target=RestCollapse(I);
        return Yielding(I) ? Radial[I].Position(.215*Flat(I),Target) : Target;
    }
    // На стоянке воздух может выйти раньше, чем закончится осадка.
    bool NeedsStep() const
    {
        for (int I=0;I<4;++I)
            if ((Mask&(1u<<I)) && (Air[I]>0. ||
                (Yielding(I) && !Bare(I) && Collapse(I)<RestCollapse(I)))) return true;
        return false;
    }
    // Геометрия для удара о кромку. Даже протёртый пояс сохраняет
    // толщину до отделения. Радиус качения может быть меньше.
    double ContactRadius(int I,double Nominal) const
    {
        return Bare(I) ? .01*Flange(I)*RimScale : Nominal*(1.-Collapse(I));
    }
    double RimShare(int I) const { return Flange(I)>0. ? Belt[I].RimShare() : 0.; }
    double RollingRadius(int I,double Nominal) const
    {
        const double Share=RimShare(I);
        const double Rubber=Nominal*(1.-Collapse(I));
        return Share>0. ? std::lerp(Rubber,.01*Flange(I)*RimScale,Share) : Rubber;
    }
    double SpinRate(int I,double Hub,double Nominal) const
    {
        return RimShare(I)>0. ? Hub*Nominal/RollingRadius(I,Nominal) : Hub/(1.-Collapse(I));
    }
    double Grip(int I,double Wetness=0.) const
    {
        const double Rubber=(1.-.79*Flat(I))*(1.-.45*Bead[I].Loss());
        const double Share=RimShare(I);
        return Share>0. ? std::lerp(Rubber,.095-.034*std::clamp(Wetness,0.,1.),Share) : Rubber;
    }
    void Leak(double Dt,double Speed)
    {
        if (!(Dt>0.) || !std::isfinite(Dt)) return;
        for (int I=0;I<4;++I)
            if (Mask&(1u<<I))
            {
                const bool Moving=Yielding(I) && !Bare(I);
                const double Before=Moving ? Collapse(I) : 0.;
                if (!Air[I] && (!Moving || Before==RestCollapse(I))) continue;
                // Саморез или шип оставляет узкий канал. Разрыв корда
                // открывает большой разрез, в том числе на уже проколотом колесе.
                const double Flow=.54+.041*std::min(52.,std::abs(Speed))+
                    18.*(Carcass[I].Tear+Carcass[I].SecondTear)+24.*std::abs(Bead[I].Shift);
                Air[I]=std::max(0.,Air[I]-Dt*Flow*std::sqrt(Air[I]));
                if (Moving) Radial[I].Advance(Dt,Before,RestCollapse(I),Air[I]);
            }
    }
    struct Resistance { double Drag=0, Torque=0; };
    Resistance Loss(double U,double FrontArm,double RearArm,double Front,double Rear) const
    {
        return Loss(U,FrontArm,RearArm,{Front,Front,Rear,Rear});
    }
    Resistance Loss(double U,double FrontArm,double RearArm,const std::array<double,4>& Loads) const
    {
        Resistance R;
        for (int I=0;I<4;++I)
        {
            if (Loads[I]<=0.) continue;
            const double Rubber=(.24+.012*std::abs(U))*(1.+1.15*Bead[I].Loss());
            const double Share=RimShare(I);
            const double ResistanceFactor=Share>0. ? std::lerp(Rubber,.21+.004*std::abs(U),Share) : Rubber;
            const double A=Loads[I]*Flat(I)*std::clamp(U,-1.,1.)*ResistanceFactor;
            R.Drag+=A;
            R.Torque+=(I%2 ? A : -A)*(I<2 ? FrontArm : RearArm);
        }
        return R;
    }

    // Центр масс поднимается по дуге относительно внешней кромки опоры.
    // Замедление на боковине гасит боковой снос. На диске колесо может
    // зацепиться, а энергия вращения ограничена скоростью скольжения.
    void Transfer(double Dt,double Ay,double FrontSlip,double RearSlip,double Speed,double Surface,
                  double HalfTrack,double CG,const std::array<double,4>& Loads)
    {
        Impact=0;
        if (Overturned || !Mask) return;
        const double Side=Ay>0 ? -1. : 1.;
        const int I=Side<0 ? 0 : 1;
        // Учитываем только касающиеся дороги шины с внешней стороны.
        // После потери опоры остаточный Trip затухает без нового толчка.
        const double Front=Loads[I]*Flat(I), Rear=Loads[I+2]*Flat(I+2);
        const bool Supported=Front>0. || Rear>0.;
        const double Scrub=std::max(std::abs(FrontSlip)*Front,std::abs(RearSlip)*Rear);
        const double Leverage=std::abs(Ay)*CG/(HalfTrack*9.81);
        const double Rim=std::clamp((std::max(Front,Rear)-.56)/.37,0.,1.);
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
