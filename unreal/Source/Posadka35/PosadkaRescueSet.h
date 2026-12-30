// Боковой карман сцены БПАН. Вставка снимается в своей закрытой выгородке.
// Чёрное полотно, треугольные фермы, витки сигнального кабеля, микрофон.
#pragma once
#include "PosadkaBayLight.h"
#include "PosadkaFirstDeck.h"

namespace PosadkaStory::Rescue
{
inline constexpr PosadkaBay::Lamp Lamps[]={
    {103,-51,212, 13,4,154, 975,68,51,315, 1,.65f,.40f,true},
    {-61,73,210, 1,7,145, 1150,21,89,284, .20f,.56f,1,true},
    {67,110,153, 37,33,117, 255,38,13,211, .42f,.74f,1,false}
};

inline Handset::Mesh Wings()
{
    using namespace FirstDeck::Detail;
    using Handset::Axis;
    Handset::Mesh M;
    // Подиум и бока чёрного шатра. Загибы бархата за спиной звукача.
    Stroke(M,{0,0,-2},510,560,4,Panel);
    Stroke(M,{0,0,304},510,560,5,Felt);
    for (double Side:{-1.,1.})
    {
        Stroke(M,{0,Side*272,150},510,5,310,Felt);
        Stroke(M,{Side*249,0,150},5,552,310,Felt);
    }
    for (int I=-28;I<=28;++I)
    {
        const double D=1.5*std::cos(2.07*I);
        Shell(M,{-157.+D,9.5*I,0},Axis::Top,12.,13.+2.*D,302,5.,Foam,6,.45);
    }
    for (double Y:{-134.,-44.,77.})
    {
        for (double Bias:{-13.,13.})
        {
            Tube(M,Trim,2.22,20,0.,{{-98.,Y+Bias,0},{-98.,Y+Bias,289.}});
            for (int Z:{60,120,180,240})
                Tube(M,Nickel,2.49,20,0.,{{-98.,Y+Bias,Z-1.5},{-98.,Y+Bias,Z+1.5}});
        }
        for (int I=0;I<10;++I)
        {
            const double Delta=I%2 ? 13.:-13.;
            Tube(M,Steel,1.06,12,0.,{{-98.,Y-Delta,I*29.},{-98.,Y+Delta,I*29.+29.}});
        }
        for (int I=0;I<3;++I)
        {
            const double Off=Y+16.+I;
            Tube(M,Rubber,.61,10,9.,{{-96.,Off,4.},{-97.,Off-2.,92.},{-94.,Off,182.},
                {-97.,Off,214.},{-123.,Off-33.,253.}});
        }
    }
    // Гусиная шея на отдельной струбцине с кабелем, в стороне от кисти.
    Shell(M,{46,2.6,107},Axis::Top,4.5,5.,1.7,1.4,Lip,6,.3);
    Tube(M,Wire,.72,16,7.,{{46,2.6,108},{46,-3.,127},{38,-6.,144},{33,-5.,149}});
    Tube(M,Trim,1.12,20,0.,{{34,-5.2,148},{30,-4.4,152}});
    Tube(M,Foam,1.67,28,0.,{{31,-4.6,151},{27.4,-3.88,154.6}});
    Tube(M,Steel,1.23,20,0.,{{32.6,-4.92,149.4},{32.23,-4.846,149.77}});
    for (int I=0;I<14;++I)
    {
        const double D=I*.23;
        Tube(M,Felt,1.69,28,0.,{{30.72-D,-4.544+D*.2,151.28+D},{30.68-D,-4.536+D*.2,151.32+D}});
    }
    // Поролоновый ветрозащитный колпачок над сеткой.
    for (int I=0;I<7;++I)
    {
        const double D=I*.14;
        Tube(M,Foam,1.67*std::sqrt(1.-D*D),28,0.,
            {{27.4-D,-3.88+D*.2,154.6+D},{27.25-D,-3.85+D*.2,154.75+D}});
    }
    return M;
}
}
