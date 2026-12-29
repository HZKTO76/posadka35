// Репетиция kros. Координаты в см относительно площадки, фокусное в мм.
#pragma once
#include "PosadkaCarry.h"

namespace PosadkaCarry
{
inline Shot WalkingCamera(float Seconds)
{
    // Шаг в полный рост, перевод на руки, затем реакция обоих друзей.
    // Скорости в узлах задаются в секунду. Квинтика Эрмита сохраняет их
    // на стыках и сводит ускорение к нулю с обеих сторон каждого стыка.
    struct Mark
    {
        float Time;
        Shot View,Velocity;
    };
    const Mark Keys[]={
        {0,   {{420,228,129},{-19,-7,76},31},{}},
        {4.5f,{{364,283,181},{26,-8,85},29},{{-23,0,21},{5,0,7},0}},
        {7.5f,Camera(0),{{-25,-23,0},{0,-3,10},8}},
        {10.5f,Camera(Duration),{}}
    };
    if (!(Seconds>0)) return Keys[0].View;
    if (Seconds>=Keys[3].Time) return Keys[3].View;
    const int Index=Seconds<Keys[1].Time ? 0 : Seconds<Keys[2].Time ? 1 : 2;
    const auto& A=Keys[Index];
    const auto& B=Keys[Index+1];
    const float Span=B.Time-A.Time,T=(Seconds-A.Time)/Span,U=1-T;
    const float S=T*T*T*(10+T*(-15+6*T));
    const float V=Span*T*U*U*U*(1+3*T),W=-Span*U*T*T*T*(1+3*U);
    const auto Mix=[=](auto P,auto Q,auto DP,auto DQ)
    {
        return P*(1-S)+Q*S+DP*V+DQ*W;
    };
    return {Mix(A.View.Eye,B.View.Eye,A.Velocity.Eye,B.Velocity.Eye),
            Mix(A.View.Aim,B.View.Aim,A.Velocity.Aim,B.Velocity.Aim),
            Mix(A.View.Lens,B.View.Lens,A.Velocity.Lens,B.Velocity.Lens)};
}
}
