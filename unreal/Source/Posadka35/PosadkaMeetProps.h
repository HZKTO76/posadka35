// №67. Стенд и подвеска используют один ход в миллиметрах. Координаты
// сцены в см, Z=0 — площадка. Сохранённая подвеска игрока не участвует.
#pragma once
#include "PosadkaMeetRun.h"
#include "PosadkaCabin.h"
#include "PosadkaSpotStage.h"

namespace PosadkaMeet
{
using Site=PosadkaFirst::Point;
enum Prop {Court,Console,Rule,Prize,Broken,Finger,Valve,Total};
inline constexpr Site PanelOrigin{-218.,6.,0.};
inline constexpr Site Crack{-193.,200.,0.};
inline constexpr Site Cup{-224.,-74.,102.};
inline constexpr double Lip=17.9; // Нижний загиб порога в сечении X=65 см + 4 мм базы.
inline constexpr float Stance=118.f;
inline Site Park(double Side,double X,double Y,double Z)
{
    const double A=-Side*Stance*(3.141592653589793/180.);
    return {20.+X*std::cos(A)-Y*std::sin(A),322.*Side+Y*std::cos(A)+X*std::sin(A),Z};
}
inline Site Sill(double X,double Y,double Z){return Park(-1.,X,Y,Z);}
inline PosadkaFirst::Mark Car(const Take& V,int I)
{
    if (I>=10) I=PosadkaSpot::WheelForBrake(I);
    const bool Guest=I>=5;
    const float S=Guest ? 1.f:-1.f;
    const int Corner=I%5-1;
    if (Corner<0)
        return {20.f,S*322.f,.4f-(Guest ? 0.f:.1f*float(V.DropMm())),-S*Stance};
    const auto W=PosadkaDamage::StockHub(Guest ? 1:3,Corner);
    const auto P=Park(S,W.X,W.Y,28.48);
    return {float(P.X),float(P.Y),float(P.Z),-S*Stance};
}
// У локального кузова своя база. Тормоза уже часть меша, отдельный
// узел вместо них — руль. Его привязка та же, что у SpotLocal.
inline PosadkaFirst::Mark LocalCar(const Take& V,int I,Site Mount={})
{
    const float S=PosadkaSpot::SideIndex(I) ? 1.f:-1.f;
    if (I==10 || I==14)
    {
        const auto& Base=PosadkaFleet::Cabin(0).Pivot;
        const auto& Pivot=PosadkaFleet::Cabin(I==10 ? 3:1).Pivot;
        Mount={Pivot.X-Base.X,Pivot.Y-Base.Y,Pivot.Z-Base.Z};
    }
    const auto P=Park(S,Mount.X,Mount.Y,Mount.Z);
    return {float(P.X),float(P.Y),float(P.Z-((I==0 || I==10) ? .1*V.DropMm():0.)),-S*Stance};
}
inline double Contact(const Take& V){return Lip-.1*V.DropMm();}
inline double Press(const Take& V)
{
    return V.Now==Phase::Dial ? .28*std::clamp(std::abs(V.Speed)*.085,0.,1.):0.;
}
inline bool Visible(const Take&,int I){return I>=0 && I<Total;}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Console:return PanelOrigin;
    case Valve:return {PanelOrigin.X,PanelOrigin.Y,107.7-Press(V)};
    case Prize:return Cup;
    case Broken:return Crack;
    case Rule:return Sill(65.,90.,0.);
    case Finger:return Sill(65.,90.,Contact(V));
    default:return {};
    }
}
inline double Yaw(const Take&,int I)
{
    return I==Rule || I==Finger ? Stance-90.:I==Broken ? 21.:0.;
}
inline double Pitch(const Take&,int){return 0.;}
}
