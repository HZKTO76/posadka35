// ВАЗ-2114 до рестайлинга молдингов. Крашеная кромка, широкая серая
// полоса, раздвоенный вход охлаждения и один левый выпуск.
#pragma once
#include "P35TorpBody.h"

namespace PosadkaBake::TorpBumpers
{
using namespace TorpBody;
using SamaraBumpers::Vertex;

inline bool Prepare(int Panel,FRefinedSection& Paint,FRefinedSection& Trim)
{
    if (Panel<0)
    {
        if (!SamaraBumpers::RemoveSheet(Paint,true)) return false;
        Vintage::Remove(Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return SamaraBumpers::OriginalTrim(V) ||
                (X< -154. && Z<=55.1 && (Match(V,.52,.06) || Match(V,.38,.13) ||
                 (Match(V,.5,0.) && std::abs(Y)<22. && Z<28.)));
        });
    }
    if (Panel==2 || Panel==3) { Paint={}; Trim={}; }
    if (Panel<=0)
    {
        Vintage::Remove(Trim,[](const FVertex& V)
        {
            const auto [X,Y,Z]=Point(V);
            return X< -180. && Y>29. && Y<50. && Z<31. &&
                (Match(V,.21,.89) || Match(V,.82,0.) || Match(V,.2,1.));
        });
    }
    return true;
}

inline FVertex PaintPoint(double X,double Y,double Z,double U,double V)
{
    return {{float(X),float(Y),float(Z)},{},{float(U),float(V)},{255,255,255,255}};
}
constexpr Finish Seal{0x050506,.66f,.015f},Shadow{0x010102,.83f,.015f},
    Rib{0x14171a,.49f,.09f},Grey{0x101113,.57f,.04f},Lip{0x1a1c1e,.47f,.055f};
struct Bumper
{
    bool Front;
    struct Ring { double Z,D,Slot; };
    // Профиль по центру. По бокам отбортовка сходит к кромке арки.
    static constexpr Ring Levels[]={
        {52.24,8.4,0},{52.15,6.,0},{52.03,3.74,0},{51.93,2.48,0},
        {51.73,1.67,0},{51.34,1.18,0},{50.89,.90,0},{50.62,.86,0},
        {50.43,.98,0},{50.23,.53,0},{49.81,.26,0},{49.1,.12,0},
        {46.7,.03,0},{42.2,0.,0},{39.77,.14,0},{39.27,.24,0},
        {38.91,.46,0},{38.69,.82,0},{38.53,.77,0},{38.32,.54,0},
        {37.85,.55,0},{37.21,.72,0},{36.86,.88,.09},{36.51,1.06,.36},
        {36.12,1.37,1.69},{35.84,1.51,3.52},{35.42,1.67,4.74},
        {34.91,1.81,4.94},{32.81,2.22,4.98},{32.55,2.28,3.67},
        {32.33,2.31,3.57},{31.89,2.41,3.62},{31.66,2.45,4.97},
        {29.04,2.83,4.93},{28.52,2.89,4.81},{27.98,2.93,4.36},
        {27.47,3.,2.19},{27.06,3.03,.73},{26.51,3.09,.28},{25.61,3.18,.06},
        {24.49,3.19,0},{23.4,2.97,0},{22.76,2.58,0},{22.13,2.07,0},
        {21.66,1.86,0},{21.19,1.85,0},{20.72,1.95,0},{20.44,2.27,0},
        {20.23,2.91,0},{20.13,4.12,0},{20.05,6.43,0},{19.92,9.04,0}};
    static constexpr double Cross[]={0,1.15,1.46,1.75,1.96,2.14,2.43,2.8,3.3,4,6,9,12,15,
        18,21,24,27,29,31,32,32.5,33,33.4,33.8,34.2,34.65,35.14,36,37,39,42,45,48,51,
        54,57,60,62,64};
    static constexpr int Face=int(std::size(Cross))-1,Corner=Face+23,Wall=Corner+16,End=Wall+7;
    FVertex At(int I,int J,bool Trim) const
    {
        const int K=std::abs(I),Side=I<0?-1:1;
        const auto R=Levels[J];
        const double A=Cross[std::min(K,Face)];
        const double U=std::clamp((K-Corner)/16.,0.,1.);
        const double V=std::clamp((K-Face)/23.,0.,1.)*std::numbers::pi*.5;
        const double Roll=std::clamp((K-Wall)/5.,0.,1.)*std::numbers::pi*.5;
        const double Tip=Front ? 214.42 : 197.2;
        const double Bend=Front ? 6.35 : 5.3;
        const double Axis=Tip-Bend-21.;
        const double Outer=std::clamp((R.Z-20.)/32.,0.,1.);
        const double Z=R.Z+(Front ? 0. : 10.55-4.85*(1.-Outer))-
            1.55*U*(1.-Outer);
        const double Cut=Front ? R.Slot*Step(1.52,2.83,A-.12*std::abs(R.Z-32.))*
            (1.-Step(32.4,34.82,A+.16*std::abs(R.Z-32.))) : 0.;
        const double D=std::lerp(R.D*(1.-.54*U*(1.-Outer)),.39+.6*(1.-Outer),Step(.72,1.,U));
        const double Term=(Front?129.:117.)+std::sqrt(35.55*35.55-std::pow(std::min(R.Z,50.)-28.,2.))+.25;
        const double X=K<=Face ? Tip-Bend*(A*A)/(64.*64.)-D-Cut :
            K<=Corner ? Axis+(21.-D)*std::cos(V) :
            std::lerp(Axis,Term+.87,U)-.87*std::sin(Roll);
        const double Return=.91*(1.-std::cos(Roll))+.85*std::max(0,K-Wall-5);
        const double Y=K<=Face ? A : 64.+(18.50-D)*std::sin(V)-Return-.25*U;
        const double Signed=Front ? X : -X;
        if (!Trim) return PaintPoint(Signed,Side*Y,Z,.5+.5*I/End,Outer);
        const auto Colour=R.Slot>0. ? (J>=29 && J<=31 ? Rib : Shadow) :
            J==8 || J==17 ? Seal : J==9 || J==10 ? Lip : Grey;
        return Vertex(Signed,Side*Y,Z,Colour);
    }
    void Build(FRefinedSection& Paint,FRefinedSection& Trim) const
    {
        const auto Span=[&](int From,int To,int L,int R,bool Plastic)
        {
            Grid(Plastic ? Trim : Paint,R-L,To-From,[&](double U,double V)
            {
                const int I=L+int(std::lround(U*(R-L)));
                const int J=From+int(std::lround(V*(To-From)));
                return At(I,J,Plastic);
            },Front);
        };
        Span(0,8,-End,End,false);
        Span(8,17,-End,End,true);
        if (Front)
        {
            Span(17,25,-End,End,false);
            // Две тёмные полости и непрерывная окрашенная перемычка.
            Span(25,35,-End,-24,false);
            Span(25,35,-24,-5,true);
            Span(25,35,-5,5,false);
            Span(25,35,5,24,true);
            Span(25,35,24,End,false);
            Span(35,int(std::size(Levels))-1,-End,End,false);
            Plate(Trim);
        }
        else Span(17,int(std::size(Levels))-1,-End,End,false);
    }
    static void Plate(FRefinedSection& Trim)
    {
        // Площадка под плоский регистрационный знак выступает из изогнутого пояса.
        constexpr double Rim[][3]={{27.8,6.41,212.5},{27.66,6.34,214.58},{27.32,6.09,214.87},
                                    {26.,5.52,214.89},{.13,.04,214.91}};
        Grid(Trim,96,4,[&](double U,double V)
        {
            const auto& Row=Rim[std::lround(V*4)];
            const double T=U*2.*std::numbers::pi;
            const auto Round=[](double P){return std::copysign(std::pow(std::abs(P),.14),P);};
            return Vertex(Row[2],Row[0]*Round(std::cos(T)),41.9+Row[1]*Round(std::sin(T)),V<.5 ? Seal : Rib);
        });
    }
};

inline void Exhaust(FRefinedSection& Trim)
{
    struct Row {double X,R,H;Finish F;};
    using namespace SamaraBumpers;
    constexpr Row Rings[]={{-190.,.08,20.,TorpBumpers::Shadow},{-190.,2.26,20.,TorpBumpers::Shadow},
        {-196.4,2.28,20.,TorpBumpers::Shadow},{-196.6,2.43,20.,Steel},{-196.52,2.57,20.,Pipe},
        {-196.21,2.63,20.,Pipe},{-191.,2.63,20.,Steel},{-186.,2.54,20.,Steel},
        {-181.,2.54,20.8,Steel},{-176.,2.54,22.6,Steel},{-170.,2.54,24.55,Steel}};
    Grid(Trim,32,int(std::size(Rings))-1,[&](double U,double V)
    {
        const auto& T=Rings[std::lround(V*(std::size(Rings)-1))];
        return Vertex(T.X,42.+T.R*std::cos(U*2.*std::numbers::pi),
                      T.H+T.R*std::sin(U*2.*std::numbers::pi),T.F);
    });
}
}
