// «Минус один». Царёв стоит лицом к правой двери. Координаты P35G в метрах.
// В обоих дублях до конца окна отпускания E играется одно и то же движение.
#pragma once
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"

namespace PosadkaDitch
{
// Поворот двери и поза используют одну угловую траекторию. Знак UE.
inline float DoorYaw(bool Success,float Seconds)
{
    if (!Success || !std::isfinite(Seconds)) return 0.f;
    const float U=std::clamp((Seconds-2.55f)/.60f,0.f,1.f);
    return -.226892803f*U*U*(3.f-2.f*U);
}

namespace Latch
{
using PosadkaReunion::Gesture::Window;
inline float Weight(float T,float Blend)
{
    return T>0 && T<4.f && std::isfinite(Blend) ? std::clamp(Blend,0.f,1.f):0.f;
}

struct Effort
{
    float Brace,Tug,Free,Stuck;
    Effort(bool Success,float T)
        : Brace(Window(T,.14f,1.28f,2.77f,3.91f)),
          Tug(Window(T,1.79f,2.015f,2.09f,2.51f)),
          Free(Success ? Window(T,2.55f,2.94f,3.14f,3.94f):0.f),
          Stuck(Success ? 0.f:Window(T,2.55f,2.85f,3.13f,3.81f)) {}
};
}

inline void Perform(bool Success,float Seconds,float Blend,PosadkaDuoPose::Layer& Layer)
{
    using Latch::Window;
    const float W=Latch::Weight(Seconds,Blend);
    if (!W) return;
    const float T=Seconds;
    const Latch::Effort E(Success,T);
    // Взгляд на ручку опережает наклон корпуса. После рывка
    // Царёв поднимает глаза к пассажиру или снова проверяет защёлку.
    const float Look=W*Window(T,.02f,.32f,3.23f,3.77f);
    const float Head=W*Window(T,.06f,.65f,3.27f,3.96f);
    auto& P=Layer.Posture;
    P.Focus+=Head*(1-P.Focus);
    P.Shoulders+=W*(.078f*E.Brace-.117f*E.Tug-.124f*E.Free);
    P.Lean+=W*(-.030f*E.Brace+.046f*E.Free);
    P.Turn+=Head*(-.151f+.224f*E.Free-P.Turn);
    P.Pitch+=Head*(-.31f+.091f*E.Tug+.25f*E.Free-.103f*E.Stuck-P.Pitch);
    Layer.EyeYaw+=Look*(-.094f+.212f*E.Free-Layer.EyeYaw);
    Layer.EyePitch+=Look*(-.123f+.18f*E.Free-.045f*E.Stuck-Layer.EyePitch);
}

inline void Hands(bool Success,float Seconds,float Blend,float* Bones)
{
    using Latch::Window;
    using PosadkaReunion::Gesture::Reach;
    const float W=Latch::Weight(Seconds,Blend);
    if (!Bones || !W) return;
    const float T=Seconds;
    const Latch::Effort E(Success,T);
    // Наклон от поясницы, опора ног остаётся у двери. Правой ладонью
    // упираемся в стекло, левой выбираем люфт заевшей ручки.
    const float Load=Window(T,1.02f,1.71f,1.80f,2.06f);
    const float Bend=.46f*E.Brace+.044f*Load-.078f*E.Tug-.18f*E.Free+.025f*E.Stuck;
    if (Bend!=0) PosadkaFirst::Bow(Bones,W*Bend);
    using PosadkaRig::Vec;
    const auto Chest=PosadkaReunion::Gesture::Get(Bones,2);
    // Точки на двери заданы относительно стоп. Компенсируем дыхание и
    // наклон грудной клетки. В начале шага ограничиваем разгибание локтя.
    const auto Local=[&](Vec P)
    {
        return Vec{P.Dot(Chest.Rotate({1,0,0})),P.Dot(Chest.Rotate({0,1,0})),P.Dot(Chest.Rotate({0,0,1}))};
    };
    const auto Wrist=[&](float Side,Vec P)
    {
        const Vec Shoulder{.1803f*Side,1.383f,-.005f};
        const auto D=Local(P+Chest.Point({})*(-1))+Shoulder*(-1);
        return Shoulder+D*(.536f/std::max(.536f,std::sqrt(D.Size2())));
    };
    const float Right=W*Window(T,.13f,1.13f,2.81f,3.86f);
    if (Right>0)
    {
        // Сначала поднять кисть над поясной линией двери, только потом
        // подвести к стеклу. На обратном пути сначала отвести пальцы.
        const float Press=Window(T,.93f,1.49f,2.27f,2.75f);
        Reach(Bones,-1,Wrist(-1,{-.226f,1.050f,.345f+.162f*Press-.084f*E.Free}),
            Local({.067f,.534f,.843f}),Local({-.094f,-.838f,.538f}),Right,-.36f);
    }
    const float Left=W*Window(T,.32f,1.52f,3.21f,3.96f);
    if (Left>0)
    {
        const float Pull=E.Tug;
        const float Angle=-DoorYaw(Success,T);
        const float C=std::cos(Angle),S=std::sin(Angle);
        const auto Turn=[&](Vec P){return Vec{C*P.X+S*P.Z,P.Y,C*P.Z-S*P.X};};
        // Ось передней двери (85,80) относительно стоп (25,138) в кузове.
        const Vec Pin{-.60f,0,.58f};
        const float Withdraw=Success ? PosadkaReunion::Gesture::Ramp((T-3.19f)/.30f):0.f;
        const Vec Grip{.349f-.016f*Pull,.913f+.025f*Pull,.398f-.034f*Pull-.067f*Withdraw};
        Reach(Bones,1,Wrist(1,Pin+Turn(Grip+Pin*(-1))),
            Local(Turn({.429f,-.422f+.09f*Pull,.832f})),Local(Turn({.879f,.467f,.1f})),
            Left,-.17f);
    }
}

// Сгиб пальцев в системе движущейся ручки. P после скиннинга в см UE.
// У запястья нулевой вес. Поперечный профиль сохраняет толщину пальцев.
inline void Grip(bool Success,float T,const PosadkaRig::Vertex& V,PosadkaRig::Vec& P)
{
    if (!(T>1.01f && T<3.57f) || V.P.X<.08f || V.P.X>.27f) return;
    const float Reach=83.8f-100.f*V.P.Y;
    if (Reach<5.f || Reach>22.f) return;
    const int Joint=V.Joint[std::max_element(V.Weight,V.Weight+4)-V.Weight];
    if (Joint!=7 && Joint!=8 && Joint!=21 && Joint!=23) return;
    const float Hold=Latch::Window(T,1.01f,1.49f,3.19f,3.57f);
    using PosadkaReunion::Gesture::Ramp;
    const float A=DoorYaw(Success,T),C=std::cos(A),S=std::sin(A);
    const float X=85.f+(P.Y-60.f)*C+(58.f-P.X)*S;
    const float Y=80.f-(P.Y-60.f)*S+(58.f-P.X)*C;
    const float Fan=100.f*V.P.Z+.5f;
    const float Thumb=Ramp((Fan-6.2f)/1.7f);
    const float W=Hold*Ramp((Reach-6.f+Thumb*2.f)/8.f);
    const float D=Reach-17.5f;
    const float Thick=100.f*V.P.X-15.51f+.29f*D+.16f*Fan;
    const float Across=-13.7f+.81f*Fan+.08f*D;
    // Подушечки заходят вниз с верхней кромки. Большой палец
    // прижимается с другой стороны, сохраняя исходное положение ногтя.
    const float Arc=83.38f+.099f*D*D+.68f*Thick;
    const float Height=83.43f-.84f*D+.08f*Fan+.16f*Thick;
    const float U=X+W*(Across-X-Thumb*2.04f);
    const float Depth=Y+W*((1-Thumb)*Arc+Thumb*(Y+.74f)-Y);
    const float Z=P.Z+W*((1-Thumb)*Height+Thumb*(P.Z-3.53f)-P.Z);
    // Плавный предел по наружному хрому без защёлкивания координаты.
    const float G=Depth-82.61f;
    const float Damped=82.61f+.5f*(G+std::sqrt(G*G+.0064f));
    P={58.f-(U-85.f)*S-(Damped-80.f)*C,60.f+(U-85.f)*C-(Damped-80.f)*S,Z};
}

inline PosadkaFace::Cue Face(bool Success,float Seconds)
{
    using Latch::Window;
    const float T=Seconds;
    if (!(T>0 && T<4.f)) return {};
    const Latch::Effort E(Success,T);
    const float Breath=Window(T,1.24f,1.76f,1.90f,2.42f);
    PosadkaFace::Cue C;
    C.Brow=-.31f*E.Brace-.23f*Breath+.37f*E.Free-.20f*E.Stuck;
    C.Tension=.26f*E.Brace+.44f*Breath+.21f*E.Tug+.28f*E.Stuck;
    C.Squint=.16f*E.Brace+.59f*Window(T,1.803f,1.883f,1.92f,2.13f)+.18f*E.Stuck;
    C.Jaw=.116f*Window(T,.5f,1.02f,1.38f,1.73f)+.21f*E.Tug+.18f*E.Free;
    return C;
}
}
