// №63. Сцена к +X. На стойке Царёва лежит телефон, две пары рук
// в первом ряду поворачиваются вокруг плеча. Все размеры в см UE.
#pragma once
#include "PosadkaSoloRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaSolo
{
enum Prop {Hall,Marquee,Lead,Guest,Front,Phone,Counter,Paid,Free,Refund,Ring,Ticket,Channel,Left,Right,Total};
using PosadkaFirst::Point;
inline constexpr Point Display{43.,-101.,111.},Key{40.56,-95.61,112.034};
inline int Screen(const Take& V)
{
    if (V.Now==Phase::Call || V.Now==Phase::Review) return Ring;
    if (!V.Pick || (V.Now==Phase::Till && V.T<.86)) return Counter;
    return V.Pick==3 ? Refund:V.Pick==2 ? Free:Paid;
}
inline bool Visible(const Take& V,int Item)
{
    if (Item>=Counter && Item<=Ring) return Screen(V)==Item;
    if (Item==Ticket) return V.Stub;
    if (Item==Channel) return V.Shared;
    return Item>=0 && Item<Total;
}
inline Point Place(const Take&,int Item)
{
    if (Item==Phone || (Item>=Counter && Item<=Ring)) return Display;
    if (Item==Left || Item==Right) return {288.,Item==Left ? -79.:79.,59.};
    return {};
}
inline double Pitch(const Take& V,int Item)
{
    if (Item!=Left && Item!=Right) return 0.;
    using PosadkaFace::Beat;
    const bool Early=Item==Left;
    const float T=float(V.T)-(Early ? .08f:.32f);
    const float Lift=V.Now==Phase::Verse ? Beat(T,4.37f,5.67f,8.21f,9.22f):
        V.Now==Phase::Till && V.Pick==3 && Early ? Beat(T,1.87f,2.87f,3.58f,4.61f):0.f;
    const double Wave=std::sin(T*5.236+(Early ? 0.:.38));
    return (Early ? 54.:58.)-Lift*(53.+9.*Wave);
}
// На долю приходится 0,6 с. Во время игры выделяем три команды,
// в куплете два прибора чередуют акценты. Свет на глазах постоянный.
inline float Dimmer(const Take& V,int I)
{
    using PosadkaFace::Beat;
    if (I<2 || I==4 || I==7) return 1.f;
    const bool Second=I==3 || I==6;
    const float T=float(V.T);
    if (I==8) return V.Now==Phase::Call ? 1.f:.25f;
    if (V.Now!=Phase::Verse && V.Now!=Phase::Live)
        return I>=5 ? .12f:V.Now==Phase::Call ? .32f:.65f;
    float Cue=0;
    if (V.Now==Phase::Live)
        for (int J=0;J<3;++J)
            Cue+=Beat(T-float(Take::Beat(J)),-.42f,-.02f,.035f,.42f)*(Second==(J==1) ? 1.f:.24f);
    else
    {
        const float U=std::fmod(T+(Second ? 0.f:.6f),1.2f);
        Cue=Beat(U,.02f,.31f,.34f,1.13f)*(Second && !V.Shared ? .28f:1.f);
    }
    return I>=5 ? .14f+.95f*Cue:.61f+.71f*Cue;
}
}
