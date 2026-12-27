// ВАЗ-2110, 2001. Две пресс-формы на общей системе координат кузова.
// По рис. 1-1 оси колёс +130,6 и −118,6, свесы 82,9 и 94,4 см.
#pragma once
#include "P35TorpBumpers.h"

namespace PosadkaBake::TenBumpers
{
using TorpBumpers::PaintPoint;
using TorpBumpers::Vertex;
using TorpBody::Finish;
using TorpBody::Grid;
using TorpBody::Step;

inline constexpr Finish Rubber{0x040506,.66f,.018f},Anthracite{0x101216,.58f,.04f},
    Low{0x010203,.87f,.01f},Lip{0x181a1c,.47f,.055f},Bright{0x888988,.22f,.64f},
    Silver{0xc1c7ca,.18f,.55f},Lens{0xd9e0de,.14f,.38f},Smoked{0x373d40,.23f,.33f};

// Радиальный профиль от верхнего загиба до нижнего подворота.
// Третья координата — вес прямоугольной либо овальной номерной площадки.
struct Ring { double Z,D,Plate; };
inline constexpr Ring Nose[]={
    {54.,10.5,0.},{53.99,8.,0.},{53.95,5.,0.},{53.89,3.5,0.},{53.71,2.2,0.},
    {53.46,1.25,0.},{52.99,.79,0.},{52.33,.46,0.},{51.4,.29,0.},
    {50.72,.16,.14},{50.11,.08,.51},{49.66,.04,.94},{49.21,0.,1.},
    {48.2,.05,1.},{47.6,.14,1.},{47.23,.32,1.},{46.71,.56,1.},
    {45.98,.67,1.},{44.,.75,1.},{41.,.86,1.},{38.5,.96,1.},
    {37.29,1.05,1.},{36.8,1.08,.83},{36.25,1.14,.31},{35.73,1.28,.02},
    {35.21,1.54,0.},{34.69,2.05,0.},{34.37,2.75,0.},{34.22,3.32,0.},
    {34.03,2.92,0.},{33.57,2.85,0.},{33.21,2.96,0.},{32.71,3.2,0.},
    {32.1,3.63,0.},{31.,4.14,0.},{29.,5.01,0.},{27.,5.61,0.},
    {25.8,6.1,0.},{25.35,6.33,0.},{24.98,6.59,0.},{24.52,6.82,0.},
    {24.13,6.88,0.},{23.75,6.74,0.},{23.36,6.53,0.},{22.77,6.48,0.},
    {22.29,6.64,0.},{21.95,7.12,0.},{21.78,8.41,0.},{21.71,10.43,0.},{21.65,12.7,0.}};
inline constexpr Ring Stern[]={
    {56.,10.55,0.},{55.99,8.,0.},{55.92,5.7,0.},{55.79,3.66,0.},
    {55.57,2.18,0.},{55.28,1.25,0.},{54.93,.86,0.},{54.15,.5,0.},
    {53.,.29,0.},{50.62,.12,0.},{48.46,0.,0.},{47.9,.02,.023},
    {47.5,.085,.11},{47.12,.15,.47},{46.64,.28,.88},{46.22,.41,1.},
    {45.4,.74,1.},{43.87,1.36,1.},{43.33,1.54,1.},{42.92,1.63,1.},
    {42.4,1.66,1.},{40.,1.72,1.},{37.,1.85,1.},{34.1,2.07,1.},
    {32.77,2.26,1.},{32.13,2.36,1.},{31.65,2.47,.94},{31.07,2.56,.45},
    {30.65,2.65,.12},{30.24,2.75,0.},{29.83,2.89,0.},{29.59,3.28,0.},
    {29.37,3.72,0.},{29.22,4.15,0.},{29.03,3.81,0.},{28.54,3.71,0.},
    {27.44,3.8,0.},{26.97,4.13,0.},{26.64,4.32,0.},{26.52,4.93,0.},
    {26.36,5.39,0.},{26.15,5.75,0.},{25.82,6.23,0.},{25.21,6.97,0.},
    {24.46,7.84,0.},{23.69,8.8,0.},{23.16,9.64,0.},{22.94,10.78,0.},
    {22.83,12.4,0.},{22.8,14.57,0.}};

inline constexpr double Cross[]={0.,1.2,1.8,2.2,2.6,3.2,4.,6.,9.,12.,15.,18.,21.,24.,25.,26.,
    27.,27.5,28.,28.5,29.,29.5,30.,30.5,31.,31.5,32.,32.5,33.,33.5,34.,34.5,35.,35.5,36.,
    37.,38.,39.,40.,41.,42.,43.,44.,45.,46.,47.,48.,48.5,49.,49.5,50.,50.5,51.,52.,53.,54.,56.,58.,60.,61.};
inline constexpr int Face=int(std::size(Cross))-1,Corner=Face+21,Wall=Corner+16,End=Wall+7;
inline constexpr int Bottom=int(std::size(Nose))-1;
static_assert(std::size(Nose)==std::size(Stern));

struct Bumper
{
    bool Front;
    int Style=0;
    bool Wagon=false;
    double Plane(double Y) const {return (Front ? 211.3 : Wagon ? 215. : 213.)-(Front ? 5.8 : 7.2)*Y*Y/3721.;}
    double FogY() const {return Style==2 ? 44. : 39.8;}
    double PlateX() const {return Front ? 213.5 : -207.85;}
    double PlateZ() const {return Front ? 43.24 : 38.89;}

    FVertex Surface(int I,int J) const
    {
        const int K=std::abs(I),S=I<0 ? -1 : 1;
        const auto R=Front ? Nose[J] : Stern[J];
        const double A=Cross[std::min(K,Face)];
        const double Q=A/61.,H=std::clamp((R.Z-21.5)/34.5,0.,1.);
        const double U=std::clamp(double(K-Corner)/(Wall-Corner),0.,1.);
        const double V=std::clamp(double(K-Face)/(Corner-Face),0.,1.)*std::numbers::pi*.5;
        const double Fold=std::clamp((K-Wall)/5.,0.,1.)*std::numbers::pi*.5;
        const double Wrap=1.-Step(.15,.92,U);
        const double LipTop=Front ? 34.22 : 29.37;
        const double Apron=(1.-Step(Front ? 22.8 : 24.,LipTop,R.Z))*Wrap;
        const double Drop=Style==2 ? 4.19 : Style==1 ? 1.75 : 0.;
        double Z=R.Z-.3*Q*Q-.64*std::sin(V)-U*(.15+2.23*(1.-H))-Drop*Apron;
        double D=R.D-(Style==2 ? 4.82 : Style==1 ? 2.55 : 0.)*Apron;
        if (Front)
        {
            const double Band=Step(28.,33.,J)*(1.-Step(37.,42.,J));
            const double Half=Style==2 ? 34.1 : 28.15;
            const double Opening=(1.-Step(Half-1.,Half+1.6,A+.038*(R.Z-29.)*(R.Z-29.)))*
                (Style==2 ? 1. : Step(1.55,3.1,A));
            const double Fog=1.-Step(Style==2 ? 5.1 : 7.94,Style==2 ? 7. : 9.7,std::abs(A-FogY()));
            D+=Band*(5.18*Opening+3.75*Fog);
        }
        else
        {
            // Обвод выпускной трубы проходит и по горизонтальной полке.
            const double Distance=std::abs(S*A-35.5);
            Z+=Apron*(3.47+Drop)*(1.-Step(2.7,6.3,Distance));
            if (Style==2) D+=5.6*Apron*(1.-Step(26.,32.,A));
        }
        const double Depth=std::lerp(D*(1.-.58*U),.77+.38*(1.-H),Step(.73,1.,U));
        const double Axis=Plane(61.)-25.;
        const double Hub=Front ? 130.6 : 118.6;
        const double Term=Hub+std::sqrt(35.48*35.48-(Z-28.08)*(Z-28.08))+.28;
        const double Turn=.83*std::sin(Fold);
        double X=K<=Face ? Plane(A)-Depth : K<=Corner ? Axis+(25.-Depth)*std::cos(V) :
            std::lerp(Axis,Term+.83,U)-Turn;
        // Погрузочная кромка универсала проходит ниже пятой двери.
        // Площадка под номер на этой машине сформована в самой двери.
        if (Wagon && !Front)
            Z-=10.25*Step(33.,56.,R.Z)*(1.-Step(55.,65.,A+7.*std::sin(V)));
        else if (K<=Face && R.Plate>0.)
        {
            const double Delta=R.Z-PlateZ();
            const double Width=Front ? 28.1-.018*Delta*Delta : 34.7-.091*Delta*Delta;
            const double Strength=R.Plate*(1.-Step(Width-.74,Width+(Front ? 4.15 : 3.36),A));
            X=std::lerp(X,Front ? 211.93 : 206.34,Strength);
        }
        const double Return=.86*(1.-std::cos(Fold))+.79*std::max(0,K-Wall-5);
        const double Y=K<=Face ? A : 61.+(23.-Depth)*std::sin(V)-Return-.28*U;
        return PaintPoint(Front ? X : -X,S*Y,Z,.5+.5*I/End,H);
    }

    void Mount(FRefinedSection& Trim,FRefinedSection* Number) const
    {
        const double Sign=Front ? 1. : -1.;
        // Литой ступенчатый профиль, шероховатый бортик и плоскость
        // самой таблички. Развёртка переднего и заднего номеров зеркальна.
        struct Section {double W,H,Out;};
        constexpr Section Rim[]={{27.35,6.64,-2.08},{27.32,6.65,-.45},{27.16,6.56,-.18},
            {26.61,6.33,-.115},{26.21,5.86,-.13},{26.,5.61,-.15},{.04,.015,-.15}};
        Grid(Trim,104,6,[&](double U,double V)
        {
            const auto R=Rim[std::lround(V*6.)];
            const double T=2.*U*std::numbers::pi;
            const auto Round=[](double Q){return std::copysign(std::pow(std::abs(Q),.132),Q);};
            return Vertex(PlateX()+Sign*R.Out,R.W*Round(std::cos(T)),PlateZ()+R.H*Round(std::sin(T)),
                V<.33 ? Rubber : V<.68 ? Lip : Anthracite);
        },!Front);
        if (Number)
            Grid(*Number,16,4,[&](double U,double V)
            {
                return PaintPoint(PlateX(),Sign*(.5-U)*52.,PlateZ()+(.5-V)*11.2,U,V);
            });
        if (!Front)
            for (int S:{-1,1})
                Grid(Trim,32,4,[&](double U,double V)
                {
                    const double Angle=2.*std::numbers::pi*U;
                    const auto Flat=[](double F){return std::copysign(std::pow(std::abs(F),.48),F);};
                    const double Scale=V<.7 ? 1. : V<1. ? .87 : .03;
                    return Vertex(-208.6+1.11*Scale*Flat(std::cos(Angle)),
                        S*16.+3.87*Scale*Flat(std::sin(Angle)),47.65-1.1*V,V<.51 ? Rubber : Silver);
                },true);
    }

    // ПТФ с поднутрением в пластике, резиновым уплотнителем и отдельными
    // фасетками рассеивателя. Круглую линзу получает только «Спринт».
    void Fog(FRefinedSection& Trim,int S,FRefinedSection* Lamps) const
    {
        const bool Round=Style==2;
        const double Width=Round ? 4.12 : 6.68,Height=Round ? 4.12 : 3.08;
        constexpr int W=40,H=18;
        const auto Sample=[&](double U,double V,double Border,double Relief,Finish F)
        {
            const double A=2.*U-1.,B=2.*V-1.;
            const double Y=FogY()+A*(Width+Border)*(Round ? std::sqrt(1.-.5*B*B) : 1.-.048*std::pow(B,8.));
            const double DZ=B*(Height+Border)*(Round ? std::sqrt(1.-.5*A*A) : 1.-.10*std::pow(A,10.));
            const double X=Plane(Y)-5.09+.29*DZ+Relief+(Round ? 2.65 : Style ? 1.31 : 0.);
            return Vertex(X,S*Y,(Round ? 26.79 : Style ? 27.78 : 28.61)+DZ,F);
        };
        struct Frame {double Rim,Depth;Finish Colour;};
        constexpr Frame Surround[]={{1.24,-4.4,Rubber},{1.21,.09,Anthracite},{1.02,.24,Lip},
            {.71,.25,Anthracite},{.40,.12,Rubber},{.29,.25,Bright},{.16,.34,Silver},{0.,.33,Bright}};
        for (int K=0;K<4;++K)
            Grid(Trim,K%2 ? H : W,7,[&](double U,double V)
            {
                const double A[]={U,1.,1.-U,0.},B[]={0.,U,1.,1.-U};
                const auto R=Surround[std::lround(7.*V)];
                return Sample(A[K],B[K],R.Rim,R.Depth,R.Colour);
            },S<0);
        Grid(Lamps ? *Lamps : Trim,W,H,[&](double U,double V)
        {
            const int I=int(std::lround(U*W)),J=int(std::lround(V*H));
            const double L=16.*U*(1.-U)*V*(1.-V);
            const double Radius=std::hypot(2.*U-1.,2.*V-1.);
            const double Prism=I%2 ? .063 : .012;
            const auto F=Round ? (Radius<.47 ? Lens : Radius<.62 ? Smoked : Silver) :
                J<3 || J>H-3 ? Bright : I%3 ? Silver : Lens;
            auto P=Sample(U,V,0.,.33+L*(.25+Prism+.012*(J%3)),F);
            if (Lamps)
            {
                P.UV[0]=float(S<0 ? U : 1.-U);
                P.UV[1]=float(1.-V);
            }
            return P;
        },S<0);
    }

    void Intake(FRefinedSection& Trim) const
    {
        // Планки имеют загнутые внутрь кромки и опираются на обе стенки
        // канала. Центр штатного входа разделён окрашенной перемычкой.
        constexpr double Fold[][2]={{-2.7,-.31},{-.27,-.29},{-.08,-.24},{0.,-.11},
            {0.,.13},{-.08,.24},{-.27,.30},{-2.7,.3}};
        for (int K=0;K<(Style==2 ? 3 : 2);++K)
        {
            const double Height=Style==2 ? 23.+K*3.22 : 26.35+K*4.04;
            Grid(Trim,48,7,[&](double U,double V)
            {
                const auto& Cut=Fold[std::lround(7.*V)];
                const double Y=(2.*U-1.)*(Style==2 ? 35.4 : 29.5);
                return Vertex(Plane(Y)-(Style==2 ? 5.08 : 6.82)+Cut[0],Y,Height+Cut[1],
                              V<.3 || V>.7 ? Low : Anthracite);
            });
        }
        const int Limit=Style==2 ? 4 : 2;
        for (int J=-Limit;J<=Limit;++J)
        {
            if (Style!=2 && !J) continue;
            Grid(Trim,7,4,[&](double U,double V)
            {
                const auto& Cut=Fold[std::lround(7.*U)];
                const double C=Style==2 ? 7.68 : 11.07,Y=C*J+Cut[1];
                return Vertex(Plane(Y)-(Style==2 ? 5.53 : 7.27)+Cut[0],Y,
                    std::lerp(Style==2 ? 20.75 : 23.64,33.8,V),U<.28 || U>.72 ? Low : Anthracite);
            });
        }
    }

    void Build(FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection* Plate,FRefinedSection* Lamps=nullptr) const
    {
        const auto Span=[&](int First,int Last,bool Dark,int Left=-End,int Right=End)
        {
            Grid(Dark ? Trim : Paint,Right-Left,Last-First,[&](double U,double V)
            {
                const int J=First+int(std::lround(V*(Last-First))),I=Left+int(std::lround((Right-Left)*U));
                auto P=Surface(I,J);
                if (Dark)
                {
                    const double A=std::abs(P.Position[1]);
                    const bool Throat=Front && A<(Style==2 ? 34.6 : 28.93) && J>31 && J<40 &&
                        (Style==2 || A>2.23);
                    const bool Rim=Front ? J==29 || J==43 : J==34 || J==38;
                    Vintage::FinishVertex(P,Throat ? Low : Rim ? Lip : Front ? Anthracite : Rubber);
                }
                return P;
            },Front);
        };
        const int Edge=Front ? 28 : 32;
        Span(0,Edge,false);
        if (Front)
        {
            if (!Style) Span(Edge,Bottom,true);
            else
            {
                constexpr int Side=50;
                Span(Edge,42,false,-End,-Side);
                Span(Edge,42,true,-Side,Side);
                Span(Edge,42,false,Side,End);
                Span(42,Bottom,false);
            }
            Intake(Trim);
            for (int S:{-1,1}) Fog(Trim,S,Lamps);
        }
        else
        {
            Span(Edge,39,true);
            if (Style!=2) Span(39,Bottom,false);
            else
            {
                constexpr int Side=20;
                Span(39,Bottom,false,-End,-Side);
                Span(39,Bottom,true,-Side,Side);
                Span(39,Bottom,false,Side,End);
            }
        }
        if (!Wagon || Front) Mount(Trim,Plate);
    }
};

inline bool Build(int Panel,FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection* Plate,FRefinedSection* Lamps=nullptr)
{
    if (Panel!=-1 && Panel!=2 && Panel!=3) return true;
    if (!Plate) return false;
    *Plate={};
    if (Panel!=-1) { Paint={}; Trim={}; }
    if (Panel==2 && Lamps) *Lamps={};
    if (Panel!=3) Bumper{true}.Build(Paint,Trim,Plate,Lamps);
    if (Panel!=2) Bumper{false}.Build(Paint,Trim,Plate);
    return true;
}
}
