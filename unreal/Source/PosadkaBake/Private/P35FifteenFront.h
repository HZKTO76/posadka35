// ВАЗ-2115. Крылья и щиток передка у седана свои. Блок-фары,
// рамка радиатора и их точки крепления общие с пятидверной 2114.
#pragma once
#include "P35FifteenBody.h"
#include "P35Sputniki.h"
#include "P35TorpGrille.h"

namespace PosadkaBake::FifteenFront
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Match;
using Vintage::Grid;
using Vintage::Point;
using TorpGrille::Vertex;

// Шаги UV исходной сетки кузова после деления граней. По положению
// отличить капот от полочки крыла нельзя, они имеют общую кромку.
inline bool Pitch(float A,int N) { return std::abs(A*N-std::round(A*N))<.00025; }
inline bool Bonnet(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    return X>80. && std::abs(Y)<72. && Z>63. && V.UV[0]>.0714f && V.UV[0]<.9286f &&
        Pitch(V.UV[0],224) && Pitch(V.UV[1],72);
}
inline bool Apron(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    return X>185. && std::abs(Y)<66.3 && Z<72. && V.UV[0]<.079f && Pitch(V.UV[1],56);
}
inline bool Under(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    return X>99. && std::abs(Y)<69. && Z>67. && Z<96. &&
        (Match(V,.59,.36) || Match(V,.53,.41) || Match(V,.49,.53) || Match(V,.38,.51));
}
inline bool Original(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X<188. || std::abs(Y)>68. || Z<54. || Z>70.5) return false;
    return Match(V,.35,0.) || Match(V,.55,.03) || Match(V,.46,.02) ||
        Match(V,.27,.64) || Match(V,.25,.86) || Match(V,.23,.88) ||
        Match(V,.21,.15) || Match(V,.19,.92) || Match(V,.19,.35) ||
        Match(V,.18,.83) || Match(V,.34,.27) || Match(V,.22,.69) || Match(V,.20,.34);
}
inline FVertex Sheet(V3 P,double U,double V)
{
    return {{float(P.X),float(P.Y),float(P.Z)},{},{float(U),float(V)},{255,255,255,255}};
}

struct Hood
{
    static constexpr int W=128,H=36;
    V3 Edge[H+1]{};
    bool Read(const FRefinedSection& M)
    {
        for (const auto& V:M.Vertices)
        {
            if (std::abs(V.UV[0]-1./14.)>.00001 || !Bonnet(V)) continue;
            const int J=int(std::lround(V.UV[1]*H));
            if (J>=0 && J<=H) Edge[J]=Point(V);
        }
        if (!Edge[0].X || !Edge[H].X) return false;
        for (int J=1;J<H;++J) if (!Edge[J].X)
        {
            int K=J+1;
            while (!Edge[K].X) ++K;
            const auto A=Edge[J-1],B=Edge[K];
            const double Q=1./(K-J+1);
            Edge[J]={std::lerp(A.X,B.X,Q),std::lerp(A.Y,B.Y,Q),std::lerp(A.Z,B.Z,Q)};
        }
        return true;
    }

    // Горизонтальная кромка над радиатором, скругление у внутреннего
    // угла отражателя, пологий скос к поворотнику и полка крыла.
    V3 At(double U,int J) const
    {
        constexpr double Y0[]={0,16,24,27,29,31,33.8,36.7,39.6,44,49,54,59,63,66,69.5};
        constexpr double X0[]={208.54,208.22,207.87,207.72,207.56,207.27,206.72,206.10,
            205.5,204.76,203.6,202.24,200.33,198.94,198.35,198.50};
        constexpr double Z0[]={64.48,64.41,64.36,64.38,64.55,66.47,69.32,70.95,
            71.7,72.15,72.11,71.52,70.82,70.48,70.06,69.80};
        const double A=std::abs(2.*U-1.),Y=Edge[0].Y*A;
        const double X=Sputniki::Spline(Y,Y0,[&](auto K){return X0[K];});
        const double Z=Sputniki::Spline(Y,Y0,[&](auto K){return Z0[K];});
        const auto B=Edge[J];
        const double Front=std::pow(std::clamp((B.X-124.)/(Edge[0].X-124.),0.,1.),4.);
        const double Back=(1.-Step(91.,142.,B.X))*(1.-Step(45.,67.5,B.Y*A));
        const double Crown=2.08*(1.-A*A);
        // Только отворот у самого радиатора огибает внутренние углы
        // отражателей. Выше него лист имеет единую поперечную кривизну.
        const double Fold=1.-std::exp(-.31*std::max(0.,Edge[0].X-B.X));
        const double Round=std::lerp(Z,70.28-.00053*Y*Y,Fold*(1.-Step(26.,44.,Y)));
        const double Ridge=.35*std::exp(-std::pow((Y-49.4)/2.7,2.))*Step(94.,118.,B.X)*(1.-Front);
        return {B.X+(X-Edge[0].X)*Front+10.10*Back,
            (2.*U-1.)*(B.Y-.125),B.Z+Crown+(Round-Edge[0].Z-Crown)*Front+Ridge};
    }
    double FaceX(double Y,double Z) const
    {
        auto Row=[&](int J)
        {
            const double F=std::clamp(.5+Y/(2.*(Edge[J].Y-.125)),0.,1.);
            const auto I=std::min(W-1,int(F*W));
            const auto A=At(double(I)/W,J),B=At(double(I+1)/W,J);
            return V3{std::lerp(A.X,B.X,F*W-I),Y,std::lerp(A.Z,B.Z,F*W-I)};
        };
        auto A=Row(0);
        for (int J=1;J<=H;++J)
        {
            const auto B=Row(J);
            if (B.Z>=Z) return std::lerp(A.X,B.X,(Z-A.Z)/(B.Z-A.Z));
            A=B;
        }
        return A.X;
    }

    bool Build(FRefinedSection& Paint,FRefinedSection& Trim) const
    {
        Grid(Paint,W,H,[&](double U,double V)
        {
            return Sheet(At(U,int(std::lround(H*V))),1.-U,V);
        });
        Grid(Paint,W,3,[&](double U,double V)
        {
            auto P=At(U,0);
            P.X-=.03*V+.64*V*V;
            P.Z-=.26*std::sin(2.6*V);
            return Sheet(P,1.-U,0.);
        },true);
        // Загиб отбортовки и чёрный уплотнитель в зазоре с крылом.
        for (int S:{-1,1}) Grid(Trim,4,H,[&](double U,double V)
        {
            auto P=At(S>0 ? 1. : 0.,int(std::lround(H*V)));
            return Vertex(P.X,P.Y+S*.34*U,P.Z-.06-.31*std::sin(U*std::numbers::pi),
                TorpOptics::Seal);
        },S<0);
        Grid(Trim,48,H,[&](double U,double V)
        {
            auto P=At(U,int(std::lround(H*V)));
            return Vertex(P.X-1.17,P.Y*.988,P.Z-1.54,TorpOptics::Case);
        },true);
        const auto Start=Trim.Vertices.size();
        TorpGrille::Crest(Trim);
        // Переносим профиль эмблемы вдоль фактического склона капота.
        const auto Anchor=Point(TorpGrille::Badge(0.,0.,0.,TorpGrille::Blue));
        for (auto K=Start;K<Trim.Vertices.size();++K)
            if (!Vintage::Transform(Trim.Vertices[K],[&](V3 P)
            {
                const double D=P.Z-Anchor.Z;
                const auto Seat=Point(TorpGrille::Badge(P.Y,D/.69,0.,TorpGrille::Blue));
                const double Z=69.36+D;
                return V3{FaceX(P.Y,Z)+P.X-Seat.X,P.Y,Z};
            })) return false;
        return true;
    }
};

// Неподвижный фартук. Нижняя кромка уходит в полку бампера, по бокам
// кромка поднимается к указателям поворота.
inline void Support(FRefinedSection& Paint,FRefinedSection& Trim)
{
    Grid(Paint,108,8,[](double U,double V)
    {
        const double Y=(2.*U-1.)*65.98,A=std::abs(Y);
        const double X=209.24-.00151*Y*Y-.68*Step(37.,64.,A);
        const double Z=55.39-.24*Step(28.,42.,A)+2.6*Step(60.,68.,A);
        return Sheet({X+.23*std::sin(3.2*V)-.55*V*V,Y,std::lerp(51.84,Z,V)},U,V);
    });
    Grid(Paint,50,5,[](double U,double V)
    {
        const double Y=(2.*U-1.)*(29.08+V*1.62);
        return Sheet({207.53-.64*V-.00125*Y*Y,Y,61.96+V*2.68},U,V);
    });
    Grid(Trim,48,9,[](double U,double V)
    {
        const double Y=(2.*U-1.)*68.8;
        return Vertex(198.32-.00253*Y*Y,Y,50.87+V*20.5,TorpGrille::Dark);
    });
}

// Два листа крыла по-разному разбиты в углу над указателем поворота.
// Совмещаем пять граничных точек, оставляя у капота фальц шириной 1,25 мм.
inline bool JoinWing(FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X<188. || X>200. || Z<69. || Z>71. || std::abs(Y)<68.) return false;
    constexpr V3 Top[]={{198.49,69.50,69.80},{196.61,70.71,69.49},{194.85,71.85,69.34},
        {192.07,72.66,69.91},{189.53,73.59,70.60}};
    constexpr V3 Wall[]={{199.46,68.66,70.30},{197.54,70.29,69.45},{195.33,71.61,69.34},
        {192.93,72.78,69.46},{190.55,73.84,69.94}};
    constexpr V3 Seam[]={{198.49,69.50,69.80},{196.98,70.55,69.66},{195.04,71.65,69.63},
        {192.45,72.76,69.96},{189.53,73.59,70.60}};
    for (unsigned I=0;I<std::size(Seam);++I)
    {
        const auto Near=[&](V3 P){return std::hypot(X-P.X,std::abs(Y)-P.Y,Z-P.Z)<.04;};
        if (!Near(Top[I]) && !Near(Wall[I])) continue;
        V.Position[0]=float(Seam[I].X);
        V.Position[1]=float(std::copysign(Seam[I].Y,Y));
        V.Position[2]=float(Seam[I].Z);
        return true;
    }
    return false;
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel< -1 || Panel>14 || Parts.size()!=Storage.size()) return false;
    if ((Panel>1 && Panel<5) || Panel>9) return true;
    const auto Find=[&](unsigned Mat)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Mat) return &Storage[I];
        return nullptr;
    };
    auto* Trim=Find(1);
    auto* Paint=Find(21);
    auto* Lens=Find(5);
    auto* Light=Find(3);
    if (!Trim || ((Panel<=1 || Panel>=8) && !Paint)) return false;
    if (Panel<0 || Panel==8 || Panel==9)
    {
        for (auto& V:Paint->Vertices)
        {
            const auto [X,Y,Z]=Point(V);
            if (std::abs(Y)<65.2 || X<188. || Z<53. || Z>71. || Bonnet(V) || Apron(V)) continue;
            if (JoinWing(V)) continue;
            if (!Vintage::Transform(V,[](V3 P)
            {
                const double A=std::abs(P.Y);
                const double W=Step(191.,198.,P.X)*Step(53.,58.,P.Z)*(1.-Step(66.,70.,P.Z));
                const double Lip=Step(65.2,65.94,A)*(1.-Step(66.1,72.,A));
                P.Y+=std::copysign(.86*Lip*W,P.Y);
                P.X-=.83*Lip*W;
                return P;
            })) return false;
        }
    }
    if (Panel<=0)
    {
        if (!Vintage::Remove(*Paint,Apron)) return false;
        Vintage::Remove(*Trim,Original);
    }
    if (Panel<0 || Panel==1)
    {
        Hood Skin;
        if (!Skin.Read(*Paint) || !Vintage::Remove(*Paint,Bonnet)) return false;
        Vintage::Remove(*Trim,Under);
        if (!Skin.Build(*Paint,*Trim)) return false;
    }
    if (Panel<=0) Support(*Paint,*Trim);
    if (Panel<0 || (Panel>=5 && Panel<=7))
    {
        const bool Lamps=Panel!=7;
        if (Lamps && (!Lens || !Light)) return false;
        if (Panel>0) *Trim={};
        if (Lamps)
        {
            *Light={};
            if (Panel>0) *Lens={};
            else if (!Vintage::Remove(*Lens,[](const FVertex& V){return V.Position[0]>188.f;})) return false;
        }
        const auto Begin=Trim->Vertices.size(),Glass=Lamps ? Lens->Vertices.size() : 0;
        if (Panel<0 || Panel==7) TorpGrille::Intake(*Trim);
        if (Lamps)
            for (int S:{-1,1}) if (Panel<0 || Panel==(S<0 ? 5 : 6))
                TorpOptics::Unit{S,*Trim,*Light,*Lens}.Build();
        const auto Mount=[](FRefinedSection& M,std::size_t Start)
        {
            for (auto K=Start;K<M.Vertices.size();++K)
                if (!Vintage::Transform(M.Vertices[K],TorpBody::Form)) return false;
            return true;
        };
        if (!Mount(*Trim,Begin) || (Lamps && (!Mount(*Lens,Glass) || !Mount(*Light,0)))) return false;
    }
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
