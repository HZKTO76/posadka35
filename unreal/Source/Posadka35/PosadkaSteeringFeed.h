// Визуальный отклик ладоней. Один шаг после каждого шага физики (120 Гц).
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaTransfer
{
struct Shift
{
    float Arc=.352f,Slide=0;
    bool operator==(const Shift&) const=default;
    Shift()=default;
    Shift(bool Right,float Column,bool Utug)
    {
        const bool Pull=Right==(Column>0);
        const float A=std::abs(Column),Offset=Utug ? .025f:0.f;
        const auto Stroke=[&](float From,float To)
        {
            const float T=std::clamp((A-Offset-From)/(To-From),0.f,1.f);
            return T*T*(3.f-2.f*T);
        };
        // Три подачи обода ладонями по очереди, без перекрещивания рук.
        const float First=Stroke(.16f,.70f);
        const float Next=Stroke(.70f,1.54f);
        const float Last=Stroke(1.54f,2.27f);
        Arc+=Pull ? 1.05f*First+.96f*Last-A:A-1.68f*Next;
        const auto Open=[](float T){return 4.f*T*(1.f-T);};
        Slide=Pull ? Open(First)+Open(Last):Open(Next);
    }
};

struct Frame
{
    Shift Hands[2];
    bool operator==(const Frame&) const=default;
    Frame()=default;
    Frame(float Column,bool Utug):Hands{{false,Column,Utug},{true,Column,Utug}} {}
};

struct Feed
{
    Frame Current;
    float Last=0;
    bool Partner=false;
    void Step(float Column,bool Utug)
    {
        const Frame Target(Column,Utug);
        if (Utug!=Partner)
        {
            Current=Frame(Last,Utug);
            Partner=Utug;
        }
        const Frame Previous(Last,Utug);
        for (int I=0;I<2;++I)
        {
            auto& H=Current.Hands[I];
            const auto& T=Target.Hands[I];
            // Ограничиваем путь кисти по ободу, не трогая саму колонку.
            // При резкой смене курса прерываем взмах у ближайшей точки хвата.
            const float Delta=T.Arc-H.Arc;
            // На ровном ходе сохраняем угол относительно спицы. Сглаживаем
            // только накопленное отставание после ограничения скорости.
            const float Path=T.Arc-Previous.Hands[I].Arc;
            const float Follow=std::clamp(Path*.4f+Delta*.6f,std::min(0.f,Delta),std::max(0.f,Delta));
            H.Arc=std::abs(Delta)<.0002f ? T.Arc:H.Arc+std::clamp(Follow,-.085f,.085f);
            // На неподвижном руле пальцы снова замыкаются.
            const float Moving=std::min(1.f,90.f*std::abs(Column-Last)+15.f*std::abs(Delta));
            const float Change=T.Slide*Moving-H.Slide;
            H.Slide=std::abs(Change)<.001f ? T.Slide*Moving:H.Slide+std::clamp(Change*.30f,-.085f,.12f);
        }
        Last=Column;
    }
};
}
