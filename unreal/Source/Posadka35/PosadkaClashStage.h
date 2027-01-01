// №92. Ось X совпадает с прямой перед съездом, Y вправо. Все положения
// в сантиметрах. В салоне камера привязана к подрессоренному кузову.
#pragma once
#include "PosadkaClashRun.h"
#include "PosadkaClashRoad.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaClash
{
using Coord=PosadkaFirst::Point;
using PosadkaFirst::Shot;
using Drive::Vehicle;
inline Coord On(const Vehicle& B,Coord P)
{
    constexpr double Rad=std::numbers::pi/180.;
    const auto Rotate=[](double& X,double& Y,double A)
    {
        const double T=X*std::cos(A)-Y*std::sin(A);
        Y=X*std::sin(A)+Y*std::cos(A);X=T;
    };
    Rotate(P.Y,P.Z,-B.Roll*Rad);
    Rotate(P.X,P.Z,B.Pitch*Rad);
    Rotate(P.X,P.Y,B.Yaw*Rad);
    return {B.X+P.X,B.Y+P.Y,B.Z+P.Z};
}
enum Piece {Coach,Pane,Flat,Crushed,Left,Right,Tyre,Patrol=Tyre+4,Count=Patrol+5};
inline Vehicle Position(const Take& V,int I)
{
    const bool Police=I>=Patrol;
    auto B=Police ? Drive::Patrol(V.ImpactAge()):Drive::Van(V.ImpactAge());
    if (I<Tyre || I==Patrol) return Road::Fit(B);
    const int J=Police ? I-Patrol-1:I-Tyre;
    const double S=J%2 ? 1.:-1.;
    const auto P=On({B.X,B.Y,0.,B.Yaw},
        {Police ? (J<2 ? 130.5:-118.5):(J<2 ? 115.:-115.),S*(Police ? (J<2 ? 72.777:73.036):73.),0.});
    return {P.X,P.Y,Road::Height(P.X,P.Y)+(Police ? 28.08:37.),
            B.Yaw+(J<2 ? B.Steer:0.),B.Spin,0.};
}
inline bool Visible(const Take& V,int I)
{
    return I==Flat ? V.ImpactAge()<.00001:I!=Crushed || V.ImpactAge()>=.00001;
}
struct Lamp
{
    Coord P;
    float R,G,B,Power,Range;
};
inline std::array<Lamp,6> Lights(const Take& V)
{
    const auto B=Position(V,Coach),D=Position(V,Patrol);
    const bool Odd=std::fmod(V.Clock, .62)<.31;
    const float Blink=Odd ? 560.f:0.f,Other=Odd ? 0.f:560.f;
    const double A=V.ImpactAge();
    const bool Pry=V.Game.Now==Phase::Pull || V.Game.Now==Phase::Jam;
    return {{
        {On(B,{-101.,0.,197.}),1.f,.77f,.51f,A>=0. && A<.19 ? 26.f:205.f,186.f},
        {On(B,Pry ? Coord{-188.,V.Game.FirstUtug ? -47.:47.,124.}:Coord{-197.,0.,172.}),
            .33f,.56f,1.f,Pry ? 81.f:V.DoorAngle()>8. ? 23.f:72.f,152.f},
        {On(B,{116.,-47.,255.}),.065f,.33f,1.f,Blink,393.f},
        {On(B,{116.,47.,255.}),.065f,.33f,1.f,Other,393.f},
        {On(D,{6.,-38.,161.}),.06f,.23f,1.f,Other,430.f},
        {On(D,{6.,38.,161.}),1.f,.035f,.018f,Blink,430.f}
    }};
}
inline Shot Camera(const Take& V)
{
    const auto B=Position(V,Coach);
    const double A=V.ImpactAge(),T=V.T,S=V.Game.FirstUtug ? 1.:-1.;
    const auto Local=[&](Coord Eye,Coord Target,double Lens,int Id)->Shot
    {
        return {On(B,Eye),On(B,Target),Lens,Id};
    };
    if (A< -2.72)
        return Local({-1475.+114.*V.Clock,-958.,606.-75.*V.Clock},{-365.,-121.,62.},64.,1001);
    if (A< -1.14)
        return Local({-49.,4.-6.*(A+2.),177.},{-142.,0.,178.},91.,1002);
    if (A<.47 || (V.Game.Now==Phase::Brace && !V.Game.Tried && V.Game.T+1.e-6<V.Game.End()))
    {
        const double Jolt=A<=0. ? 0.:18.*std::sin(36.*A)*std::exp(-7.*A);
        return Local({211.-147.*A,-758.+78.*A,217.-75.*A+Jolt},{-105.,-114.,108.},62.,1003);
    }
    if (V.Game.Now==Phase::Brace || (V.Game.Now==Phase::Pass && T<.64))
    {
        // Успешный хват переводит взгляд на опорную руку. При промахе
        // в кадре остаётся проход, откуда напарник подхватывает друга.
        const double Q=std::clamp((A-.55)/1.02,0.,1.);
        const double U=Q*Q*(3.-2.*Q);
        if (!V.Game.Caught)
            return Local({-49.,-3.*S,182.-8.*U},{-139.,S*8.,178.-9.*U},92.,1004);
        return Local({-198.,-16.*S,176.-30.*U},
            {-135.-30.*U,S*(49.-4.*U),177.-44.*U},83.-19.*U,1004);
    }
    if (V.Game.Now==Phase::Pass)
        return Local({-57.,19.*S,179.-std::min(T,3.)*2.},{-137.,-53.*S,181.},66.,1005);
    if (V.Game.Now==Phase::Pull || V.Game.Now==Phase::Jam)
        return Local({-196.,-61.*S,(S>0. ? 125.:145.)+std::min(V.PullAge(),1.)*5.},
                     {-186.,-16.*S,S>0. ? 113.:130.},92.,1006);
    if (V.Game.Now==Phase::Door || (V.Game.Now==Phase::Corner && T<1.05))
    {
        const double U=V.Game.Now==Phase::Door ? T:1.65+T;
        return Local({-708.-41.*U,101.-53.*U,106.+21.*U},{-263.-34.*U,0.,109.},63.,1007);
    }
    const double U=V.Game.Now==Phase::Corner ? T-1.05:1.75+T;
    return Local({-866.+23.*U,-130.-16.*U,236.-17.*U},{-286.,-156.,106.},69.,1008);
}
}
