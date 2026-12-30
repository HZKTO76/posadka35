// Только P35H Утюга. Проверяем исходные опоры до смещения зубных дуг.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaOral
{
inline bool OriginalTongue(const PosadkaRig::Section& Teeth)
{
    constexpr size_t First=4712,End=4976;
    constexpr size_t Arch=7120*3,Last=Arch+448*3;
    if (Teeth.Rest.size()!=End || Teeth.Index.size()!=Last) return false;
    // Точки кончика и корня также исключают повторное применение.
    const auto Tip=Teeth.Rest[First].P,Root=Teeth.Rest.back().P;
    if (std::abs(Tip.Y-1.59039f)>.0001f || std::abs(Tip.Z-.14894f)>.0001f ||
        std::abs(Root.X-.00530f)>.0001f || std::abs(Root.Z-.08756f)>.0001f) return false;
    for (size_t I=0;I<Last;++I)
        if ((Teeth.Index[I]>=int(First))!=(I>=Arch)) return false;

    return true;
}

// Fit уже сместил дуги и язык внутрь рта.
inline void SeatTongue(PosadkaRig::Section& Teeth)
{
    for (size_t I=4712;I<4976;++I)
    {
        auto& V=Teeth.Rest[I];
        auto& P=V.P;
        // Спинка опускается под нёбо. Ширина у моляров уменьшается
        // плавно, кончик сохраняет форму и отходит за нижние резцы.
        const float A=std::clamp((P.Z-.091f)/.043f,0.f,1.f);
        const float B=std::clamp((P.Z-.107f)/.040f,0.f,1.f);
        const float Front=B*B*(3-2*B),Width=.72f+.28f*Front;
        const float Rate=6*B*(1-B)/.040f;
        const float Side=.28f*P.X*Rate,Up=(.00625f/.043f)*6*A*(1-A),Depth=1-.004f*Rate;
        P.X*=Width;
        P.Y+=-.005f+.00625f*A*A*(3-2*A);
        P.Z-=.004f*Front;

        // Преобразуем касательную через J, нормаль через J^(-T).
        // det J = Width * Depth >= .72 * .85.
        const auto N=V.N,T=V.T;
        V.N=PosadkaRig::Vec{N.X/Width,N.Y,(N.Z-Side*N.X/Width-Up*N.Y)/Depth}.Unit();
        V.T=PosadkaRig::Vec{Width*T.X+Side*T.Z,T.Y+Up*T.Z,Depth*T.Z}.Unit();
    }
}
}
