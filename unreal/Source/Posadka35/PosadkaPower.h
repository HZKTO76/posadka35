// Множители из mods() в js/tune.js. Физика получает только открытые ползунки.
// Мастер сдвигает их при редактировании, второй раз его не применяем.
#pragma once

#include "PosadkaPerf.h"

namespace PosadkaDrive
{
struct Tuning
{
    double Engine, FinalDrive, ShiftTime;
    double Grip, FrontGrip, RearGrip, Traction, Differential, Lock, Launch, Control;
    double Response, Range, Stability, Counter, Breakaway;
    double Brake, Abs, Bias, Hand;
    double Springs, Damping, Bar, Downforce, Drag;
    double Nitrous, Duration, Recharge;

    Tuning(const PosadkaPerf::Build& E,double CamberFront,double CamberRear,
           double TrackFront,double TrackRear,double Wing,double Canards)
    {
        const auto& L=E.Level;
        const auto H=[&](int I){return E.H(I);};
        constexpr double Rubber[]={0,.055,.09,.13}, Clutch[]={1,.74,.5,.32};
        constexpr double Charge[]={0,1,1.22,1.45}, Capacity[]={1,1,1.25,1.5}, Fill[]={1,1,1.2,1.45};
        Engine=E.Power();
        FinalDrive=3.9*(1-.15*(Engine-1)/.9);
        ShiftTime=Clutch[L[11]];
        Grip=(1+Rubber[L[15]])*(1+.08*H(12))*(1+.008*(L[13]+L[18]));
        const auto Camber=[](double Tilt)
        {
            const double D=Tilt/.20;
            return 1+.03*D*(1-1.7*std::max(0.,D));
        };
        FrontGrip=(1-.05*H(1))*Camber(CamberFront);
        RearGrip=(1-.06*H(2))*Camber(CamberRear);
        Traction=1+.010*L[13]+.014*L[14]+.010*L[15];
        Control=1-.07*L[14];
        Differential=H(8)<0 ? std::max(.02,1+H(8)) : 1+.28*H(8);
        Lock=std::max(0.,H(8));
        Launch=H(7);
        Response=1+(H(3)>0 ? .75 : .45)*H(3);
        Range=1+(H(4)>0 ? .34 : .24)*H(4);
        Stability=1+.75*H(6);
        Counter=1+.22*H(6);
        Breakaway=H(5);
        Brake=(1+.07*L[16])*(1+.35*H(10));
        Abs=std::min(.8,.35+.09*L[16]+.28*std::max(0.,H(10)));
        Bias=.12*H(11);
        Hand=(1+.18*L[17])*(1+.75*H(13));
        Springs=(1+.08*L[13])*(1+.45*H(14));
        Damping=std::sqrt(Springs)*(1+.05*L[13]);
        Bar=(1+.35*L[18])*(1+.9*H(15))*(1+.15*(TrackFront+TrackRear)/8.5);
        Downforce=(H(9)>0 ? .75 : .30)*H(9)+Wing+Canards;
        Drag=.07*H(9)+Wing*.10+Canards*.04;
        Nitrous=Charge[L[12]]*(1+.45*H(16));
        Duration=4*Capacity[L[12]]*(1-.42*H(16));
        Recharge=Fill[L[12]]/28.;
    }
};
}
