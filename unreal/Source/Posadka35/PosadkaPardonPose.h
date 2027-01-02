// №90. Четыре состояния рук. Телефон, движение диска, заминка, сдача.
// Корпус и взгляд продолжают реагировать на голос при неподвижных кистях.
#pragma once
#include "PosadkaPardonProps.h"
#include "PosadkaPassenger.h"
#include "PosadkaBenchHand.h"

namespace PosadkaPardon
{
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline double Attention(const Take& V)
{
    if (Inside(V)) return .76*Blend(Arrest(V),.42,1.74)+.24*Blend(Arrest(V),3.11,3.54);
    return Blend(Arrest(V),6.,6.37);
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    const float T=Slot(V);
    const bool Talk=Speaking(V,Friend);
    const float Phrase=Talk ? PosadkaFace::Beat(T,.07f,.53f,1.88f,2.71f):0.f;
    const float Startled=float(Beat(Arrest(V),5.98,6.22,6.66,7.57));
    const float Alarm=float(Attention(V));
    const float LookDown=AtWindow(V) ? float(1.-Blend(Arrest(V),.6,1.48)):Friend ? 1.f-Alarm:
        V.Now==Phase::Call ? .88f-.76f*PosadkaFace::Beat(T,.61f,1.42f,1.93f,2.74f)+.12f*float(Blend(V.T,17.74,18.)):
        V.Now==Phase::Message ? 1.f-.83f*float(HidePhone(V)):1.f;
    // Реакция на запись переживает смену плана. Речь остаётся на часах реплики.
    const float Recognised=V.Heard ? .79f:.23f;
    float Confess=.23f;
    if (V.Now==Phase::Clue) Confess+=.56f*float(Blend(V.T,0.,.46));
    if (V.Now==Phase::Choice) Confess=Recognised;
    if (V.Now==Phase::Message)
        Confess=Recognised+((V.Pick==2 ? .97f:.23f)-Recognised)*float(Blend(V.T,0.,.6));
    const float Grief=V.Now==Phase::Call && V.Rescue<3 ? float(1.-Blend(V.T,2.21,2.97)):0.f;
    PosadkaFace::Cue F;
    F.Glance=.085f-.23f*LookDown+.58f*Alarm+.044f*std::sin(float(2.4*V.Clock));
    F.Pitch=-.028f-.36f*LookDown+.16f*Startled-.046f*Phrase;
    F.Brow=.29f*Phrase-.51f*Confess-.33f*Alarm+.84f*Startled-.24f*Grief;
    F.Squint=.11f+.19f*Confess+.21f*Grief+.27f*Alarm-.26f*Startled;
    F.Downturn=.47f*Grief+.21f*Confess+.26f*Alarm;
    F.Tension=.23f+.28f*Confess+.36f*Alarm+.19f*Phrase;
    if (Talk) PosadkaFace::Say(F,V.Say().Text,T-.062f,2.82f);
    else F.Jaw=.12f*Startled;
    return F;
}
namespace Acting
{
inline void PhoneGrip(const Take& V,float* B)
{
    const auto M=Where(V,false);
    const auto H=Handset(V);
    PosadkaPassenger::Mount Grip({0,0,0,float(H.Pitch),0,0,0,0});
    Grip.Centre={float(M.Y-H.P.Y)*.01f,float(H.P.Z)*.01f,float(H.P.X-M.X)*.01f};
    PosadkaPassenger::Grip(Grip,B,1.f);
    // Подводим свободную руку к экрану ещё на предыдущей фразе.
    // Повтор записи обнуляет T, но не хват. При быстром выборе не
    // складываем жест говорящего с предельным выносом кисти вперёд.
    const float Check=V.Now==Phase::Call ? float(Blend(V.T,17.05,17.96)):
        V.Now==Phase::Clue ? float(1.-Beat(V.T,.04,.93,5.03,5.97)):
        V.Now==Phase::Message ? float(1.-Blend(V.T,.04,.93)):1.f;
    const float F=Speaking(V,false) ? (1.f-Check)*PosadkaFace::Beat(Slot(V),.18f,.75f,1.92f,2.77f):0.f;
    PosadkaReunion::Gesture::Reach(B,-1.f,{-.24f+.075f*Check,1.01f+.154f*F+.22f*Check,.18f+.143f*F+.12f*Check},
        {.12f+.63f*Check,-.64f+.71f*F+.91f*Check,.73f},{1.f,-.14f,.23f},1.f,-.38f);
}
inline void Hands(const Take& V,bool Friend,float* B)
{
    using namespace PosadkaReunion::Gesture;
    const float T=float(Arrest(V));
    const float Plea=Friend ? 0.f:PosadkaFace::Beat(T,3.22f,3.81f,4.41f,5.79f);
    const float Touch=Friend ? 0.f:float(1.-Blend(T,.94,1.73));
    const float Cover=Friend ? float(Beat(T,.14,1.1,3.36,5.38)):0.f;
    const float Up=float(GiveUp(V));
    for (float Side:{1.f,-1.f})
    {
        const float S=Side*.21f;
        // После отпускания диска исходная поза BenchHand всё ещё над
        // подоконником. Уводим локоть и опускаем ладонь с этой опоры.
        const float Settle=Friend || Side>0.f ? 1.f:float(Blend(T,1.66,2.68));
        if (Settle<1.f)
        {
            const auto P=Finger(V);
            const auto Q=PosadkaFirst::Local(Where(V,false),{float(P.X),float(P.Y),float(P.Z)});
            PosadkaBenchHand::Hand(false,B,Touch,Q,T,0.f,1.65f*float(Blend(T,.91,1.68)));
            if (Settle==0.f) continue;
        }
        // Подъём с небольшим опережением левой руки. По короткой дуге
        // переводим ладонь из опущенной в раскрытую, не проходя через
        // нулевое направление пальцев при развороте.
        const float Raise=Up+.2f*Side*Up*(1.f-Up);
        const float Tremor=.0038f*std::sin(float(9.73*V.Clock)+Side);
        const float W=1.f-Raise;
        const auto Rest=Axes::Aim({S,-.92f+.87f*Plea,.34f+.55f*Plea},{1.f,S,.12f});
        const auto Open=Axes::Aim({Side*.12f,1.f,.063f},{1.f,-.1f,Side*.084f});
        const auto Palm=Open.BlendFrom(Rest,Raise);
        Reach(B,Side,{W*S*(1.f+.45f*Plea)+Raise*Side*(.317f+Tremor)+Side*.31f*Raise*W,
              W*(.96f+.27f*Plea)+Raise*(1.632f+Side*.022f+Tremor),
              W*(.046f-.024f*Plea)+Raise*(.13f+.021f*Side)-.51f*Raise*W},
              Palm.Y*(-1.f),Palm.X,Settle,-.39f-.54f*Raise);
        if (Cover && Side<0.f)
            Reach(B,Side,{-.146f,1.508f,.102f},{.13f,.97f,-.31f},{.21f,-.1f,.8f},Cover,-.24f);
    }
}
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* B)
{
    if (!B) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    const float Alarm=float(Attention(V));
    P.Focus=1.f;P.Turn=F.Glance*.78f;P.Pitch=F.Pitch;
    P.Shoulders=.14f*F.Glance+.19f*Alarm;P.ArmSwing=.13f;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,B,&P);
    PosadkaFooting::Align(Rig,B,0.f,0,0);
    const float Lean=AtWindow(V) ? float((.085+.15*Push(V))*(1.-Blend(Arrest(V),.91,1.74))):0.f;
    PosadkaFirst::Bow(B,.051f+Lean-.067f*Alarm+.013f*std::sin(1.57f*Clock));
    if (!Inside(V) && !AtWindow(V)) Acting::PhoneGrip(V,B);else Acting::Hands(V,Friend,B);
    Layer.Clock=0.f;
    Layer.EyeYaw=.43f*F.Glance;Layer.EyePitch=.42f*F.Pitch;
    Layer.Gaze(Rig,B,2.f);
    return Layer.Closed;
}
}
