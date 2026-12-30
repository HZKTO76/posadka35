// Парный разговор после Tab. Углы в локальном базисе героя UE, вправо и вверх.
#pragma once
#include "PosadkaReunionPose.h"

namespace PosadkaReunion
{
// Реплики отсчитываются от смены героя, отдельно от фазы его занятия.
// Сначала переводим глаза, затем доворачиваем голову. Туловище, руки
// и положение актёра остаются под управлением исходного жеста и походки.
inline void Look(bool First,bool Utug,float Seconds,float Yaw,float Pitch,float Blend,
                 PosadkaDuoPose::Layer& Layer,int Beat=0,float GestureSeconds=0.f)
{
    if (!(Seconds>0.f && Seconds<6.f) || !std::isfinite(Yaw) || !std::isfinite(Pitch) ||
        !std::isfinite(Blend) || Blend<=0.f) return;
    using Gesture::Ramp;
    using Gesture::Window;
    // Не пытаться смотреть за спину или на другой этаж.
    const float Weight=std::min(Blend,1.f)*(1.f-Ramp((std::abs(Yaw)-1.58f)/.65f))*
                       (1.f-Ramp((std::abs(Pitch)-.43f)/.32f));
    if (Weight<=0.f) return;
    float Start=(First ? 2.03f:.15f)+(Utug ? 0.f:.085f);
    // Подождать, пока ладонь отойдёт от виска или закончится ритм.
    // При Tab в середине движения отсчитываем только его остаток.
    if (First && (Beat==4 || Beat==5))
    {
        const float Entry=std::max(0.f,GestureSeconds-Seconds);
        Start=std::max(Start,(Beat==4 ? 2.90f:2.94f)-Entry);
    }
    const float Eyes=Weight*Window(Seconds,Start,Start+.24f,5.36f,5.92f);
    const float Head=Weight*Window(Seconds,Start+.115f,Start+.89f,5.25f,5.99f);
    if (Head<=0.f && Eyes<=0.f) return;

    auto& P=Layer.Posture;
    const float Side=std::clamp(Yaw,-1.06f,1.06f)-P.Shoulders;
    const float Up=std::clamp(Pitch,-.20f,.18f);
    // Собеседник коротко кивает до своей реплики, герой — услышав ответ.
    const float T=Seconds-(First ? 4.25f:1.39f);
    const float Nod=(Utug ? .074f:.058f)*Window(T,0.f,.23f,.26f,.62f);
    P.Focus+=(1.f-P.Focus)*Head;
    P.Turn+=(std::clamp(Side*.81f,-.83f,.83f)-P.Turn)*Head;
    P.Pitch+=(Up*.73f-Nod-P.Pitch)*Head;
    Layer.EyeYaw+=(std::clamp(Side-P.Turn,-.247f,.247f)-Layer.EyeYaw)*Eyes;
    Layer.EyePitch+=(std::clamp(Up-P.Pitch,-.084f,.084f)-Layer.EyePitch)*Eyes;
}
}
