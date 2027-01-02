// №51. Беспроводные мониторы ДК «Харовск». Вся сборка в сантиметрах UE,
// начало между амбушюрами, +X вперёд, +Y к правому уху, +Z вверх.
#pragma once
#include "PosadkaStudioSet.h"

namespace PosadkaStudio::Set
{
namespace MonitorParts
{
using namespace Detail;
constexpr Finish Hide{0x120e0c,.67f,.008f},Suede{0x231911,.91f,.002f},
    Stitch{0x8f6844,.86f,.001f},Slit{0x010202,.94f,.001f},Anodised{0x212b2e,.34f,.71f},
    Satin{0x384149,.46f,.69f},Lining{0x101316,.86f,.002f},Blacking{0x06090a,.46f,.41f},
    Cuff{0x16191b,.56f,.017f},Paint{0xdbcdb3,.63f,.008f};

// Сначала строим каждую сторону к камере на −X, затем поворачиваем
// целиком вместе с надписями. Амбушюр имеет настоящую полость с сеткой.
inline void Cup(Mesh& M,double S)
{
    struct Ring {double Depth,Width,Height,Tilt;Finish Surface;};
    // Наклон нормали от боковой стенки. Профиль начинается внутри чашки,
    // идёт через загиб кожи и посадочный буртик до площадки под ладонь.
    constexpr Ring Profile[]{
        {6.73,2.13,3.10,-90,Slit},{6.70,2.22,3.19,-123,Lining},
        {6.54,2.29,3.26,-160,Lining},{6.15,2.29,3.25,-180,Suede},
        {5.68,2.26,3.21,-180,Suede},{5.39,2.35,3.29,-148,Hide},
        {5.14,2.59,3.52,-119,Hide},{5.03,2.94,3.83,-99,Hide},
        {5.,3.34,4.19,-90,Hide},{5.06,3.78,4.58,-73,Hide},
        {5.19,4.07,4.87,-55,Hide},{5.43,4.31,5.11,-33,Hide},
        {5.76,4.45,5.25,-16,Hide},{6.04,4.50,5.30,0,Hide},
        {6.27,4.49,5.29,9,Hide},{6.38,4.44,5.24,34,Hide},
        {6.44,4.38,5.18,0,Welt},{6.53,4.45,5.25,-14,Hide},
        {6.77,4.44,5.24,17,Hide},{7.03,4.32,5.12,38,Hide},
        {7.13,4.15,4.95,68,Hide},{7.16,4.07,4.87,0,Slit},
        {7.26,4.07,4.87,0,Slit},{7.28,4.25,5.05,-48,Cuff},
        {7.37,4.30,5.10,0,Cuff},{7.59,4.30,5.10,0,Cuff},
        {7.66,4.23,5.03,28,Blacking},{7.70,4.27,5.07,-23,Steel},
        {7.83,4.27,5.07,0,Steel},{7.88,4.20,5.,32,Blacking},
        {7.96,4.23,5.03,-6,Anodised},{8.55,4.21,5.01,8,Anodised},
        {8.88,4.12,4.88,25,Anodised},{9.13,3.94,4.63,51,Anodised},
        {9.32,3.60,4.14,69,Anodised},{9.51,3.13,3.30,77,Anodised},
        {9.53,3.04,3.04,77,Blacking},{9.70,3.04,3.04,0,Blacking},
        {9.81,2.99,2.99,39,Nickel},{9.88,2.91,2.91,72,Steel},
        {9.89,2.86,2.86,86,Slit},{9.94,2.83,2.83,30,Satin},
        {9.982,2.74,2.74,90,Satin}
    };
    constexpr Mesh::Index N=72;
    const auto Row=[&](Ring R,Finish F)
    {
        const auto Begin=Mesh::Index(M.Vertices.size());
        const double B=Pi*R.Tilt/180.;
        for (Mesh::Index J=0;J<N;++J)
        {
            const double A=2.*Pi*J/N,C=std::cos(A),H=std::sin(A);
            const auto Radial=Unit({0.,C/R.Width,H/R.Height});
            const auto Normal=Plus({-std::sin(B),0.,0.},Scale(Radial,std::cos(B)));
            // Мелкие складки от стяжки кроя сходят на нет у шва и торца.
            const double Fold=std::sin(23.*A+1.21*S+.74*std::sin(7.*A)+R.Depth*.7);
            const double D=R.Depth<7.14 && R.Width<4.49 ? .018*Fold:0.;
            auto Dye=F;
            if (F==Hide || F==Suede)
            {
                Dye=Shade(F,.89+.09*Fold+.08*std::sin(A*9.+S));
                Dye.Rough+=float(.045*Fold);
            }
            M.Add({-R.Depth,(R.Width+D)*C,(R.Height+D)*H},Normal,Dye);
        }
        return Begin;
    };
    const auto Cap=[&](Ring R,Mesh::Index First,bool Outside)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({-R.Depth,0.,0.},{Outside ? -1.:1.,0.,0.},R.Surface);
        for (Mesh::Index J=0;J<N;++J)
        {
            const auto A=First+J,B=First+(J+1)%N;
            M.Indices.insert(M.Indices.end(),{K,Outside ? A:B,Outside ? B:A});
        }
    };
    auto Prev=Row(Profile[0],Profile[0].Surface);
    Cap(Profile[0],Prev,false);
    for (std::size_t I=1;I<std::size(Profile);++I)
    {
        const auto R=Profile[I];
        if (Profile[I-1].Surface!=R.Surface) Prev=Row(Profile[I-1],R.Surface);
        const auto Next=Row(R,R.Surface);
        for (Mesh::Index J=0;J<N;++J)
        {
            const auto K=(J+1)%N;
            M.Indices.insert(M.Indices.end(),{Prev+J,Prev+K,Next+K,Prev+J,Next+K,Next+J});
        }
        Prev=Next;
    }
    Cap(Profile[std::size(Profile)-1],Prev,true);

    // Перекрёстное плетение перед динамиком и потайная строчка на валике.
    const auto First=M.Vertices.size();
    for (int K=-17;K<=17;++K)
    {
        const double D=K/18.,L=std::sqrt(1.-D*D);
        Pen{M,{6.715,0.,0.}}.Line(.041,Lining,{{-2.11*L,3.05*D},{2.11*L,3.05*D}});
        Pen{M,{6.705,0.,0.}}.Line(.033,Cuff,{{2.11*D,-3.05*L},{2.11*D,3.05*L}});
    }
    Yaw(M,First,{},180.);
    for (int I=0;I<64;++I)
    {
        const double A=2.*Pi*I/64.;
        Drapery(M,1,1,[&](double U,double V)
        {
            const double T=A+.065*U,D=.048*V;
            return Point{-6.59-D,4.472*std::cos(T),5.272*std::sin(T)};
        },[](double,double){return Ash;});
    }
}

inline void TrimCup(Mesh& M,double S)
{
    const Finish Mark=S<0. ? Detail::Ice:Detail::Rose;
    // Две краски на матовой крышке. Лицевая сторона рельефа ровно в 10 см.
    Type(M,{-10.,0.,.37},U"ДК 35",.81,Paint,false);
    Type(M,{-10.,0.,-.63},U"ХАРОВСК",.43,Paint,false);
    Type(M,{-10.,0.,-1.70},S<0. ? U"Л":U"П",.44,Mark,false);
    const Pen Print{M,{-10.,0.,0.}};
    for (int I=-6;I<=6;++I)
    {
        const double H=.073+.23*std::pow(std::cos(1.17*I),2.);
        Print.Line(.099,Mark,{{.20*I,1.55-H},{.20*I,1.55+H}});
    }
    for (double D:{-1.,1.})
    {
        Print.Line(.043,Paint,{{.53*D,-1.7},{1.35*D,-1.7}});
        // Стальная вилка с втулками и утопленными винтами на шарнирах.
        Tube(M,Satin,.194,10,.53,{{-9.57,3.74*D,.04},{-9.53,3.52*D,2.29},
            {-9.22,2.71*D,3.98},{-8.39,.66*D,5.51},{-8.31,.66*D,6.88}});
        const Point Bearing{-8.77,3.74*D,.04};
        M.Part(Bearing,Axis::Face,0.,0.,6,{{0.,.47,-90,Blacking},{.29,.58,-16,Cuff},
            {.75,.58,0,Cuff},{.94,.52,43,Blacking},{1.,.43,87,Blacking}});
        M.Part({-9.75,Bearing.Y,.04},Axis::Face,0.,0.,5,{{0.,.31,-88,Steel},{.068,.30,17,Nickel},
            {.103,.247,86,Satin}});
        const Pen Slot{M,{-9.87,Bearing.Y,.04}};
        Slot.Line(.059,Slit,{{-.154,-.046},{.154,.046}});
        Slot.Line(.059,Slit,{{-.046,.154},{.046,-.154}});
    }
    // Блок фиксатора, цветная метка стороны, направляющие регулировки.
    Shell(M,{-8.30,0.,5.27},Axis::Top,2.39,1.04,.71,.28,Cuff,4,.098);
    Shell(M,{-8.30,0.,5.57},Axis::Top,2.42,1.07,.109,.29,Satin,4,.025);
    Shell(M,{-8.24,0.,6.53},Axis::Top,3.56,1.51,.81,.36,Blacking,5,.113);
    Shell(M,{-8.24,0.,6.70},Axis::Top,3.59,1.54,.123,.36,Steel,4,.034);
    Plaque(M,{-8.96,0.,7.01},1.37,.094,.053,.046,Mark,3);
    if (S>0.)
    {
        // На правой чашке утопленная клавиша и световод связи.
        Plaque(M,{-9.13,0.,-3.75},1.83,.56,.31,.24,Blacking,4);
        Plaque(M,{-9.41,0.,-3.75},1.54,.37,.102,.17,Cuff,4);
        const Pen Button{M,{-9.525,0.,-3.75}};
        Button.Line(.037,Paint,{{-.54,0.},{-.32,0.}});
        Button.Line(.037,Paint,{{.32,0.},{.54,0.}});
        Button.Line(.037,Paint,{{.43,-.11},{.43,.11}});
        Disk(M,{-9.20,0.,-4.21},.092,.203,Detail::Ice,3);
    }
}

// Замкнутый поперечный профиль мягкого пружинящего оголовья.
inline void Band(Mesh& M)
{
    const auto At=[](double U,double V)
    {
        const double A=Pi*U,B=2.*Pi*V,C=std::cos(B),D=std::sin(B);
        const double K=std::sin(A),Half=1.58+.32*K*K;
        const double Fold=D<0. ? .026*std::sin(91.*U+.64*C)*D*D:0.;
        const double R=8.22+D*(.56+.15*K+.41*C*C)+Fold;
        return Point{C*Half*(1.+.33*D*D),R*std::cos(A),6.86+R*K};
    };
    Drapery(M,56,20,At,[](double U,double V)
    {
        const auto F=V>.5 ? Suede:Hide;
        return Shade(F,.93+.091*std::sin(70.*U+3.*V)+.045*std::cos(93.*V));
    });
    for (double D:{-1.,1.})
    {
        const double Edge=.25+.175*D;
        // Двойной кант и отдельные стежки повторяют изгиб оголовья.
        for (int I=0;I<55;++I)
        {
            const double U0=(1.+I)/57.;
            Drapery(M,1,2,[&](double U,double V)
            {
                auto P=At(U0+.0115*U,Edge+.009*V);
                P.X+=D<0. ? .031:-.031;
                return P;
            },[](double,double V){return Shade(Stitch,V<.25 ? .56:1.);});
        }
    }
}
}

inline Mesh Headphones()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        const auto First=M.Vertices.size();
        MonitorParts::Cup(M,S);
        MonitorParts::TrimCup(M,S);
        Detail::Yaw(M,First,{},-90.*S);
    }
    MonitorParts::Band(M);
    return M;
}
}
