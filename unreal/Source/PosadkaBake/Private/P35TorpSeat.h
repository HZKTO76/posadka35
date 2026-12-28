// Посадочный проём заводского блока 2114 в сформированном передке, см.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::TorpSeat
{
using Coachwork::V3;
using Coachwork::Step;

inline V3 Press(V3 P,bool Inner)
{
    const auto [X,Y,Z]=P;
    const double A=std::abs(Y);
    if (Inner)
    {
        // Карман за корпусом фары. В глубине моторного отсека сводим
        // отступ к нулю, оставляя центральную перемычку на месте.
        const double Window=Step(17.,28.,A)*(1.-Step(66.,80.,A))*
            Step(40.,54.,Z)*(1.-Step(72.,82.,Z));
        P.X-=Window*Step(156.,199.,X)*(6.8+2.7*Step(41.,65.,A));
    }
    else
    {
        // Нижняя полка, верхняя отбортовка и края у крыла и решётки.
        // Сохраняем линию стыка с капотом выше окна.
        const double Rim=Step(174.,194.,X)*Step(52.,55.,Z)*(1.-Step(71.,74.,Z));
        const double Corner=Step(57.,65.,A)*(1.-Step(67.,77.,A));
        const double Bridge=Step(21.,27.,A)*(1.-Step(32.,42.,A));
        P.Y+=std::copysign(1.,Y)*Rim*(1.15*Corner-1.45*Bridge);
        P.Z-=.42*Rim*(1.-Step(56.,62.,Z))*Step(24.,31.,A)*(1.-Step(64.,72.,A));
        P.Z+=.95*Rim*Step(61.,69.,Z)*Step(28.,35.,A)*(1.-Step(50.,60.,A));
    }
    return P;
}

inline bool Fit(int Panel,unsigned Material,FVertex& V)
{
    if (Panel>0 && Panel!=4 && Panel!=8 && Panel!=9) return true;
    if (V.Position[0]<156.f || std::abs(V.Position[1])<17.f || std::abs(V.Position[1])>80.f ||
        V.Position[2]<40.f || V.Position[2]>82.f) return true;
    const bool Inner=Material==1;
    if (Inner && Panel!=4 && !Coachwork::FrontTrim::Match(V,.35,0.)) return true;
    if (!Inner && Material!=20) return true;
    return Vintage::Transform(V,[&](V3 P){return Press(P,Inner);});
}
}
