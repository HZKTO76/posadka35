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

// Старая штамповка седана частично перекрывала стекло. Узнаём
// именно её развёртку, оставляя сечение трубчатого усилителя и торец крыши.
inline bool SedanPost(const FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    const double U=10.*V.UV[0],T=16.*V.UV[1];
    return X< -77. && X> -144. && Z>94. && Z<134.5 && std::abs(Y)>52. && std::abs(Y)<74. &&
        std::abs(U-std::round(U))<.0001 && std::abs(T-std::round(T))<.0001;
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

inline bool RearWindow(const FVertex& V)
{
    return V.Position[0]<-68.f && V.Normal[0]<-.3f && std::abs(V.Normal[1])<.5f;
}

// Сечения по кромке уплотнителя, от крыши к замку. Промежуточные
// образующие задают поперечную кривизну одного листа от центра к краям.
inline void Screen(FRefinedSection& Glass,FRefinedSection& Trim)
{
    constexpr V3 Half[7][6]={
        {{-99.84,55.24,132.64},{-93.23,45.22,133.05},{-89.06,34.18,133.08},{-89.56,22.78,133.07},{-89.86,11.39,133.06},{-89.96,0.,133.06}},
        {{-107.,57.74,127.11},{-103.19,47.32,127.35},{-98.78,35.83,127.36},{-99.34,23.89,127.35},{-99.64,11.94,127.34},{-99.74,0.,127.34}},
        {{-114.60,60.23,122.66},{-112.20,49.49,122.42},{-108.57,37.48,122.15},{-109.23,24.99,122.14},{-109.53,12.49,122.13},{-109.63,0.,122.13}},
        {{-121.98,62.61,118.57},{-120.47,51.61,117.72},{-118.16,39.13,117.03},{-118.90,26.09,117.02},{-119.22,13.05,117.02},{-119.32,0.,117.01}},
        {{-128.94,64.94,113.97},{-128.33,53.66,112.74},{-127.59,40.80,111.98},{-128.36,27.19,111.97},{-128.69,13.60,111.97},{-128.79,0.,111.97}},
        {{-135.66,67.25,108.07},{-136.16,55.61,107.22},{-136.86,42.47,107.00},{-137.59,28.30,107.01},{-137.92,14.15,107.01},{-138.02,0.,107.01}},
        {{-144.36,69.50,102.56},{-145.29,57.42,102.07},{-146.11,44.11,102.07},{-146.73,29.40,102.08},{-147.04,14.70,102.09},{-147.14,0.,102.09}}
    };
    HeatedGlass::Sheet Pane;
    for (int J=0;J<=6;++J) for (int I=0;I<=10;++I)
    {
        auto P=Half[J][std::min(I,10-I)];
        if (I>5) P.Y=-P.Y;
        Pane.Nodes[J][I]=Form(P);
    }
    Vintage::Grid(Glass,50,30,[&](double U,double V)
    {
        const auto P=Pane.Sample(U,V);
        return FVertex{{float(P.X),float(P.Y),float(P.Z)},{},{float(2.+U),float(V)},{1,1,1,255}};
    },true);
    Pane.Dress(Trim,true,2002);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (!TwelveRear::Apply(Panel,Parts,Storage)) return false;
    if (Panel>0 && Panel<10) return true;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        auto& M=Storage[I];
        if (Panel<=0 && Parts[I].Material==21 && !Vintage::Remove(M,SedanPost)) return false;
        if (Panel<=0 && Parts[I].Material==2 && !Vintage::Remove(M,RearWindow)) return false;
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
        for (auto I:{Skin,Trim})
        {
            TorpBody::FinishFaces(Storage[I],1.e-8);
            Parts[I]=Storage[I].View(Parts[I].Material);
        }
    }
    if (Panel!=14 && Panel!=-1) return true;
    const auto Glass=Slot(2),Light=Slot(4);
    Screen(Storage[Glass],Storage[Trim]);
    if (!TwelveSpoiler::Build(Storage[Skin],Storage[Trim],Storage[Light])) return false;
    for (auto I:{Glass,Trim,Light})
    {
        TorpBody::FinishFaces(Storage[I],1.e-8);
        Parts[I]=Storage[I].View(Parts[I].Material);
    }
    return true;
}
}
