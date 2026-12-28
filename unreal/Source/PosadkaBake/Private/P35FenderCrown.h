// Переход от вальцовки колёсной арки к поясу кузова. Один профиль для
// крыла, смежной панели и накладок, в сантиметрах относительно оси колеса.
#pragma once
#include "P35Coachwork.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::FenderCrown
{
struct Wing
{
    double Axle,Height,Outer,Inside; // ось, высота гребня, длины схода к фонарю и двери
    double Top,Fall,Depth,Width;   // уровень стекла, спад к подкрылку, вылет, габарит
    double Seam=0.;                // край полки уплотнителя капота
};

inline Wing Profile(int Id,bool Front)
{
    using namespace PosadkaLineup;
    const auto& Base=Coachwork::Profiles[Cars[Id].Source];
    const double X=CustomHubs(Id) ? Hub(Front ? 0 : 2,Id).X : Front ? Base.FrontHub : -Base.RearHub;
    // У короткой кормы Matiz и Tico возврат к фонарю заметно круче.
    // На классике оставляем прямой пояс. У внедорожников арка выше.
    if (Offroad(Id)) return {X,Front ? 88. : 90.,56.,69.,109.,32.,Front ? .93 : 1.07,84.};
    if (Id==PosadkaLineup::Matiz) return {X,Front ? 73. : 75.,Front ? 36. : 17.,49.,93.,26.,1.04,74.75};
    if (Id==PosadkaLineup::Tico) return {X,Front ? 67. : 69.,Front ? 47. : 27.,48.,86.,24.,.74,70.5};
    if (Id==PosadkaLineup::Lanos) return {X,Front ? 73. : 77.,Front ? 50. : 35.,58.,91.,26.,1.19,83.9};
    if (Id==PosadkaLineup::Kalina) return {X,Front ? 75. : 82.,Front ? 43. : 53.,61.,95.,Front ? 26. : 13.,Front ? 1.29 : 1.12,83.8};
    if (TenFamily(Id) || Id==6 || Id==19)
    {
        const double Drop=Id==19 ? 3. : 0.;
        // На коротком свесе 2112 пятно не доходит до загиба заднего бампера.
        const double Fall=Id==PosadkaLineup::Twelve && !Front ? 16. : 27.;
        return {X,(Front ? 76. : 79.)-Drop,Front ? 48. : 56.,62.,93.-Drop,Fall,
            Front ? 1.05 : 1.24,Id==6 || Id==19 ? 87.85 : 84.};
    }
    if (PosadkaLineup::Samara(Id) || Samara2(Id) || Id==8)
        return {X,Front ? 74. : 76.,Front ? 55. : 56.,59.,90.,24.,
            Samara2(Id) ? 1.12 : .91,Id==8 ? 84.8 : 82.5,
            Front && PosadkaLineup::Samara(Id) ? 73. : 0.};
    return {X,Front ? 76. : 78.,57.,57.,93.,24.,Front ? .66 : .72,
        Id==0 ? 86.25 : Id==1 || Id==PosadkaLineup::Troyka ? 83.6 : 83.2};
}

// У пятна штамповки на границе исчезают первая и вторая производные.
// Положение гребня следует за дугой арки, у двери выпрямляется.
inline double Crown(double T)
{
    const double Q=std::max(0.,1.-T*T);
    return Q*Q*Q;
}

inline double Lift(const Wing& W,double X,double Y,double Z)
{
    const double D=W.Axle>0. ? X-W.Axle : W.Axle-X;
    const double Side=std::abs(Y),Margin=W.Width-Side;
    if (D<=-W.Inside || D>=W.Outer || Z>=W.Top || Z<W.Height-W.Fall-7. ||
        Margin<=0. || Margin>=17.) return 0.;
    const double T=D/(D>0. ? W.Outer : W.Inside);
    const double Peak=W.Height-6.5*T*T;
    const double Band=Crown((Z-Peak)/(Z>Peak ? W.Top-Peak : W.Fall));
    // На участке максимальной ширины у кромки арки оставляем исходное
    // сечение. Ограничитель непрерывен и не прижимает лист к плоскости.
    const double Gap=Margin/(2.*W.Depth);
    const double Allow=Gap<1. ? Gap*Gap*(3.-2.*Gap) : 1.;
    const double Gain=Coachwork::Step(17.,8.,Margin)*Allow*Coachwork::Step(W.Seam,W.Seam+3.,Side);
    return std::copysign(W.Depth*Crown(T)*Band*Gain,Y);
}

inline void Press(FVertex& V,const Wing& W)
{
    const auto [X,Y,Z]=V.Position;
    const double Offset=Lift(W,X,Y,Z);
    if (Offset==0.) return;
    // Матрица смещения меняет только строку Y. Умножаем нормаль на
    // обратную транспонированную матрицу с точностью до общего масштаба.
    constexpr double H=.012;
    const double DX=(Lift(W,X+H,Y,Z)-Lift(W,X-H,Y,Z))/(2.*H);
    const double DY=1.+(Lift(W,X,Y+H,Z)-Lift(W,X,Y-H,Z))/(2.*H);
    const double DZ=(Lift(W,X,Y,Z+H)-Lift(W,X,Y,Z-H))/(2.*H);
    const auto [A,B,C]=V.Normal;
    const double I=DY*A-DX*B,K=DY*C-DZ*B;
    const double L=std::sqrt(I*I+B*B+K*K);
    V.Position[1]=float(Y+Offset);
    V.Normal[0]=float(I/L); V.Normal[1]=float(B/L); V.Normal[2]=float(K/L);
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<0 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size()) return false;
    if (Panel< -1 || Panel>14 || (Panel>=4 && Panel<=7)) return true;
    const auto Front=Profile(Id,true),Rear=Profile(Id,false);
    for (std::size_t J=0;J<Parts.size();++J)
    {
        const auto M=Parts[J].Material;
        if (M!=0 && M!=1 && M!=17 && (M<19 || M>23)) continue;
        for (auto& V:Storage[J].Vertices)
            Press(V,V.Position[0]>0.f ? Front : Rear);
        Parts[J]=Storage[J].View(M);
    }
    return true;
}
}
