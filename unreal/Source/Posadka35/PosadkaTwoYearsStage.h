// №93, исход 7. После ночной реки — холодное утро у проходной.
// Мир в сантиметрах. Время отсчитывается от первого кадра у ворот.
#pragma once
#include "PosadkaTwoYearsPose.h"
#include "PosadkaSpareStage.h"

namespace PosadkaTwoYears
{
using PosadkaFirst::Shot;
inline Mark Car(int Index,const PosadkaFirst::Point* Local=nullptr)
{
    // Те же девять узлов Читырки, что на стоянке в №45. Поворот -90°.
    const auto M=PosadkaSpare::Car(Index,Local);
    return {640.f+(M.Y+233.f),-70.f-(M.X-150.f),M.Z,-90.f};
}
inline double Open(double T)
{
    const double X=std::clamp((T-.4)/1.6,0.,1.);
    return X*X*(3.-2.*X);
}
inline float Indicator(double T)
{
    // Первый и второй отклик центрального замка, короткое гашение нити.
    const double Age=T-(T>=10.54 ? 10.54:10.22);
    if (Age<0. || Age>=.20) return 0.f;
    return float(std::min({1.,Age/.022,(.2-Age)/.08}));
}
template<class L> inline constexpr auto Lamps()
{
    return std::array<L,7>{{
        {{1275.,-1270.,907.},1.f,.735f,.48f,295000.f,3500.f,false},
        {{-128.,0.,251.},.78f,.925f,1.f,1800.f,620.f,false},
        {{94.,451.,841.},.57f,.759f,1.f,53700.f,2100.f,false},
        {{61.,0.,262.},1.f,.76f,.5f,1090.f,445.f,false},
        {{728.,788.,270.},1.f,.85f,.68f,14700.f,1430.f,false},
        {{576.,-278.,63.},1.f,.315f,.051f,1700.f,183.f,false},
        {{704.,-278.,63.},1.f,.315f,.051f,1700.f,183.f,false}
    }};
}
inline Shot Camera(double T)
{
    const auto A=Where(T,false), B=Where(T,true);
    if (T<3.24) return {{391.-46.*T,-95.+20.*T,99.+10.*T},{-32.,0.,122.},50.,1108};
    if (T<4.54) return {{250.+11.*(T-3.24),-84.,155.},{B.X,0.,153.},32.,1109};
    if (T<5.96) return {{328.+56.*(T-4.54),-89.,149.},{A.X,A.Y,150.},38.,1110};
    if (T<6.98) return {{345.,-394.+34.*(T-5.96),117.},{354.,0.,105.},64.,1111};
    if (T<7.86) return {{344.+25.*(T-6.98),-94.,134.},{366.,0.,127.},49.,1112};
    if (T<9.44) return {{385.+24.*(T-7.86),-177.,147.},{366.,0.,148.},57.,1113};
    // В последнем проезде сначала видна машина, потом оба друга и огни.
    const double D=T-9.44;
    return {{121.-36.*D,-448.-47.*D,143.+19.*D},{499.,-63.,98.},63.,1114};
}
}
