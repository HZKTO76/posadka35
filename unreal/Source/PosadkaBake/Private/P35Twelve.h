// ВАЗ-2112, пятидверный хетчбэк. Передняя часть и пороги семейства
// 2110 сохраняются. У крыши, задних стоек и откидной двери свой профиль.
#pragma once
#include "P35Ten.h"
#include "P35HeatedGlass.h"
#include "P35TwelveRear.h"
#include "P35TwelveSpoiler.h"
#include "P35TwelveSide.h"

namespace PosadkaBake::Twelve
{
using Coachwork::V3;
using Coachwork::Step;

// У боковины нижняя точка заднего дверного проёма остаётся
// над передним краем арки. Выше она уходит вперёд вдоль рамки двери.
// За треугольным окном крыша переходит в короткую полку под спойлер.
inline double Profile(double D,double Z,double Y)
{
    if (D<136.)
    {
        const double H=std::clamp(Z-100.,0.,34.);
        const double Centre=(1.-Step(33.,57.,Y))*Step(0.,27.,H);
        const double Front=103.3-.72*H-15.*Centre;
        const double Rear=129.-1.12*H-5.*Centre;
        return D+34.*Step(Front,Rear,D);
    }
    struct Station { double X,Target,Slope; };
    constexpr Station Rail[]={{136.,170.,1.},{147.,180.,.47},
        {178.,187.,.22},{200.,193.4,.4},{211.,201.5,1.}};
    for (unsigned I=1;I<std::size(Rail);++I)
    {
        const auto& B=Rail[I];
        if (D>B.X) continue;
        const auto& A=Rail[I-1];
        const double L=B.X-A.X,U=(D-A.X)/L,V=1.-U;
        return std::lerp(A.Target,B.Target,U*U*(1.+2.*V))+L*U*V*(V*A.Slope-U*B.Slope);
    }
    return D-9.5;
}

inline V3 Form(V3 P)
{
    const double D=-P.X,H=Step(99.,134.,P.Z),Y=std::abs(P.Y);
    const double T=Step(79.,99.,P.Z);
    P.X=std::lerp(TwelveRear::Form(P).X,-Profile(D,P.Z,Y),T);
    P.Z+=H*(1.5*Step(-21.,27.,D)+3.52*Step(41.,103.,D));
    return P;
}

// Продольное скругление крыла над поясом задних фонарей.
inline void Shoulder(FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    const double D=-X,A=std::abs(Y),H=Z-77.;
    if (D<108. || D>197. || A<68. || H<0. || H>26.) return;
    auto Side=[](double U,double T)
    {
        const double End=std::max(0.,U-166.);
        return 82.03-.044*T-.0064*T*T-.00069*(U-109.)*(U-109.)-.0126*End*End;
    };
    const double Width=Side(D,H),W=.95*Step(108.,152.,D)*Step(0.,7.,H)*
        (1.-Step(19.,26.,H))*(1.-Step(181.,197.,D))*Step(68.,73.,A);
    const double S=Y>0. ? 1. : -1.;
    V.Position[1]=float(S*std::lerp(A,Width,W));
    auto& N=V.Normal;
    if (S*N[1]<.1) return;
    const V3 P{std::lerp(double(N[0]),(Side(D+.1,H)-Side(D-.1,H))*5.,W),
               std::lerp(double(N[1]),S,W),
               std::lerp(double(N[2]),(Side(D,H-.1)-Side(D,H+.1))*5.,W)};
    const double L=std::sqrt(P.Dot(P));
    N[0]=float(P.X/L); N[1]=float(P.Y/L); N[2]=float(P.Z/L);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (!TwelveRear::Apply(Panel,Parts,Storage)) return false;
    if (Panel>0 && Panel<10) return true;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        auto& M=Storage[I];
        if (Panel<=0 && Parts[I].Material==21 && !Vintage::Remove(M,TenWindow::Stamp)) return false;
        if (Panel<=0 && Parts[I].Material==2 && !Vintage::Remove(M,TenWindow::Back)) return false;
        for (auto& V:M.Vertices)
        {
            if (V.Position[0]>20.f || V.Position[2]<TwelveRear::JointZ) continue;
            if (!Vintage::Transform(V,Form)) return false;
            Shoulder(V);
        }
        TorpBody::FinishFaces(M,1.e-8);
        Parts[I]=M.View(Parts[I].Material);
    }
    auto Slot=[&](unsigned Material)
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return I;
        Storage.emplace_back();
        Parts.push_back(Storage.back().View(Material));
        return Parts.size()-1;
    };
    const auto Skin=Slot(21),Trim=Slot(1);
    if (Panel!=14)
    {
        TwelveSide::Build(Panel,Storage[Skin],Storage[Trim]);
        if (Panel<=0 && !TenWindow::Pillars(true,Storage[Skin])) return false;
        for (auto I:{Skin,Trim})
        {
            TorpBody::FinishFaces(Storage[I],1.e-8);
            Parts[I]=Storage[I].View(Parts[I].Material);
        }
    }
    if (Panel!=14 && Panel!=-1) return true;
    const auto Glass=Slot(2),Light=Slot(4);
    TenWindow::Screen(true,Storage[Glass],Storage[Trim]);
    if (!TwelveSpoiler::Build(Storage[Skin],Storage[Trim],Storage[Light])) return false;
    for (auto I:{Glass,Trim,Light})
    {
        TorpBody::FinishFaces(Storage[I],1.e-8);
        Parts[I]=Storage[I].View(Parts[I].Material);
    }
    return true;
}
}
