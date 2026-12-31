// №64. Одни часы для движения конверта, замершего отражения и обеих
// шкал времени. Кнопки пульта движутся независимо от экранного времени.
#pragma once
#include "PosadkaCinemaRun.h"
#include "PosadkaExpression.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaCinema
{
using PosadkaFirst::Point;
enum Prop {Hall,Machine,Table,Disk,Screen,Packet,Giver,Signer,Glint,Music,Mirror,Cursor,
           Stop,Unit,Decimal=Unit+5,Total=Decimal+10};

inline double Tape(const Take& V)
{
    if (V.Now==Phase::Play) return V.Friend && V.Hit ? 3.6:V.T;
    if (V.Now==Phase::Found) return V.Friend ? 3.6:4.8;
    if (V.Now==Phase::Miss && !(V.Friend && (V.Seen&2))) return 4.8;
    return V.Seen&2 ? 3.6:V.Seen ? 4.8:0.;
}
inline bool Visible(const Take& V,int Item)
{
    if (Item<0 || Item>=Total) return false;
    const int Tick=std::clamp(int(10.*Tape(V)+1.e-5),0,48);
    if (Item>=Decimal) return Item==Decimal+Tick%10;
    if (Item>=Unit) return Item==Unit+Tick/10;
    if (Item==Stop) return V.Now!=Phase::Play || (V.Friend && V.Hit);
    if (Item==Glint) return Tape(V)>3.41 && Tape(V)<3.59;
    return true;
}
inline double Pitch(const Take&,int Item){return Item==Disk ? -90.:0.;}
inline double Level(const Take& V,bool Friend)
{
    if (V.Now==Phase::Play && Friend==V.Friend)
    {
        if (!V.Hit) return 0.;
        return PosadkaFace::Ramp(float(V.T-V.Lock),0.f,.48f);
    }
    return V.Seen&(Friend ? 2:1) ? 1.:0.;
}
inline Point Lever(const Take& V,bool Friend)
{
    return {60.-12.*Level(V,Friend),Friend ? 31.:-31.,77.17};
}

// Условная глубина внутри экрана. Сначала конверт подают со стороны
// камеры, затем он и перстень движутся жёсткой парой в отражении.
inline Point Place(const Take& V,int Item)
{
    using PosadkaFace::Ramp;
    const float T=float(Tape(V));
    const double In=Ramp(T,.08f,1.59f),Out=Ramp(T,1.68f,3.48f);
    const double Back=Ramp(T,1.61f,2.83f);
    const double Shake=PosadkaFace::Beat(T,4.01f,4.29f,4.36f,4.59f);
    const double Y=-45.+78.*Out+6.*Shake,Z=124.+18.*Out+4.*Shake;
    switch (Item)
    {
    case Disk:return {51.,-66.,77.03};
    case Packet:return {799.,Y-88.*(1.-In),Z-17.*(1.-In)};
    case Giver:return {779.,-142.-88.*(1.-In)-149.*Back,103.-17.*(1.-In)-19.*Back};
    case Signer:return {779.,Y+97.+167.*(1.-In),Z+21.+9.*(1.-In)};
    case Glint:return {766.8,Y+68.7+3.2*Ramp(T,3.41f,3.59f),Z+21.2};
    case Music:case Mirror:return Lever(V,Item==Mirror);
    case Cursor:return {58.,V.Friend ? 18.:-18.,77.};
    default:return {};
    }
}
inline Point Emblem(const Take& V)
{
    auto P=Place(V,Signer);
    P.X-=12.14;P.Y-=23.;P.Z-=6.;
    return P;
}
}
