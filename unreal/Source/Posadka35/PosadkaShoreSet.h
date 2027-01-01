// №93. Нижняя площадка у воды. Сантиметры UE от центра ночного моста.
// Край у рук Утюга в Y=5880, верх настила на 22 см выше уровня реки.
#pragma once
#include "PosadkaCrossBridge.h"

namespace PosadkaShore
{
using PosadkaStory::Handset::Mesh;

namespace Wharf
{
using namespace PosadkaCross::Bridge::Detail;
constexpr double Middle=-88.,Start=5880.,Top=Level+22.;
constexpr Finish Oak{0x734225,.58f,.011f},EndGrain{0x51331d,.69f,.012f},
    Soaked{0x291e13,.24f,.008f},Lichen{0x293018,.52f,.01f},
    Reed{0x5d5523,.74f,.023f},Bolt{0x534938,.32f,.59f};

// Годовые слои огибают два сучка. Поперёк волокон меняется шероховатость,
// а не уровень доски. Мокрая часть плавно темнеет от брызг к ватерлинии.
inline Finish Timber(double X,double Y,double Seed,double Wet,Noise& N)
{
    const double Bend=1.21*std::sin(X*.031+Seed)+.31*std::sin(X*.16+Y*.33);
    const double A=std::hypot(.39*(X-47.-12.*std::sin(Seed)),Y-7.),
        B=std::hypot(.31*(X+76.+23.*std::cos(Seed)),Y-14.);
    const double R=std::min(A,B),Knot=std::exp(-.047*R*R);
    const double Grain=Y*2.76+Bend+Seed+4.7*Knot;
    const double Tint=.88+.12*std::sin(Seed)+.119*std::sin(Grain)+.065*std::cos(Grain*2.1)
        +Knot*(.27*std::cos(5.*R)-.19)-.36*Wet+.143*N.Next();
    auto F=Shade(Oak,Tint);
    F.Rough=float(.63-.46*Wet+.11*N.Next());
    return F;
}

inline void Fastener(Mesh& M,double X,double Y,double Z)
{
    Tube(M,Rust,1.24,12,0.,{{X,Y,Z-.05},{X,Y,Z+.13}});
    Tube(M,Bolt,.89,6,0.,{{X,Y,Z+.13},{X,Y,Z+.49}});
    Stroke(M,{X,Y,Z+.5},1.12,.17,.034,Joint);
}

inline void Boards(Mesh& M,Noise& N)
{
    // Первая плашка по всей ширине цельная. До глубины 35 см ни
    // головок, ни выступающих волокон, ни щели между соседними досками.
    for (int I=0;I<=12;++I)
    {
        const double Y=I ? Start+36.+(I-1)*22.:Start,W=I ? 21.52:35.62;
        const double Seed=4.+I*5.81;
        const int NX=!I ? 116:I<4 ? 52:23,NY=!I ? 38:I<4 ? 14:7;
        // Снизу остаются видны торцы и тёмные стыки между плахами.
        Stroke(M,{Middle,Y+.5*W+.072,Top-3.52},290.,W-.144,6.84,Shade(EndGrain,.67+.36*N.Next()));
        Drapery(M,NX,NY,[=](double U,double V)
        {
            return Point{Middle+290.*(U-.5),Y+W*(1.-V),Top};
        },[&](double U,double V)
        {
            const double X=290.*(U-.5),D=(1.-V)*W;
            const double Wet=std::clamp(.68+.29*std::sin(.024*X+.073*(Y+D))
                +.26*std::cos(.035*X-.022*D)-I*.061,0.,1.);
            const auto F=Timber(X,D,Seed,Wet,N);
            return Shade(F,U==0. || U==1. || V==0. || V==1. ? .69:1.);
        });
        for (double S:{-1.,1.})
        {
            const double X=Middle+S*119.;
            Fastener(M,X,Y+5.,Top);
            Fastener(M,X,Y+W-5.,Top);
            // Короткие надрывы с торца плах, вдали от зоны контакта.
            for (int J=0;J<5;++J)
            {
                const double D=Y+1.5+(W-3.)*N.Next(),L=5.+44.*N.Next();
                PosadkaStarlet::Room::Craft::Pen{M,{Middle+S*145.,D,Top+.023+.004*J},true}
                    .Line(.093+.37*N.Next(),J%4 ? Soaked:EndGrain,{{0.,0.},{.21,-S*.3*L},
                        {-.45,-S*.68*L},{.31,-S*L}});
            }
        }
    }
    // Поперечный брус. И лицевая сторона, и боковой срез читаются
    // с уровня воды. Налёт водорослей прерывается пятнами ржавчины.
    Stroke(M,{Middle,Start+7.,Top-17.},288.,13.6,20.,Soaked);
    Drapery(M,121,29,[](double U,double V)
    {
        return Point{Middle+290.*(.5-U),Start,Top-27.*(1.-V)};
    },[&](double U,double V)
    {
        const double X=290.*(.5-U),D=27.*(1.-V);
        const double H=D+.96*std::cos(X*.26)+.65*N.Next();
        const double Moss=.47*std::sin(X*.047)+.25*std::cos(X*.23)+N.Next()*.31;
        if (H>19.-Moss*5.) return Shade(Lichen,.68+Moss*.31+N.Next()*.4);
        if (std::abs(D-7.)<.51) return Shade(Soaked,.63);
        return Timber(X,D,3.42,std::clamp(.39+.038*H,0.,1.),N);
    });
    for (double S:{-1.,1.})
    {
        const double X=Middle+S*119.;
        Stroke(M,{X,Start+150.,Top-15.},15.,298.,16.,EndGrain);
        Stroke(M,{Middle+S*140.,Start+151.,Top-14.},5.,298.,14.,Shade(EndGrain,.8));
        for (double Y:{Start+23.,Start+159.,Start+285.})
        {
            Tube(M,Soaked,10.1,14,0.,{{X,Y,Level-82.},{X,Y,Top-7.}});
            Tube(M,Iron,10.41,14,0.,{{X,Y,Top-23.},{X,Y,Top-18.}});
            for (int J=0;J<6;++J)
                Stroke(M,{Middle+S*142.52,Y,Top-8.-J*2.34},.12,12.+N.Next()*23.,.37,Soaked);
        }
        // Накладка с парой болтов не попадает между Утюгом и кромкой.
        Stroke(M,{X,Start-.41,Top-12.},11.,1.,15.,Iron);
        for (double Z:{Top-7.,Top-17.})
        {
            Tube(M,Rust,2.13,16,0.,{{X,Start-.9,Z},{X,Start-1.21,Z}});
            Tube(M,Zinc,1.58,6,0.,{{X,Start-1.21,Z},{X,Start-2.36,Z}});
        }
    }
}

// У берега откос косой. Справа грунт начинает подниматься над рекой
// на три метра раньше. От первой пары свай идёт марш на каменный упор.
inline void Steps(Mesh& M,Noise& N)
{
    constexpr double Base=Start+300.;
    for (int I=0;I<20;++I)
    {
        const double Y=Base+24.*I,Z=Top+16.*(I+1);
        const auto F=Shade(Oak,.57+.39*N.Next());
        Stroke(M,{Middle+44.,Y+12.,Z-3.},170.,23.7,6.,F);
        Stroke(M,{Middle+44.,Y+3.,Z-11.},169.,4.,10.1,Shade(F,.66));
        for (int J=0;J<4;++J)
            Stroke(M,{Middle+44.+18.*std::sin(2.41*I+J),Y+3.+5.*J,Z+.019},
                34.+76.*N.Next(),.26+.61*N.Next(),.042,Shade(F,.61+.68*N.Next()));
        for (double S:{-1.,1.})
        {
            const double X=Middle+44.+S*74.;
            Stroke(M,{X,Y+12.,Z-23.},11.,24.,34.,EndGrain);
            if (I%5==0 || I==19)
                Tube(M,Soaked,7.,9,0.,{{X,Y+12.,Level-85.},{X,Y+12.,Z-17.}});
        }
    }
    for (double S:{-1.,1.})
    {
        const double X=Middle+44.+S*81.;
        for (int I:{0,5,10,15,19})
        {
            const double Y=Base+12.+24.*I,Z=Top+16.*(I+1);
            Stroke(M,{X,Y,Z+36.},7.,7.,98.,EndGrain);
            Stroke(M,{X,Y,Z+77.},7.4,7.4,4.,Iron);
        }
        for (double H:{51.,103.})
            Tube(M,H>80. ? EndGrain:Iron,H>80. ? 4.:1.25,10,0.,
                {{X,Base+9.,Top+H-2.},{X,Base+471.,Top+H+306.}});
    }
    Stroke(M,{Middle+44.,6708.,-472.},189.,96.,357.,Stone);
    Stroke(M,{Middle+44.,6708.,-297.},191.,96.,8.,Cement);
}

inline void Plants(Mesh& M,Noise& N)
{
    // Ленты осоки и головки камышей в нескольких куртинах, с просветами.
    for (double S:{-1.,1.}) for (int I=0;I<6;++I)
    {
        const double X=Middle+S*(177.+153.*N.Next()),Y=Start+93.+(S>0. ? 135.:394.)*N.Next();
        for (int J=0;J<22;++J)
        {
            const double A=2.*Pi*N.Next(),C=std::cos(A),D=std::sin(A),L=7.+37.*N.Next();
            const double H=38.+64.*N.Next();
            const Point Foot{X+C*14.,Y+D*14.,Level-12.};
            if (J%8==0)
            {
                const auto Tip=Plus(Foot,{C*9.,D*9.,H+23.});
                Tube(M,Reed,.64,5,0.,{Foot,Tip});
                Tube(M,EndGrain,1.6,6,0.,{Tip,Plus(Tip,{C,D,13.})});
            }
            const auto F=Shade(J%4 ? Lichen:Reed,.75+.66*N.Next());
            Drapery(M,1,4,[=](double U,double V)
            {
                const double W=(U-.5)*(2.5-2.37*V);
                return Plus(Foot,{L*V*V*C-D*W,L*V*V*D+C*W,H*V*(1.-.39*V)});
            },[=](double U,double V){return Shade(F,.46+.75*V+.28*U);});
        }
    }
}
}

inline Mesh Jetty()
{
    Mesh M;
    Wharf::Noise N{936157};
    Wharf::Boards(M,N);
    Wharf::Steps(M,N);
    Wharf::Plants(M,N);
    return M;
}
}
