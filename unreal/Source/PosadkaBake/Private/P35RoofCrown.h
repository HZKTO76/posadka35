// Заключительная формовка крыши по готовым кузовным панелям, см.
// X направлен вперёд, Y поперёк кузова. Посадочная высота рамы сохранена.
#pragma once
#include "P35Coachwork.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::RoofCrown
{
struct Section
{
    double Rear,Front,Width,Top; // рабочие границы между стёклами и пазами водостоков
    double Shoulder,Longitudinal; // максимальная осадка по двум сечениям
};

inline Section Profile(int Id)
{
    // У 2104 и 2111 за посадочным пятном рейлинга движение уже нулевое.
    // У ДПС рабочая зона заканчивается до задней опоры балки маячков.
    if (Id==0) return {-179.,37.,53.5,147.15,.56,.32};
    if (PosadkaLineup::ClassicStyle(Id)) return {-97.,35.,56.,145.50,.69,.18};
    if (Id==PosadkaLineup::Eleven) return {-163.,23.,43.,142.,.39,.0};
    if (Id==PosadkaLineup::Twelve) return {-118.,22.,53.,143.5,.75,.0};
    if (Id==6 || Id==19) return {-85.,-20.,56.,Id==6 ? 146.84 : 143.84,.66,.0};
    if (Id==18) return {-146.,-33.,63.,164.,.94,.0};
    if (PosadkaLineup::Offroad(Id))
        return {Id==9 ? -169. : -144.,Id==9 ? 40. : 15.,63.,164.,.90,.57};
    if (Id==PosadkaLineup::Matiz) return {-121.,10.,41.,148.50,.42,.72};
    if (Id==PosadkaLineup::Tico) return {-144.,18.,56.,139.50,.58,.36};
    if (Id==PosadkaLineup::Lanos) return {-128.,7.,58.,143.20,.82,.28};
    if (Id==PosadkaLineup::Kalina) return {-97.,29.,56.,150.01,.62,.24};
    if (Id==PosadkaLineup::Torp) return {-119.,26.,53.,140.20,.68,.38};
    if (Id==PosadkaLineup::Fifteen) return {-89.,27.,53.,142.,.73,.0};
    if (Id==13) return {-101.,32.,53.,140.20,.70,.0};
    if (PosadkaLineup::Samara(Id)) return {-107.,28.,53.,140.20,.65,.38};
    return {-86.,23.,54.,142.,.75,.0}; // 2110, 2170
}

inline double Drop(const Section& S,double X,double Y,double Z)
{
    if (X<=S.Rear || X>=S.Front || std::abs(Y)>=S.Width || Z<=S.Top-10.) return 0.;
    const double T=2.*(X-S.Rear)/(S.Front-S.Rear)-1.;
    const double T2=T*T,U=Y/S.Width,U2=U*U;
    // Плечо в 1/2 полуширины. На кромке водосточного желоба осадка
    // и две её производные сходят к нулю. Продольная составляющая
    // гладко уходит на концах листа и не сплющивает его середину.
    const double Across=1.-U2;
    const double T4=T2*T2,End=1.-T4*T4;
    const double Shoulders=(256./27.)*U2*S.Shoulder*End;
    const double Spine=2.15*T2*S.Longitudinal;
    return (Shoulders+Spine)*End*End*Across*Across*Across*
        Coachwork::Step(S.Top-10.,S.Top-4.,Z);
}

inline void Form(FVertex& V,const Section& S)
{
    const auto [X,Y,Z]=V.Position;
    const double D=Drop(S,X,Y,Z);
    if (D==0.) return;
    // Для Z' = Z - D обратная транспонированная матрица
    // с точностью до общего множителя определяется тремя производными D.
    constexpr double H=.01;
    const double DX=(Drop(S,X+H,Y,Z)-Drop(S,X-H,Y,Z))/(2.*H);
    const double DY=(Drop(S,X,Y+H,Z)-Drop(S,X,Y-H,Z))/(2.*H);
    const double DZ=(Drop(S,X,Y,Z+H)-Drop(S,X,Y,Z-H))/(2.*H);
    const auto [A,B,C]=V.Normal;
    const double NX=A*(1.-DZ)+C*DX, NY=B*(1.-DZ)+C*DY;
    const double Inv=1./std::hypot(NX,NY,double(C));
    V.Normal[0]=float(NX*Inv);
    V.Normal[1]=float(NY*Inv);
    V.Normal[2]=float(C*Inv);
    V.Position[2]=float(Z-D);
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id<0 || Id>=PosadkaLineup::Count || Parts.size()!=Storage.size()) return false;
    if (Id==8 || (Panel!=0 && Panel!=-1)) return true; // у кабриолета остаётся рамка
    const auto S=Profile(Id);
    for (std::size_t I=0;I<Parts.size();++I)
    {
        const auto Mat=Parts[I].Material;
        if (Mat!=0 && Mat!=17 && (Mat<19 || Mat>23)) continue;
        for (auto& V:Storage[I].Vertices) Form(V,S);
        Parts[I]=Storage[I].View(Mat);
    }
    return true;
}
}
