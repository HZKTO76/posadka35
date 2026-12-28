// ВАЗ-21102. Общая форма дверей, стёкол и проёмов в сантиметрах.
#pragma once
#include "P35TorpBody.h"

namespace PosadkaBake::TenBody
{
using Coachwork::V3;
using Coachwork::Step;
using Vintage::Point;
using Coachwork::FrontTrim::Match;

inline V3 Form(V3 P,bool Liner=false,bool Priora=false)
{
    const auto [X,Y,Z]=P;
    const double A=std::abs(Y);
    const double High=Step(94.,134.,Z);
    const double Face=Step(51.-High*14.,68.-High*12.,A);
    // Наружный фальц задней арки закрывает верх колеса. Сечение
    // 2110 имеет короткую почти прямую площадку между двумя дугами.
    // За кромкой остаётся полная высота колесной ниши.
    const double DX=std::abs(X+118.5);
    if (DX<32. && Z>28.08 && Z<78.)
    {
        const double R=35.7+1.76*(1.-Step(0.,25.,DX));
        const double Crown=28.08+std::sqrt(R*R-DX*DX);
        // У седана 2170 штамповка над колесом почти круглая, с более
        // высоким сводом. Ось и точки касания внизу у двух машин общие.
        const double Drop=Crown-(Priora ? 61.5-.0142*DX*DX : 52.47-.0034*DX*DX);
        const double Smooth=.5*(Drop+std::hypot(Drop,2.32))*(1.-Step(29.,32.,DX));
        // Подкрылок опускается у самого завальцованного края. Иначе
        // при ходе сжатия плечо 175/70 R13 цепляет внутреннюю обшивку.
        const double Fold=Liner ? Step(80.55,81.6,A) : Step(76.4,80.5,A);
        P.Z-=Smooth*Step(28.08,Crown,Z)*(1.-Step(Crown,78.,Z))*Fold;
    }
    // Фальц двери проходит по наклонной прямой и не пересекает
    // кант арки. Задаём его от высоты уже опущенного края крыла.
    const double Side=Step(31.,79.,Z);
    const double H=P.Z;
    const double Span=2.1+.0179*std::pow(std::clamp(H-28.,0.,34.),2.)+34.*Step(51.,85.,H);
    const double Offset=std::min(.73*Span,27.25*Step(26.,87.,H));
    const double Skirt=std::pow(std::clamp(1.-(-X-81.36)/Span,0.,1.),1.21);
    const double Radius=std::hypot(X-130.5,Z-28.08);
    const double Arch=Step(46.,63.,A)*(1.-Step(36.,51.,Radius))*
        Step(93.62,94.89,X);
    P.X+=.1*(2.*Step(-87.,95.,X)-1.);
    P.X+=Face*((4.1-7.2*High)*Step(-72.,-20.,X)*(1.-Step(-20.,62.,X))-
        Offset*Step(37.,80.,-X)*Skirt*(1.-.48*High)-
        6.5*Step(23.,91.,X)*(1.-Step(95.,146.,X))*(.55+.45*Side)*(1.-High));
    P.X=std::lerp(P.X,X+.1,Arch);
    P.X-=7.5*Step(155.,207.,X)*(1.-Arch);
    P.X+=2.9*Step(152.,203.,-X);
    P.Z-=2.84*Step(95.,144.8,Z);
    const double Mirror=Priora ? 97. : 93.75;
    P.Y=Y*(1.-.0326*Step(43.,68.,A))-std::copysign((101.4*.9674-Mirror)*Step(86.,101.4,A),Y);
    // От подоконной линии задней двери стекло приподнимается к полке.
    P.Z+=4.06*Step(-8.,94.,-X)*(1.-Step(117.,143.,-X))*Step(74.,96.,Z)*(1.-High)*Face;
    return P;
}

// Откидная клавиша в углублении и отдельный замок передней двери.
inline bool Handles(int Panel,const FRefinedSection& Paint,FRefinedSection& Trim)
{
    using namespace FactoryDetails;
    for (int S:{-1,1}) for (int K=0;K<2;++K)
    {
        if (Panel>=0 && Panel!=10+2*K+(S>0)) continue;
        const double X=K ? -93.6 : -1.2,Z=K ? 87.8 : 85.4;
        Patch Pad(Paint,S,X,Z);
        Detail D{Trim,Pad,S,X,Z};
        D.Stamp(0.,0.,7.,44,{{7.55,3.31,-.23,Rubber},{7.55,3.31,.044,Rubber},
            {7.39,3.18,.27,Rubber},{7.2,3.08,.74,Edge},{6.89,2.91,.87,Polymer},
            {6.58,2.57,.85,Polymer},{6.42,2.37,.72,Edge},{6.26,2.23,.29,Well}});
        D.Stamp(0.,.77,6.,40,{{6.23,1.5,.24,Dark},{6.13,1.45,.81,Well},
            {6.03,1.36,1.05,Edge},{5.95,1.29,1.12,Polymer}});
        if (!K) D.Cylinder(-4.65,-6.4,.04);
        if (!D.Valid) return false;
    }
    return true;
}
}
