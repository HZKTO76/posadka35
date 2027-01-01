// №93. Локальная привязка обуви для бега и разворота у парапета.
#pragma once
#include "PosadkaRig.h"
#include "PosadkaSummitRun.h"

namespace PosadkaBridgeSoles
{
using PosadkaRig::Section;
using PosadkaRig::Model;
// У жёсткой подошвы нет шарнира в колене. В слое P35H ниже 3 см
// вес голени переходит на стопу, до высоты лодыжки влияние плавно сходит
// на нет. Самостоятельное сгибание пальцев сохраняется.
inline void BindSoles(Section& Mesh,const Section& Source,float Mix)
{
    if (Mesh.Rest.size()!=Source.Rest.size()) return;
    for (size_t K=0;K<Mesh.Rest.size();++K)
    {
        auto& V=Mesh.Rest[K];
        if (V.P.Y>=.08f) continue;
        V=Source.Rest[K];
        const float A=std::clamp((.08f-V.P.Y)/.05f,0.f,1.f);
        const float R=Mix*A*A*(3.f-2.f*A);
        for (int I=0;I<4;++I)
        {
            if (!V.Weight[I] || (V.Joint[I]!=14 && V.Joint[I]!=18)) continue;
            const int Ankle=V.Joint[I]+1;
            int Target=-1;
            for (int J=0;J<4;++J)
            {
                if (!V.Weight[J]) {if (Target<0) Target=J;continue;}
                if (V.Joint[J]==Ankle) {Target=J;break;}
            }
            const int Transfer=int(std::lround(V.Weight[I]*R));
            if (!Transfer) continue;
            if (Transfer==V.Weight[I] && (Target<0 || !V.Weight[Target]))
                V.Joint[I]=uint8_t(Ankle);
            else if (Target>=0)
            {
                V.Joint[Target]=uint8_t(Ankle);
                V.Weight[Target]=uint8_t(V.Weight[Target]+Transfer);
                V.Weight[I]=uint8_t(V.Weight[I]-Transfer);
            }
        }
    }
}

// В начале общего плана обе версии используют одну позу из «Ответа».
// Переносим вес за время крупного плана диска до первого шага Царёва.
inline float Amount(const PosadkaSummit::Take& V)
{
    if (!V.AtWave() && !V.AtApart()) return 0.f;
    const double T=V.AtWave() ? V.WaveTime():V.ApartTime();
    const float X=std::clamp(float(T/.72),0.f,1.f);
    return X*X*(3.f-2.f*X);
}

struct Stage
{
    Model Actor;
    Section Costume;
    float Applied=0.f;

    // Один экземпляр у актёра дубля. Не трогаем общий аватар пилота,
    // прохожих и капитана. При перемотке считаем от исходных весов.
    const Model& Pose(const Model& Source,const Section* Wear,const PosadkaSummit::Take* Shot,bool Friend)
    {
        const float Mix=Shot ? Amount(*Shot):0.f;
        if (Mix<=0.f)
        {
            if (Applied>0.f) *this=Stage{};
            return Source;
        }
        if (Applied==0.f)
        {
            std::copy_n(Source.Centers,2,Actor.Centers);
            Actor.Parts[PosadkaRig::Body].Rest=Source.Parts[PosadkaRig::Body].Rest;
            if (Wear) Costume.Rest=Wear->Rest;
        }
        // Только в прорыве и у прикрывающего Царёва сетка головы
        // участвует в расчёте контакта с полом при падении (Rest::Settle).
        // Для прыжка и стоящих актёров достаточно двух центров глаз.
        const bool Falls=Shot->AtWave() ? Shot->Pick==1:Shot->Pick==2 && !Friend;
        if (Falls && Actor.Parts[PosadkaRig::Face].Rest.empty())
            for (int Layer:{PosadkaRig::Face,PosadkaRig::Hair})
                Actor.Parts[Layer].Rest=Source.Parts[Layer].Rest;
        if (Applied!=Mix)
        {
            BindSoles(Actor.Parts[PosadkaRig::Body],Source.Parts[PosadkaRig::Body],Mix);
            if (Wear) BindSoles(Costume,*Wear,Mix);
            Applied=Mix;
        }
        return Actor;
    }
    const Section& Skin(const Section& Original) const
    {
        if (!Applied) return Original;
        return Costume.Rest.empty() ? Actor.Parts[PosadkaRig::Body]:Costume;
    }
};
}
