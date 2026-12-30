// Положение языка в полости рта Каспера. Применяется при чтении P35H,
// включая уже подготовленные комплекты и позы. Размеры в метрах.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaKasper
{
inline bool FitTongue(PosadkaRig::Model& Model)
{
    auto& Part=Model.Parts[PosadkaRig::Teeth];
    // KasperBake.mouth упаковывает зубные дуги, затем язык, после
    // них в этой секции идут цепочка, молния или браслет костюма.
    constexpr int First=4712,End=4976;
    constexpr size_t Start=3*7120,Stop=Start+3*448;
    if (Part.Rest.size()<End || Part.Index.size()<Stop) return false;
    const auto Tip=Part.Rest[First].P,Root=Part.Rest[End-1].P;
    // У серой футболки весь рот ниже на 4,45 мм. Две опоры защищают
    // также от повторного применения и от другой разметки рта.
    const float Mid=Tip.Y+.00448f;
    if (std::abs(Tip.X+.00055f)>.00001f || std::abs(Tip.Z-.14758f)>.00001f ||
        std::abs(Root.X-.00318f)>.00001f || std::abs(Root.Z-.08819f)>.00001f ||
        std::abs(Root.Y-Mid-.00936f)>.00001f || std::abs(Mid-1.602f)>.003f) return false;
    for (size_t I=0;I<Part.Index.size();++I)
    {
        const int Id=Part.Index[I];
        if ((Id>=First && Id<End)!=(I>=Start && I<Stop)) return false;
    }
    for (int I=First;I<End;++I)
    {
        auto& V=Part.Rest[I];
        auto& P=V.P;
        // Опускаем спинку под нёбо, сужаем у моляров, приподнимаем
        // кончик за нижними резцами. Оставляем место ходу челюсти.
        const float A=std::clamp((P.Z-.091f)/.043f,0.f,1.f);
        const float B=std::clamp((P.Z-.107f)/.040f,0.f,1.f);
        constexpr float Width=.74f,Height=.90f;
        P.X*=Width;
        P.Y=Mid+Height*(P.Y-Mid)-.005f+.0065f*A*A*(3-2*A);
        P.Z-=.003f*B*B*(3-2*B);

        // Базис той же деформации. У треугольной матрицы dZ/dz >= 0,8875.
        const float Slope=(.0065f/.043f)*6*A*(1-A);
        const float Depth=1-(.003f/.040f)*6*B*(1-B);
        const auto N=V.N,T=V.T;
        V.N=PosadkaRig::Vec{N.X/Width,N.Y/Height,(N.Z-N.Y*Slope/Height)/Depth}.Unit();
        V.T=PosadkaRig::Vec{Width*T.X,Height*T.Y+Slope*T.Z,Depth*T.Z}.Unit();
    }
    return true;
}
}
