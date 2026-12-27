// ВАЗ-2114. Две задние блок-фары на каркасе кузова, вне пятой двери.
// Размеры в см после Coachwork::ShapeBody и до общего подгона габаритов.
#pragma once
#include "P35Sputniki.h"

namespace PosadkaBake::TorpTail
{
using Sputniki::RearLamp;
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;

// Внутренняя грань остаётся у разъёма двери. Наружная грань с указателем
// огибает угол крыла. Общая деформация рассеивателя сохраняет исходные UV.
inline V3 Wrap(V3 P)
{
    const double D=std::abs(P.Y)-34.6;
    const double Bend=std::max(0.,(D-24.)/9.7);
    P.X+=1.26*Coachwork::Step(0.,25.,D)+2.46*Bend*Bend*Bend*Bend;
    P.Y+=(P.Y>0. ? 1. : -1.)*.31*D;
    return P;
}

inline void Housing(const RearLamp& Lamp,FRefinedSection& Trim)
{
    const bool Flip=Lamp.Points[0][0].Y>0.;
    // Чёрный лоток закрывает промежутки между чашами отражателей.
    Vintage::Grid(Trim,20,16,[&](double U,double V)
    {
        return Lamp.Behind(U,V,1.06,Sputniki::Dark);
    },Flip);
    // Непрерывный бортик с двумя скруглениями, полкой под резиновую
    // прокладку и скошенным фланцем, входящим под металл на углу крыла.
    constexpr double Width[]={0.,.12,.42,.58,.63,.63,.52,-.48};
    constexpr double Depth[]={0.,-.095,-.095,.03,.24,.68,.91,5.9};
    constexpr Finish Edge{0x09090b,.28f,.13f};
    for (int K=0;K<4;++K)
    {
        Vintage::Grid(Trim,K%2 ? 16 : 20,7,[&](double T,double R)
        {
            const int I=int(std::lround(R*7.));
            const double U[]={T,1.,1.-T,0.},V[]={0.,T,1.,1.-T};
            auto P=Lamp.Behind(U[K],V[K],Depth[I],I<4 ? Edge : Sputniki::Rubber);
            P.Position[1]+=float((Flip ? 1. : -1.)*Width[I]*(2.*U[K]-1.));
            P.Position[2]+=float(Width[I]*(2.*V[K]-1.));
            return P;
        },!Flip);
    }
}

// Янтарное окно на всю высоту. У верхней и нижней частей отражателя
// свои пояса призм, посередине виден прямоугольный экран перед лампой.
inline void Indicator(const RearLamp& Lamp,FRefinedSection& Trim)
{
    Vintage::Grid(Trim,22,32,[&](double U,double V)
    {
        const double X=2.*U-1.,Z=2.*V-1.;
        const int I=int(std::lround(22.*U)),J=int(std::lround(32.*V));
        const double Border=Coachwork::Step(0.,.14,1.-std::max(std::abs(X),std::abs(Z)));
        const double Screen=1.-Coachwork::Step(.25,.47,std::max(std::abs(X),1.5*std::abs(Z)));
        const double Flute=.05*(I%2)+.044*(J%2)+.025*((I+2*J)%3);
        const double Bowl=(1.-X*X)*(1.-Z*Z);
        const double Line=std::exp(-42.*std::pow(X*X+Z*Z-.57,2));
        const double D=.19+.46*Bowl+.87*Flute-.16*Screen-.09*Line;
        const double Gain=(.85+.27*Bowl+.22*Line-2.8*Flute-.45*Screen)*(.44+.56*Border);
        return Lamp.Behind(std::lerp(.782,.988,U),std::lerp(.022,.978,V),D,
                           {0xff5c03,.17f,.12f},Gain);
    },Lamp.Points[0][0].Y>0.);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=0 && Panel!=-1) return true;
    if (Parts.size()!=Storage.size()) return false;
    std::size_t M=Parts.size(),L=M,G=M;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Parts[I].Material==1) M=I;
        if (Parts[I].Material==4) L=I;
        if (Parts[I].Material==5) G=I;
    }
    if (M==Parts.size() || L==Parts.size() || G==Parts.size()) return false;
    auto& Trim=Storage[M];
    auto& Lit=Storage[L];
    auto& Glass=Storage[G];
    // В цельном автомобиле MI_5 содержит также передние фары.
    for (auto& V:Glass.Vertices)
        if (V.Position[0]<-177.f && std::abs(V.Position[1])>28.f &&
            !Vintage::Transform(V,Wrap)) return false;
    Vintage::Remove(Trim,[](const FVertex& V)
    {
        using Coachwork::FrontTrim::Match;
        const auto [X,Y,Z]=Vintage::Point(V);
        return X< -178. && std::abs(Y)>29. && Z>62. && Z<86. &&
            (Match(V,.59,.04) || Match(V,.21,.23) || Match(V,.23,.44) ||
             Match(V,.27,.22) || Match(V,.20,.34));
    });
    Lit={};
    for (int S:{-1,1})
    {
        RearLamp Lamp;
        if (!Lamp.Read(S,Glass)) return false;
        Housing(Lamp,Trim);
        Lamp.Seal(Trim);
        using Cell=RearLamp::Cell;
        Lamp.Block(Lit, Cell::Fog,    .008,.245,.014,.986,{0xa50304,.17f,0.f});
        Lamp.Block(Trim,Cell::Reverse,.245,.576,.014,.45, {0xc1c9ce,.18f,.59f});
        Lamp.Block(Trim,Cell::Reflex, .245,.576,.45,.986, {0xc60304,.18f,.14f});
        Lamp.Block(Lit, Cell::Brake,  .576,.778,.014,.986,{0xe10603,.17f,0.f});
        Indicator(Lamp,Trim);
    }
    Parts[M]=Trim.View(1);
    Parts[L]=Lit.View(4);
    Parts[G]=Glass.View(5);
    return true;
}
}
