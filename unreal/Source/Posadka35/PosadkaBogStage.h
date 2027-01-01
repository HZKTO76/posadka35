// №93, «Болото». В боксе остаётся только то, что Утюг успел передать.
#pragma once
#include "PosadkaFirstCamera.h"
#include "PosadkaSummitRun.h"
#include "PosadkaBogSound.h"

namespace PosadkaBog
{
using PosadkaSummit::Take;
enum Index {Walls,Studio,Driver,Background,Offline,Track,Needle,Playing,Stored,Read,Sent,Count};

inline bool Visible(const Take& V,int J)
{
    if (!V.AtBog() || J<0 || J>=Count) return false;
    if (J<Offline) return true;
    if (J==Offline || !V.Feed) return !V.Feed && J==Offline;
    const double Ms=1000.*V.BogTime()+1.e-4;
    if (J==Track) return true;
    if (J==Needle || J==Playing) return Ms>=Foley::StartMs && Ms<Foley::SaveMs;
    if (J==Stored) return Ms>=Foley::SaveMs;
    if (J==Read) return V.Delivery()>=43 && Ms>=Foley::RomaMs;
    return V.Delivery()==44 && Ms>=Foley::CaseMs;
}
inline double Position(const Take& V)
{
    return std::clamp((1000.*V.BogTime()-Foley::StartMs)/(Foley::SaveMs-Foley::StartMs),0.,1.);
}
template<class Prop> inline Prop Motion(const Take& V,int J)
{
    if (!V.AtBog() || !V.Feed) return {};
    const double U=Position(V);
    if (J==Needle) return {{0.,48.*U-24.,0.}};
    // Ход диффузора ограничен подвесом. Медленная огибающая, без биения частоты кадров.
    if (J==Driver && U>0. && U<1.)
    {
        const auto& P=Foley::Peaks();
        const double F=U*(P.size()-1);
        const auto K=std::min(std::size_t(F),P.size()-2);
        const double Amp=P[K]+(P[K+1]-P[K])*(F-K);
        return {{.18*Amp*std::sin(U*2.*3.141592653589793*48.),0.,0.}};
    }
    return {};
}
inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double T=V.BogTime();
    if (T<1.28) return {{-27.+T*2.,-69.+T*6.,110.},{7.,-56.,104.},58.,1119};
    // Пустые стулья и два выстрела из ближнего монитора.
    if (T<4.) return {{-249.-T*9.,101.-T*13.,135.+T*2.},{15.,-13.,109.},80.,1120};
    return {{-68.+(T-4.)*2.,-8.+(T-4.)*2.,118.},{26.,0.,115.},49.,1121};
}
}
