// №93 «Сторона Б». Та же мастерская. Ход ленты считаем от часов сцены.
#pragma once
#include "PosadkaStayStage.h"
#include "PosadkaTapeSound.h"
#include "PosadkaTapeDeck.h"

namespace PosadkaTape
{
using PosadkaSummit::Take;
enum Index {Studio=PosadkaStay::Count,Supply,Pickup,Pilot,Monitor,Local,Tsarev,Utug};
inline constexpr int Count=int(Utug)+1;

inline bool Visible(const Take& V,int J)
{
    if (!V.AtTape() || J<0 || J>=Count) return false;
    if (J<Studio) return J==PosadkaBog::Walls || J==PosadkaBog::Driver;
    const double Ms=1000.*V.TapeTime()+1.e-4;
    if (J==Pilot) return V.CopyTape && Ms>=Foley::StartMs && Ms<Foley::CopyStopMs;
    if (J==Local) return V.TapeCue()==49 && Ms>=Foley::EarlyStopMs;
    if (J==Tsarev) return V.CopyTape && Ms>=Foley::FirstMarkMs;
    if (J==Utug) return V.TapeCue()==51 && Ms>=Foley::SecondMarkMs;
    return true;
}

// Интеграл линейного разгона и торможения. По нижней кромке лента
// уходит вправо со скоростью 4,76 см/с. После щелчка остаётся конечная фаза.
inline double Travel(const Take& V)
{
    const double Length=.001*((V.CopyTape ? Foley::CopyStopMs:Foley::EarlyStopMs)-Foley::StartMs);
    const double T=std::clamp(V.TapeTime()-.001*Foley::StartMs,0.,Length);
    constexpr double Rise=.132,Fall=.028;
    const double Brake=std::max(0.,T-Length+Fall);
    return 4.76*(T<Rise ? .5*T*T/Rise:T-.5*Rise-.5*Brake*Brake/Fall);
}

template<class Prop> inline Prop Motion(const Take& V,int J)
{
    if (!V.AtTape() || (J!=Supply && J!=Pickup)) return {};
    const double R=J==Supply ? 1.69:1.37;
    const double Roll=(J==Supply ? 0.:37.)-Travel(V)*180./(std::numbers::pi*R);
    return {{ReelX,J==Supply ? -ReelY:ReelY,ReelZ},0.,0.,Roll};
}

inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double T=V.TapeTime()+1.e-6;
    if (T<1.95) return {{-40.+T,-3.+2.*T,100.8},{-9.35,3.3,97.77},49.,1130};
    if (T<4.15) return {{-277.+9.*T,112.-14.*T,151.-2.*T},{-13.,-8.,104.},74.,1131};
    // Нижняя строка выше края деки даже в конце наезда.
    const double U=PosadkaSummit::Smooth((T-4.15)/1.85);
    return {{-66.+10.*U,4.-4.*U,121.},{26.,0.,115.8},48.,1132};
}
}
