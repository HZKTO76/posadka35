// Параметры первого кадра и возврата к общему виду в мастерской.
#pragma once
#include "PosadkaLineup.h"
#include "PosadkaOrbit.h"

namespace PosadkaOrbit
{
inline void SetVehicle(Camera& Rig,int Variant,bool Snap=false)
{
    if (Variant<=0 || Variant>=PosadkaLineup::Count)
    {
        // «Сарай» сохраняет авторскую композицию и все планы из каталога.
        Rig.SetBody({2.08,.83,.70},1.,Overview,Snap);
        return;
    }
    const auto Parked=PosadkaLineup::Layout(Variant).Parked;
    const Vec Half=Vec{Parked.X,Parked.Y,Parked.Z}*.01;
    const double V=std::tan(17.*Pi/180.);
    // На полном профиле до борта остаётся не меньше одной половины
    // длины на 84% кадра. У высокого кузова ограничивает ближайший угол.
    const double Profile=Half.Y+Half.X/(V*16./9.*.84);
    const double Corner=std::hypot(Half.X,Half.Y)+Half.Z/(V*.78);
    auto Plan=Overview;
    Plan.Dist=std::max(Profile,Corner);
    Plan.T.Y=Half.Z;
    Rig.SetBody(Half,PosadkaLineup::WheelScale(Variant),Plan,Snap);
}
}
