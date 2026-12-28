// Острая кромка под уже повреждённой шиной. СИ, кроме обозначенных см.
// Пластическая работа закраины оценочная, без модели трещин в спицах.
#pragma once
#include "PosadkaTyreBead.h"

namespace PosadkaTyres
{
struct RimDamage
{
    // Первый глубокий замин остаётся на своём месте при вращении и реверсе.
    double Depth=0.,Angle=0.,Arc=0.;
    double FlangeCM=0.;
    int Design=0;

    // Высота дороги под движущейся ступицей по нормали из уже сделанного
    // луча. OffsetX/Y в мировых осях, в метрах относительно центра машины.
    static double SurfaceRate(double Nx,double Ny,double Nz,double Vx,double Vy,double YawRate,
                              double OffsetX,double OffsetY)
    {
        return Nz>.6 ? -(Nx*(Vx-YawRate*OffsetY)+Ny*(Vy+YawRate*OffsetX))/Nz : 0.;
    }
    bool Matches(double Flange,int Style) const
    {
        return Depth>0. && Design==Style && FlangeCM==Flange;
    }
    static double Distance(double A,double B)
    {
        return std::abs(std::remainder(A-B,2.*std::numbers::pi));
    }
    static double Ramp(double T)
    {
        T=std::clamp(T,0.,1.);
        return T*T*(3.-2.*T);
    }
    double At(double LocalAngle) const
    {
        return Depth>0. ? Depth*Ramp(1.-Distance(Angle,LocalAngle)/Arc) : 0.;
    }

    // Начало текучести и упрочнение. Возвращается только работа, затраченная
    // на остаточное смятие, без упругой части и потерь в шине и подвеске.
    double Fold(double Joules,double LocalAngle,double Flange,int Style,double Scale)
    {
        if (!(Joules>0. && Flange>0. && Scale>0.) || !std::isfinite(LocalAngle)) return 0.;
        const bool Same=Matches(Flange,Style);
        const double Old=Same ? Depth : 0.;
        if (Same) Joules*=Ramp(1.-Distance(Angle,LocalAngle)/Arc);
        // Одно локальное смятие. Вторая удалённая точка отнимает энергию
        // у шасси, но не переносит уже образовавшийся залом на другую спицу.
        const double Yield=6400.*Scale,Hardening=390000.;
        const double Force=Yield+Hardening*Old;
        const double Added=std::min(.018*Scale-Old,2.*Joules/(Force+std::sqrt(Force*Force+2.*Hardening*Joules)));
        if (!(Added>0.)) return 0.;
        FlangeCM=Flange;
        Design=Style;
        if (!Same) Angle=std::remainder(LocalAngle,2.*std::numbers::pi);
        Depth=Old+Added;
        Arc=.42+.38*std::sqrt(std::min(1.,Depth/(.018*Scale)));
        return Added*(Force+.5*Hardening*Added);
    }

    struct Hit
    {
        double Impulse=0.,Work=0.,Site=0.;
    };

    // Ребро поперёк направления качения. U — скорость ступицы вдоль
    // плоскости конкретного колеса, включая его поворот и рыскание кузова.
    Hit Edge(double Rise,double U,double Spin,double HubHeight,double Flange,
             int Style,double Scale,double Side,double Air,const BeadSeat& Bead,
             double CornerKg,double EffectiveKg)
    {
        if (!(Air<.40 && Rise>.018 && Scale>0. && Flange>0. && CornerKg>0. && EffectiveKg>0.)) return {};
        const double R=Flange*.01*Scale;
        double Reach=Rise+R-HubHeight;
        if (!(Reach>0. && Reach<R)) return {};
        const double Bottom=Spin-.5*std::numbers::pi;
        const auto SiteAt=[&](double H){ return Bottom+std::copysign(std::acos(1.-H/R),U); };
        if (Matches(Flange,Style)) Reach-=At(SiteAt(Reach));
        if (!(Reach>0.)) return {};
        const double Site=SiteAt(Reach);
        // Даже после потери давления между закраиной и дорогой остаются
        // сложенные слои. Открытый сектор одного борта защищён хуже.
        double Open=0.;
        if (Bead.Shift*Side>0. && Bead.Arc>0.)
        {
            const double Gap=Bead.Arc-Distance(Bead.Angle,Site);
            Open=std::abs(Bead.Shift)*(Bead.Arc>=BeadSeat::Pi ? 1. : Ramp(Gap/.26));
        }
        const double Sin2=Reach*(2.*R-Reach)/(R*R);
        const double Exposed=Ramp((Reach-.002)/.03)*Ramp(1.-Air/.40);
        // Предельный импульс от неподрессоренной массы, спроецированный
        // обратно на горизонталь. Вертикальный упор уже решён в Support.
        const double Moving=std::min(.22*EffectiveKg,std::clamp(.115*CornerKg,22.,54.));
        const double ForceFactor=.64+.26*Open;
        const double J=Moving*std::abs(U)*Sin2*Exposed*ForceFactor;
        const double Removed=J*(std::abs(U)-.5*J/EffectiveKg);
        const double Plastic=(.028+.022*Open)*Removed-(28.-14.*Open);
        return {J,Fold(Plastic,Site,Flange,Style,Scale),std::remainder(Site,2.*BeadSeat::Pi)};
    }
};
}
