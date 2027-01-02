// №68. Приёмник прямого эфира и два фейдера на том же пульте ДК, что в №51.
#pragma once
#include "PosadkaLeftRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaLeft
{
using Site=PosadkaFirst::Point;
// Для сравнения первые два слоя сохраняют помещение и стол №51.
enum Prop {Booth,Table,Receiver,Mike,Notes,RightKey,LeftKey,TrackLamp,Cursor,ReturnLamp,Total};

namespace Controls
{
inline float Grip(const Take& V)
{
    const float T=float(V.T);
    if (V.Now==Phase::Listen) return PosadkaFace::Beat(T,.02f,.54f,3.67f,4.45f);
    if (V.Now==Phase::Verse && V.Pick!=2) return PosadkaFace::Beat(T,.02f,.54f,1.78f,2.35f);
    return 0.f;
}
inline float Throw(const Take& V)
{
    const float T=float(V.T);
    if (V.Now==Phase::Listen) return PosadkaFace::Beat(T,.56f,1.25f,2.89f,3.65f);
    if (V.Now==Phase::Verse && V.Pick!=2) return PosadkaFace::Beat(T,.56f,1.05f,1.26f,1.76f);
    return 0.f;
}
// Предпрослушивание идёт на локальный вход. Индикатор ответа
// Утюга до отправки не зажигается.
inline float Monitor(const Take& V)
{
    if (V.Now!=Phase::Choose || !V.Preview) return 0.f;
    using PosadkaFace::Beat;
    const float T=float(V.T);
    if (V.Bell) return Beat(T,.40f,.44f,.54f,.81f);
    return Beat(T,.40f,.46f,.54f,.91f)+Beat(T,1.20f,1.26f,1.34f,1.79f);
}
inline float Answer(const Take& V)
{
    using PosadkaFace::Beat;
    // Посылка сигнала в третьем такте куплета и ответ в первом такте
    // возврата совпадают по фазе с Foley::Send и Foley::RoofHit.
    const bool Send=V.Now==Phase::Verse && V.Pick==3 && (V.Bell || V.Gate);
    if (!Send && V.Now!=Phase::Reply) return 0.f;
    const float T=float(Send ? V.T-2.*Seconds:V.T);
    if (Send && V.Bell) return Beat(T,.40f,.44f,.54f,.81f);
    if (V.Pick==2) return Beat(T,.04f,.26f,4.31f,5.08f);
    return Beat(T,.40f,.46f,.54f,.91f)+Beat(T,1.20f,1.26f,1.34f,1.79f);
}
inline Site TrackPos(int Track)
{
    return {61.-6.*double(Track-1),-57.1,102.56};
}
}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case RightKey:return {47.,18.,101.};
    case LeftKey:return {47.+12.*Controls::Throw(V),-18.,101.};
    case TrackLamp:return Controls::TrackPos(std::clamp(V.Playing,1,3));
    case Cursor:
    {
        const auto P=Controls::TrackPos(std::clamp(V.Playing,1,3));
        return {P.X,-54.+14.*std::clamp(V.T/(Seconds*2.),0.,1.),P.Z};
    }
    case ReturnLamp:return {93.,-48.,101.71};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I==TrackLamp) return V.Playing>0 && (V.Now==Phase::Listen || V.Now==Phase::Desk || Controls::Monitor(V)>.02f);
    if (I==Cursor) return V.Playing>0 && V.Now==Phase::Listen;
    if (I==ReturnLamp) return Controls::Answer(V)>.02f || (V.Now==Phase::Beat && V.Window());
    return I>=0 && I<Total;
}
}
