// Стенд одиночного бокового контакта в системе колеса.
#pragma once
#include "BeadRig.h"
#include <cstdio>
#include <string>

namespace LocalStrikeRig
{
using namespace BeadTest;
constexpr double Pi=std::numbers::pi,Degree=Pi/180.;
constexpr int Torp=PosadkaLineup::Torp;
constexpr double Spot=.70;

struct Station
{
    Rig R;
    int I;
    double Sign,Yaw;

    Station(int Id,int K,double Steer):R(Id,K%2 ? 1 : -1,0,Impact::Stock),
        I(K),Sign(K%2 ? 1. : -1.),Yaw(K<2 ? Steer*Sign : 0.)
    {
        R.D.Vx=0.;
        R.D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    }

    bool Hit(double Speed,double Spin,double At=Spot)
    {
        const double Radius=.86*R.D.Spec.WheelRadius;
        const double X=Radius*std::cos(At),Y=Sign*R.Arch.Wheel[I].Width*.01;
        const double C=std::cos(Yaw),S=std::sin(Yaw);
        const auto P=R.H[I]+Point{C*X-S*Y,S*X+C*Y,Radius*std::sin(At)};
        bool Broke=false;
        for (int K=0;K<4;++K)
            Broke|=Wheelhouse::StrikeAt(R.D,K,R.H[K],P,{Sign*S,-Sign*C,0.},
                R.Arch.Wheel[K].Width*.01,Speed,.10,K==I ? Spin : 0.,K<2 ? Yaw : 0.);
        const auto& T=R.D.Tyres;
        Check(T.Mask==(Broke ? 1u<<I : 0u),"unexpected wheel or mask");
        for (int K=0;K<4;++K)
        {
            const auto& V=T.Carcass[K];
            Check(T.Air[K]==1. && (V.Tear>0.)==(Broke && K==I),"pressure or adjacent tyre");
            if (V.Tear>0.)
                Check(V.Cause==PosadkaTyres::Failure::Sidewall &&
                    std::abs(std::remainder(V.Angle-At-Spin,2.*Pi))<1.e-7,"wrong tear site");
        }
        return Broke;
    }
};

// Порог свежей шины определяем только отдельными одиночными ударами через
// StrikeAt. Отношение к передней 2114 учитывает массу на оси, радиус,
// профиль и перекрытие. Формулу внутренней модели усталости здесь не повторяем.
inline double Threshold(const Station& Before,double Spin)
{
    double A=1.,B=16.;
    for (int K=0;K<25;++K)
    {
        const double Mid=(A+B)*.5;
        Station Fresh=Before;
        if (Fresh.Hit(Mid,Spin)) B=Mid; else A=Mid;
    }
    Check(A>1. && B<16.,"single strike threshold outside search");
    return B;
}

inline double Single(int Id,int I) {return Threshold(Station(Id,I,0.),.35);}

}
