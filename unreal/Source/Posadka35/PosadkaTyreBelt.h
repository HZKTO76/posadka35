// Усталостное отделение протекторного кольца от пробитой боковины.
// Джоули, метры, ньютоны. Работа изгиба и запас прочности оценочные.
#pragma once
#include "PosadkaTyreBead.h"
#include "PosadkaTyreFailure.h"
#include <array>

namespace PosadkaTyres
{
struct TreadBelt
{
    static constexpr int Count=24;
    static constexpr double Tau=2.*std::numbers::pi;
    std::array<float,Count> Damage{};
    double Wear=0.;
    bool Gone() const { return Wear>=1.; }

    // В Roll нагрузка распределена на четыре соседних сектора. Когда
    // остаток прочности всего кольца меньше запаса одного такого пятна,
    // растёт доля нагрузки на жёсткой закраине через остатки резины.
    // Это оценка по накопленной работе. Один заблокированный участок
    // не может включить переход, а обрыв по-прежнему требует всех секторов.
    double RimShare() const
    {
        constexpr double Patch=4./Count;
        if (Wear<=1.-Patch) return 0.;
        if (Gone()) return 1.;
        const double X=1.-(1.-Wear)/Patch;
        return X*X*(3.-2.*X);
    }

    // Область нагрузки движется по материалу вслед за вращением. Отдельная
    // вытертая площадка при блокировке не может оборвать всю окружность.
    void Roll(const Casing& Cord,const BeadSeat& Bead,double Pressure,double LoadN,double WidthM,
              double Radius,double Start,double Sweep,double SlipJ,double PinchJ)
    {
        if (Gone() || !(Cord.Tear>0. && Bead.Loss()>.82 && Pressure<.12 && LoadN>0. &&
            WidthM>0. && Radius>0. && std::isfinite(Start) && std::isfinite(Sweep))) return;
        // В работу разрушения переходит часть уже теряемой на смятии,
        // уводе и контакте с аркой энергии. Повторно не тормозим шасси.
        const double Open=std::clamp((Bead.Loss()-.82)/.18,0.,1.);
        const double Path=std::abs(Sweep)*Radius;
        const double Flex=.10*LoadN*Path;
        const double Work=Open*(1.-Pressure/.12)*(Flex+.24*std::max(0.,SlipJ)+.28*std::max(0.,PinchJ));
        if (!(Work>0.) || !std::isfinite(Work)) return;
        const double Capacity=60000.*std::clamp(WidthM/.175,.72,1.35)*
            std::clamp(Radius/.195,.83,1.30)*(1.34-.34*Cord.Widest());
        const double Pitch=Tau/Count;
        const int Steps=int(std::ceil(std::clamp(std::abs(Sweep)*2./Pitch,1.,96.)));
        const double Portion=Count*Work/(Steps*Capacity);
        for (int K=0;K<Steps;++K)
        {
            const double X=std::remainder(Start+Sweep*((K+.5)/Steps),Tau)/Pitch+Count;
            const int A=int(X);
            const double F=X-A;
            const auto Deposit=[&](int J,double Weight)
            {
                auto& V=Damage[J%Count];
                if (V>=1.f || !(Weight>0.)) return;
                V=float(std::min(1.,V+Portion*Weight));
            };
            // Конечная длина пятна контакта. Коэффициенты суммируются в 1.
            Deposit(A-1,.20*(1.-F));
            Deposit(A,.60-.40*F);
            Deposit(A+1,.20+.40*F);
            Deposit(A+2,.20*F);
        }
        double Total=0.;
        for (float V:Damage) Total+=V;
        Wear=Total/Count;
    }
};
}
