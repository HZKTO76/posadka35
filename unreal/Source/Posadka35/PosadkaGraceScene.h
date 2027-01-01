// №85. Пентхаус, фон и части магнитофона. У Гоши прежняя одежда
// из №83, та же рука с перстнем. Положение ног не зависит от дыхания.
#pragma once
#include "PosadkaGraceCraft.h"

namespace PosadkaGrace
{
inline PosadkaStory::Handset::Mesh Part(int I)
{
    switch (I)
    {
    case Suite:return Interior::Apartment();
    case City:return Interior::Skyline();
    case Gallery:return Interior::Terrace();
    case Table:return Interior::Desk();
    case Lamps:return Interior::Lighting();
    case Host:
    {
        auto M=PosadkaWharf::Decor::Visitor();
        // Глубокая тень под козырьком. Виски и край шеи ловят свет окна.
        for (auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            const double Shade=std::clamp((Z-155.)/11.,0.,1.)*
                std::clamp((172.-Z)/2.,0.,1.)*std::clamp((244.-X)/5.,0.,1.)*
                std::clamp((10.-std::abs(Y-130.))/3.,0.,1.);
            for (int C=0;C<3;++C)
                V.Color[C]=std::uint8_t(.5+V.Color[C]*(1.-.87*Shade));
        }
        return M;
    }
    case Deck:return Interior::Machine();
    case Supply:case Takeup:return Interior::Spool(I==Takeup);
    case Keycap:return PosadkaPrice::Desk::Key();
    default:return {};
    }
}
}
