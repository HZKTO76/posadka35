// Задние окна 2108/09, 21099 и 2114 в окончательных сечениях кузова.
// Крышка хетчбэка несёт стекло, обогрев и очиститель одной группой.
#pragma once
#include "P35HeatedGlass.h"
#include "P35SedanDeck.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::SamaraGlazing
{
using Coachwork::V3;

inline V3 Sedan(double U,double V)
{
    const double T=1.-2.*U,Q=T*T;
    const double Width=55.49+13.93*V+.94*V*(1.-V);
    const double Bow=std::lerp(2.12,2.78,V);
    return {-104.02-42.37*V-2.65*V*(1.-V)+Q*Bow,T*Width,
            132.36-33.47*V+2.06*V*(1.-V)-Q*Q*(.53+1.25*V*V)};
}
inline V3 Hatch(double U,double V)
{
    const double T=1.-2.*U,Q=T*T;
    const double X=-109.51-70.49*V-6.45*V*(1.-V);
    const double Width=55.03+15.94*V-2.84*V*V*(1.-V);
    return {X+Q*(2.16-1.76*V),T*Width,133.18-37.50*V+1.85*V*(1.-V)-.28*Q*Q};
}

// У 2114 край пятой двери проходит внутри водостока на стойках.
// Наружную кромку заворачивает уплотнитель, а само стекло уже проёма.
inline V3 TorpPane(double U,double V)
{
    const double T=1.-2.*U,Q=T*T,B=std::lerp(.032,.942,V);
    return {-124.53-47.53*B-1.62*B*(1.-B)+(1.43+3.33*B)*Q,
        T*(51.87+13.08*B),132.82-34.76*B-.23*Q+.16*B*(1.-B)};
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    const bool Lift=Id!=13;
    if (!Lift && (Panel==-1 || Panel==14))
    {
        for (std::size_t I=0;I<Parts.size();++I) if (Parts[I].Material==21)
        {
            SedanDeck::Joint{false}.Fold(Storage[I]);
            Parts[I]=Storage[I].View(21);
        }
    }
    if (Panel!=-1 && Panel!=(Lift ? 14 : 0)) return true;
    auto Glass=Parts.size(),Trim=Glass;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (Parts[K].Material==2) Glass=K;
        if (Parts[K].Material==1) Trim=K;
    }
    if (Glass==Parts.size() || Trim==Parts.size()) return false;
    auto& Pane=Storage[Glass];
    auto& M=Storage[Trim];
    if (!Vintage::Remove(Pane,[](const FVertex& V)
    {
        return V.Position[0]<-86.f && V.Normal[0]<-.25f && std::abs(V.Normal[1])<.55f;
    })) return false;
    HeatedGlass::Sheet Sheet;
    const bool Torp=Id==PosadkaLineup::Torp;
    Sheet.Surface=Torp ? TorpPane : Lift ? Hatch : Sedan;
    Vintage::Grid(Pane,60,36,[&](double U,double V)
    {
        const auto P=Sheet.Sample(U,V);
        return FVertex{{float(P.X),float(P.Y),float(P.Z)},{},{float(2.+U),float(V)},{1,1,1,255}};
    },true);
    Sheet.Dress(M,Lift,PosadkaLineup::Year[Id]);
    // Наружный буртик и закрытый отбортованный паз вокруг стекла.
    constexpr HeatedGlass::Finish Rubber{0x050607,.51f,.02f};
    struct Lip {double Offset,Height;};
    constexpr Lip Profile[]={{-2.42,-1.38},{-1.45,-.25},{-.93,.31},{-.13,.49},{.74,.39},{1.09,.13}};
    for (int I=0;I<4;++I)
        Vintage::Grid(M,I%2 ? 36 : 60,5,[&](double U,double V)
        {
            const auto R=Profile[std::lround(5.*V)];
            const double W=Torp && R.Offset<0. ? 1.97*R.Offset : R.Offset;
            const double X=W/(Torp ? 118. : 132.),Y=W/(Torp ? 54. : Lift ? 80. : 54.);
            const double S=std::lerp(X,1.-X,U),T=std::lerp(Y,1.-Y,U);
            return Sheet.At(I==0 ? S : I==1 ? 1.-X : I==2 ? 1.-S : X,
                            I==0 ? Y : I==1 ? T : I==2 ? 1.-Y : 1.-T,R.Height,Rubber);
        },true);
    if (!Lift) SedanDeck::Joint{false}.Drain(M);
    Parts[Glass]=Pane.View(2);
    Parts[Trim]=M.View(1);
    return true;
}
}
