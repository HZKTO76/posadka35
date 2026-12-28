#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaDamage::SideKerb
{
struct Support { double Reach=0.,X=0.,Z=0.; };

// Метры. Rise — центр над дорогой, Height — верх бордюра. Нормаль
// направлена к стенке, Y наружу на обоих бортах. Camber поднимает
// наружный край. X и Z до развала, относительно ступицы.
inline Support Envelope(int Variant,double Width,double Scale,double Flange,bool Custom,bool Bare,
                        double Rise,double Height,double Camber,double NX,double NY,double Drop=0.)
{
    Support Best;
    if (!(Scale>0. && Width>0. && NY>0. && Rise>0. && Height>0.)) return Best;
    const double S=std::sin(Camber),C=std::cos(Camber);
    if (C<.5) return Best;
    const double Q=std::hypot(NX,NY*S),K=Q>1.e-10 ? -NY*S/Q : -1.;
    const double Axial=Width/(Variant ? .08925 : .102);
    // Drop = .2808*Scale*Collapse, как в MaterialDrop.
    const double Loss=Drop;
    const double Floor=.2848*Scale-Loss;
    const auto Smooth=[](double V){ const double T=std::clamp(V,0.,1.);return T*T*(3.-2.*T); };
    const auto At=[&](double R,double Y)
    {
        const double Low=std::max(-R,(-Rise-Y*S)/C),High=std::min(R,(Height-Rise-Y*S)/C);
        if (High<Low-1.e-10) return;
        const auto Sample=[&](double Z,double U)
        {
            const double X=std::copysign(std::sqrt(std::max(0.,R*R-Z*Z)),NX);
            const double Reach=NX*X+NY*(U*C-Z*S);
            if (Reach>Best.Reach) Best={Reach,X,Z};
        };
        const double Cut=(Drop>0. && !Bare) ? std::max(Low,-Floor) : Low;
        if (High<Cut-1.e-10) return;
        Sample(std::clamp(K*R,Cut,std::max(High,Cut)),Y);
        if (Drop<=0. || Bare || Cut>=.035*Scale-Floor) return;
        // Дополнительная опора сжатого плеча. Максимум на пятне,
        // в полосе 35 мм TYRE_CONTACT или у верхней границы стенки.
        const double Bulge=std::min(.0128,.31*Loss/Scale)*Axial*Smooth((Y/Axial-.04)/.043);
        const double Start=std::max(-Floor,std::max(-R,(-Rise-(Y+Bulge)*S)/C));
        if (Start>High) return;
        const auto Side=[&](double Z)
        {
            const double U=Y+Bulge*Smooth(1.-(Floor+Z)/(.035*Scale));
            const double Bottom=std::max(-R,std::max(-Floor,(-Rise-U*S)/C));
            const double Lip=std::min(R,(Height-Rise-U*S)/C);
            if (Bottom<=Lip) Sample(std::clamp(Z,Bottom,Lip),U);
        };
        Side(Start);
        if (Start<.008*Scale-Floor && High>.008*Scale-Floor) Side(.008*Scale-Floor);
        if (High<.035*Scale-Floor) Side(High);
    };
    // Сменные профили различаются. Берём базовый обод и плечо 204 мм.
    const bool Wide=!Variant || Custom;
    double PrevR=0.,PrevY=0.;
    const auto Ring=[&](double Radius,double Out)
    {
        const double R=Radius*Scale,Y=Out*Axial;
        const double D=Rise+PrevY*S-PrevR*C-Height;
        if (PrevR>0. && D>0. && Rise+Y*S-R*C<=Height)
        {
            // При параллельной стенке первый доступный пояс часто
            // попадает между кольцами. Берём сечение на верхнем ребре.
            const double T=D/((R-PrevR)*C-(Y-PrevY)*S);
            At(PrevR+(R-PrevR)*T,PrevY+(Y-PrevY)*T);
        }
        At(R,Y);
        PrevR=R;PrevY=Y;
    };
    if (Bare)
    {
        // Только несущая кромка. Вентиль и колпак не несут нагрузку.
        const bool Whole=Variant==1 || Variant==6 || Variant==8 || Variant==10 ||
                         Variant==11 || Variant==19 || Variant==21;
        if (Wide) Ring(Flange-.003,.0945);
        else if (!Whole) Ring(Flange-.0026,.0805);
        Ring(Flange-.001,Wide ? .093 : Whole ? .0805 : .0796);
        Ring(Flange,Wide ? .086 : .07525);
        return Best;
    }
    const bool Large=Flange>.21;
    const double W=Wide ? 8./7. : 1.;
    Ring(Large ? .24760 : .23110,.08925*W);
    Ring(Large ? .25236 : .23796,.08750*W);
    Ring(Large ? .26868 : .26148,.08680*W);
    Ring(Large ? .27232 : .26800,.08520*W);
    Ring(Large ? .27444 : .27300,.08290*W);
    Ring(.27795,.07840*W);
    Ring(.28145,.07200*W);
    return Best;
}
}
