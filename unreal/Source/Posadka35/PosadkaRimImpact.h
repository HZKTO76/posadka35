// Острая кромка под уже повреждённой шиной. СИ, кроме обозначенных см.
// Пластическая работа закраины оценочная, без модели трещин в спицах.
#pragma once
#include "PosadkaTyreBead.h"
#include <array>

namespace PosadkaTyres
{
struct RimDent
{
    double Depth=0.,Angle=0.,Arc=0.;
};

struct RimDamage : RimDent
{
    // Первый замин хранится в базовом профиле. Индексы постоянны до ремонта.
    static constexpr int Limit=4;
    std::array<RimDent,Limit-1> Extra{};
    const RimDent& Sector(int K) const { return K ? Extra[K-1] : static_cast<const RimDent&>(*this); }
    int Count() const
    {
        int N=0;
        while (N<Limit && Sector(N).Depth>0.) ++N;
        return N;
    }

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
    static double Weight(const RimDent& Dent,double Site)
    {
        return Dent.Arc>0. ? Ramp(1.-Distance(Dent.Angle,Site)/Dent.Arc) : 0.;
    }
    // Одна и та же огибающая для контакта, резины и металла. Соседние
    // заломы не суммируют радиальное смещение в общей части.
    double At(double LocalAngle) const
    {
        double Peak=0.;
        for (int K=0;K<Limit && Sector(K).Depth>0.;++K)
        {
            const auto& Dent=Sector(K);
            Peak=std::max(Peak,Dent.Depth*Weight(Dent,LocalAngle));
        }
        return Peak;
    }

    // Начало текучести и упрочнение. Возвращается только работа, затраченная
    // на остаточное смятие, без упругой части и потерь в шине и подвеске.
    double Fold(double Joules,double LocalAngle,double Flange,int Style,double Scale)
    {
        if (!(Joules>0. && Flange>0. && Scale>0.) || !std::isfinite(LocalAngle)) return 0.;
        const int N=Matches(Flange,Style) ? Count() : 0;
        double Peak=0.,Factor=0.;
        int Index=N;
        for (int K=0;K<N;++K)
        {
            const auto& Dent=Sector(K);
            const double W=Weight(Dent,LocalAngle);
            if (Dent.Depth*W>Peak)
            {
                Peak=Dent.Depth*W;
                Factor=W;
                Index=K;
            }
        }
        const double Yield=6400.*Scale,Hardening=390000.,MaxDepth=.018*Scale;
        // Близкий удар продолжает старый загиб. На его краю отдельный
        // залом имеет смысл, только если он выйдет за текущий профиль.
        if (Factor<.5 && N<Limit && Joules>Peak*(Yield+.5*Hardening*Peak)) Index=N;
        if (Index==Limit) return 0.;
        RimDent& Dent=Index ? Extra[Index-1] : static_cast<RimDent&>(*this);
        const double Old=Index==N ? 0. : Dent.Depth;
        if (Index!=N) Joules*=Factor;
        const double Force=Yield+Hardening*Old;
        const double Added=std::min(MaxDepth-Old,2.*Joules/(Force+std::sqrt(Force*Force+2.*Hardening*Joules)));
        if (!(Added>0.)) return 0.;
        if (!N) Extra={};
        FlangeCM=Flange;
        Design=Style;
        if (Index==N) Dent.Angle=std::remainder(LocalAngle,2.*std::numbers::pi);
        Dent.Depth=Old+Added;
        Dent.Arc=.42+.38*std::sqrt(std::min(1.,Dent.Depth/MaxDepth));
        return Added*(Force+.5*Hardening*Added);
    }

    struct Hit
    {
        double Impulse=0.,Work=0.,Site=0.;
    };

    // Проекция точки на окружность колеса. При скользящем наезде
    // контакт смещается к низу боковины, при заднем ходе — назад.
    static double SiteOffset(double Alpha,double U,double Along)
    {
        const double A=std::copysign(Alpha,U);
        return Along==1. ? A : std::atan2(Along*std::sin(A),std::cos(A));
    }

    // U — скорость ступицы по нормали к ребру с учётом рыскания.
    // На поперечном стендовом пороге нормаль совпадает с осью качения.
    Hit Edge(double Rise,double U,double Spin,double HubHeight,double Flange,
             int Style,double Scale,double Side,double Air,const BeadSeat& Bead,
             double CornerKg,double EffectiveKg,double Along=1.,bool Bare=false)
    {
        if (!(Air<.40 && Rise>.018 && Scale>0. && Flange>0. && CornerKg>0. && EffectiveKg>0.)) return {};
        const double R=Flange*.01*Scale;
        double Reach=Rise+R-HubHeight;
        if (!(Reach>0. && Reach<R)) return {};
        const double Bottom=Spin-.5*std::numbers::pi;
        const auto SiteAt=[&](double A){ return Bottom+SiteOffset(A,U,Along); };
        double Radius=R,AngleToEdge=std::acos(1.-Reach/R);
        if (Matches(Flange,Style) && At(SiteAt(AngleToEdge))>0.)
        {
            // Передний край уже загнут. Ищем первое пересечение профиля с
            // уровнем ступени от передней точки к низу. Внизу возможен зазор.
            const double Level=HubHeight-Rise;
            const auto Height=[&](double A){ return (R-At(SiteAt(A)))*std::cos(A); };
            double Hi=AngleToEdge,Lo=0.;
            if (Height(Lo)<Level)
            {
                // У дна провал. Между двумя заломами видимая часть может
                // быть уже шага равномерной сетки. Находим вершину дуги,
                // прежде чем делить пополам её переднюю часть. Ограничения
                // глубины и ширины в Fold сохраняют выпуклый контур обода.
                double Left=0.,Right=Hi;
                constexpr double Ratio=.6180339887498948;
                double A=Right*(1.-Ratio),B=Right*Ratio,HA=Height(A),HB=Height(B);
                for (int K=0;K<36 && std::max(HA,HB)<Level;++K)
                {
                    if (HA<HB)
                    {
                        Left=A;
                        A=B;
                        HA=HB;
                        B=Left+Ratio*(Right-Left);
                        HB=Height(B);
                    }
                    else
                    {
                        Right=B;
                        B=A;
                        HB=HA;
                        A=Right-Ratio*(Right-Left);
                        HA=Height(A);
                    }
                }
                if (std::max(HA,HB)<Level) return {};
                Lo=HB>=Level ? B : A;
            }
            for (int K=0;K<23;++K)
            {
                const double Mid=.5*(Lo+Hi);
                if (Height(Mid)>=Level) Lo=Mid;
                else Hi=Mid;
            }
            AngleToEdge=Lo;
            Radius=R-At(SiteAt(Lo));
            Reach=Radius-Level;
            if (!(Reach>0.)) return {};
        }
        const double Site=SiteAt(AngleToEdge);
        // Даже после потери давления между закраиной и дорогой остаются
        // сложенные слои. Открытый сектор одного борта защищён хуже.
        double Open=0.;
        if (Bead.Shift*Side>0. && Bead.Arc>0.)
        {
            const double Gap=Bead.Arc-Distance(Bead.Angle,Site);
            Open=std::abs(Bead.Shift)*(Bead.Arc>=BeadSeat::Pi ? 1. : Ramp(Gap/.26));
        }
        const double Sin2=Reach*(2.*Radius-Reach)/(Radius*Radius);
        const double Exposed=Ramp((Reach-.002)/.03)*Ramp(1.-Air/.40);
        // Предельный импульс от неподрессоренной массы, спроецированный
        // обратно на горизонталь. Вертикальный упор уже решён в Support.
        const double Moving=std::min(.22*EffectiveKg,std::clamp(.115*CornerKg,22.,54.));
        const double ForceFactor=Bare ? 1. : .64+.26*Open;
        const double J=Moving*std::abs(U)*Sin2*Exposed*ForceFactor;
        const double Removed=J*(std::abs(U)-.5*J/EffectiveKg);
        const double Plastic=Bare ? .065*Removed-10. : (.028+.022*Open)*Removed-(28.-14.*Open);
        return {J,Fold(Plastic,Site,Flange,Style,Scale),std::remainder(Site,2.*BeadSeat::Pi)};
    }
};
}
