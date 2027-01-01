// №93. Прорыв по тротуару моста. Начало и выпуск диска общие с выходом
// у башни. Время в секундах от конца ответа, мир в см UE, суставы в м P35H.
#pragma once
#include "PosadkaRestPose.h"

namespace PosadkaRush
{
using PosadkaSummit::Take;
using PosadkaFirst::Mark;
inline constexpr double FirstHit=4.90,SecondHit=5.66;

namespace Movement
{
using namespace PosadkaReunion::Gesture;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Mix;
using PosadkaTerms::Players::Place;
using PosadkaClash::Acting::Ease;
using PosadkaClash::Acting::Pulse;
using PosadkaStairs::Movement::Route;

struct Run
{
    bool Friend;
    double T,Start,Period,Impact,Hit,Step;
    Run(const Take& V,bool U):Friend(U),T(V.WaveTime()),Start(U ? (V.Rhythm ? 2.20:2.86):2.24),
        Period(U ? .33:.32),Impact(U ? SecondHit:FirstHit),Hit(T-Impact),
        Step(std::max(0.,(T-Start)/Period)) {}

    // Продолжаем первый шаг Царёва до опоры. Утюг ждёт сигнала, затем
    // делает два дополнительных шага в такт, либо догоняет на том же участке.
    Route Lead(double Time) const
    {
        Take Q;
        Q.Pick=1;
        Q.T=std::min(Time,1.62);
        return Route(Q,Friend);
    }
    Mark At(double Time) const
    {
        const auto R=Lead(Time);
        const auto A=R.At(R.Step);
        if (Time<=1.62) return A;
        const double X0=Friend ? 0.:double(A.X),Goal=Friend ? 698.:622.;
        const double Span=Impact-Start,Age=std::max(0.,Time-Start);
        constexpr double RampUp=.47;
        const double Speed=(Goal-X0)/(Span-.5*RampUp);
        // Колени принимают вес уже после попадания. По мокрому бетону
        // корпус продолжает двигаться вперёд с убывающей скоростью.
        const double Stop=2.*(Friend ? 84.:91.)/Speed;
        const double Slide=std::clamp(Time-Impact,0.,Stop);
        const double X=Time<Impact ? X0+Speed*(Age<RampUp ? .5*Age*Age/RampUp:Age-.5*RampUp)
                                   :Goal+Speed*Slide*(1.-.5*Slide/Stop);
        const double W=Ease(X,X0,Goal);
        const double Y=A.Y+((Friend ? -30.:41.)-A.Y)*W+
            (Friend ? -21.:7.)*std::sin(3.14159265359*W)+
            (Friend ? -9.:23.)*Ease(Time-Impact,.06,.77);
        return {float(X),float(Y),0.f,A.Yaw*(1.f-Ease(Time,1.62,2.24))};
    }
    float Running() const {return Pulse(T,Start-.16,Start+.48,Impact,Impact+.39);}
    float Swing() const {return Running()*std::cos(float(Step-.29)*3.14159265f);}
    float Jolt() const {return Pulse(Hit,.018,.14,.18,.46);}
    float Rest() const {return Ease(Hit,.68,1.47);}
    float Turn() const {return Pulse(T,1.16,1.53,1.99,Start+.21);}

    // Момент постановки пятки задан в шагах. Опорная точка остаётся
    // неподвижной в мире, пока нога не начнёт обратный взмах.
    Vec Plant(int I,float Side) const
    {
        if (I<=0)
        {
            const auto R=Lead(1.62);
            float Toe=0.f;
            return Place(R.At(R.Step),R.Ankle(Side,Toe));
        }
        return Place(At(Start+(I+.36)*Period),{Side*.093f,Friend ? .0878f:.0914f,0.f});
    }
    Vec Ankle(float Side,float& Toe) const
    {
        if (T<=1.62) return Lead(T).Ankle(Side,Toe);
        const int Parity=Side<0.f ? 1:0;
        const int Prev=int(2.*std::floor(.5*(Step-Parity)))+Parity;
        const float U=Ease(Step,Prev<0 ? 0.:Prev+.73,Prev+2.);
        const float Lift=4.f*U*(1.f-U);
        Vec P=Mix(Plant(Prev,Side),Plant(Prev+2,Side),U);
        P.Z+=Lift*(13.f+11.4f*Running())*(1.26f-.52f*U);
        const float Kneel=Ease(Hit,.084,.56);
        Toe=(1.f-Kneel)*Lift*(.87f-1.13f*U)+Kneel*(1.037f-.165f*Side);
        return Mix(PosadkaFirst::Local(At(T),P),{.127f*Side,.09f,-.14f+Side*.059f},Kneel);
    }
};

inline void Legs(const Run& R,float* B)
{
    const float W=R.Running(),Down=Ease(R.Hit,.084,.56);
    const float Sway=std::sin(float(R.Lead(R.T).Step)*3.14159265f)*(1.f-Ease(R.T,1.16,1.62));
    const float Push=Pulse(R.T,R.Start-.2,R.Start,R.Start+.06,R.Start+.4);
    const float High=std::sin(float(R.Step-.32)*3.14159265f);
    Vec Hip{-.026f*Sway+.016f*R.Swing(),.924f-.017f*Sway*Sway-.047f*Push-
        (.107f-.056f*High*High)*W-.47f*Down,.03f*W-.047f*R.Jolt()};
    Vec Feet[2];
    float Toes[2];
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        Feet[J]=R.Ankle(S,Toes[J]);
        const Vec D=Feet[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        const float ReachLimit=.858f-.015f*W;
        Hip.Y=std::min(Hip.Y,Feet[J].Y+std::sqrt(std::max(.1f,ReachLimit*ReachLimit-D.X*D.X-D.Z*D.Z)));
    }
    const auto Shift=Hip+Get(B,0).Point({0,.94f,0})*(-1);
    for (int K=0;K<25;++K)
    {
        B[K*12+3]+=Shift.X;B[K*12+7]+=Shift.Y;B[K*12+11]+=Shift.Z;
    }
    for (int J:{0,1})
    {
        const int K=13+4*J;
        const float S=J ? -1.f:1.f;
        const Vec Base{.095f*S,.94f,0},Knee{Base.X,.50f,0},Ankle{Base.X,.08f,0};
        const auto Start=Get(B,0).Point(Base);
        const auto Delta=Feet[J]+Start*(-1);
        const auto Axis=Delta.Unit();
        const Vec Pole{(.14f+.125f*Down)*S,0,1};
        const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
        const float D=std::clamp(std::sqrt(Delta.Size2()),.1f,.859f);
        const float Length=(D*D+.44f*.44f-.42f*.42f)/(2.f*D);
        const Vec Upper=Axis*Length+Bend*std::sqrt(std::max(0.f,.44f*.44f-Length*Length));
        const auto Lower=Axis*D+Upper*(-1);
        const auto Hinge=Cross(Upper,Lower).Unit();
        const auto A=Axes::Aim(Upper,Hinge).Put(B,K,Base,Start);
        const auto L=Axes::Aim(Lower,Hinge).Put(B,K+1,Knee,A.Point(Knee));
        const float C=std::cos(Toes[J]),Sin=std::sin(Toes[J]);
        const Axes Boot{{1,0,0},{0,C,Sin},{0,-Sin,C}};
        Boot.Put(B,K+2,Ankle,L.Point(Ankle));
        std::memcpy(B+12*(K+3),B+12*(K+2),12*sizeof(float));
    }
}

inline void Arms(const Run& R,float* B)
{
    const float W=R.Running(),Land=R.Friend ? -1.f:1.f;
    const float Down=Ease(R.Hit,.081,.56),Drop=Ease(R.Hit,.061,.69);
    for (float S:{1.f,-1.f})
    {
        const float Swing=R.Swing()*S;
        const float Cue=!R.Friend && S>0.f ? Pulse(R.T,1.16,1.52,1.74,2.28):0.f;
        const float Ready=Ease(R.T,1.16,1.98);
        const float Across=Ease(R.T,1.49,1.89);
        Vec Wrist{.24f*S,1.076f+.112f*W+.121f*Swing,.256f+.051f*W+.177f*Swing};
        Vec Fingers{-.31f*S,.18f+.31f*W-.21f*Swing,.89f},Back{1.f,.27f*S,-.06f};
        // Царёв показывает рукой ход между барьерами. На бегу руки
        // противоходом уравновешивают ноги. В ладонях ничего нет.
        Wrist=Mix(Wrist,{.363f-.186f*Across,1.329f,.281f+.163f*Across},Cue);
        Fingers=Mix(Fingers,{.68f-.91f*Across,.036f,.85f},Cue);
        Back=Mix(Back,{.57f,.74f,-.43f},Cue);
        const auto A=R.Lead(R.T);
        const float Old=std::cos(float(A.Step)*3.14159265f)*Pulse(A.Step,0.,.9,A.Count-.9,A.Count);
        Wrist=Mix({S*.295f,1.452f+.028f*S+.017f*Old,.274f+.026f*S*Old},Wrist,Ready);
        Fingers=Mix({.15f*S,.96f,.15f},Fingers,Ready);
        Back=Mix({.16f,-.22f,-S},Back,Ready);
        Wrist=Mix(Wrist,{-Land*.141f+.083f*S,.725f+.109f*S*Land,.356f+.099f*S*Land},Drop);
        Fingers=Mix(Fingers,{-.25f*S,-.61f,.71f},Drop);
        Back=Mix(Back,{1,0,0},Drop);
        const float Curl=Ready*(.32f+.36f*W)*(1.f-Cue);
        Arm(B,S,Wrist,Fingers,Back,Curl+Drop*(.46f-.29f*R.Rest()-Curl),
            -.67f+(S*Land>0.f ? 1.68f:.71f)*Down);
    }
}
}

inline Mark Where(const Take& V,bool Friend)
{
    const Movement::Run R(V,Friend);
    return R.At(R.T);
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using namespace Movement;
    const Run R(V,Friend);
    if (R.T<=1.16) return PosadkaStairs::Face(V,Friend);

    const float Look=Friend ? Pulse(R.T,4.92,5.16,5.21,5.62):0.f;
    const float Near=R.Turn(),W=R.Running(),J=R.Jolt(),Rest=R.Rest();
    PosadkaFace::Cue F;
    F.Glance=((Friend ? .86f:-.74f)*Near-.21f*W+.93f*Look)*(1.f-Rest);
    F.Pitch=.026f+.14f*W-.193f*Look+.13f*J-.213f*Rest;
    F.Brow=(-.19f+.25f*Near-.12f*W+.63f*Look+.46f*J)*(1.f-Rest);
    F.Squint=.16f+.18f*W+.24f*J;
    F.Tension=(.53f+.25f*W+.18f*J)*(1.f-Rest);
    F.Downturn=(Friend ? .67f:.21f)+.16f*Look;
    F.Jaw=.031f+W*(.143f+.041f*R.Swing())+.28f*J+.152f*Look+.093f*Rest;
    if (R.T>=1.51) return F;
    const auto Open=PosadkaStairs::Face(V,Friend);
    const float Blend=Ease(R.T,1.16,1.51);
    for (auto Field:{&PosadkaFace::Cue::Glance,&PosadkaFace::Cue::Pitch,&PosadkaFace::Cue::Brow,
         &PosadkaFace::Cue::Tension,&PosadkaFace::Cue::Squint,&PosadkaFace::Cue::Downturn,
         &PosadkaFace::Cue::Jaw,&PosadkaFace::Cue::Smile,&PosadkaFace::Cue::Round})
        F.*Field=Open.*Field+(F.*Field-Open.*Field)*Blend;
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Movement;
    const Run R(V,Friend);
    if (R.T<=1.16) return PosadkaStairs::Pose(V,Friend,Gait,Rig,Bones);
    // Фаза дыхания при выборе произвольна. За время падения сводим
    // её к опорному ключу каждого рига, не ускоряя цикл ожидания.
    const float Rest=R.Rest();
    const float Key=Friend ? 26.65f:25.89f;
    const float Clock=Rest==1.f ? Key:float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.78f*F.Glance;P.Pitch=F.Pitch;
    P.Shoulders=.164f*F.Glance+.156f*R.Swing();
    P.Lean+=(Friend ? -.073f:.072f)*R.Jolt();
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    if (Rest>0.f && Rest<1.f)
    {
        float Target[25*12]{};
        auto End=P;
        const auto Idle=PosadkaDuoPose::State{}.Frame(Key,Friend,false).Posture;
        End.IdleTime=Idle.IdleTime;
        End.Lean=Idle.Lean;
        Gait.Sample(Key,0.f,0.f,0.f,0.f,0.f,2.f,Target,&End);
        // Конечности ниже ставятся по опорам. Здесь смешиваем только
        // таз и цепочку позвоночника, сохраняя длины костей.
        constexpr Vec Bind[]={{0,.94f,0},{0,1.06f,0},{0,1.22f,0},{0,1.49f,-.005f},{0,1.57f,.007f}};
        for (int I=0;I<5;++I)
        {
            const auto Origin=I ? Get(Bones,I-1).Point(Bind[I]):Get(Bones,0).Point(Bind[0]);
            Axes::Read(Get(Target,I)).BlendFrom(Axes::Read(Get(Bones,I)),Rest).Put(Bones,I,Bind[I],Origin);
        }
    }
    Legs(R,Bones);
    PosadkaFirst::Bow(Bones,.05f+.204f*R.Running()-.27f*R.Jolt()+
        .26f*Ease(R.Hit,.19,.64)-.18f*R.Rest());
    if (R.Hit<.36)
    {
        const float Flight=R.Running()*Pulse(R.Step-std::floor(R.Step),.73,.81,.93,1.);
        const float Shift=PosadkaFooting::Align(Rig,Bones,Flight,0.f,0.f);
        for (int I=0;I<25;++I) Bones[I*12+7]-=Shift*Ease(R.Hit,.21,.36);
    }
    Arms(R,Bones);
    auto Land=R.Lead(1.62);
    Land.Hit=R.Hit;
    PosadkaStairs::Movement::Fall(Land,Bones,Rig);
    // В одиночной сцене после коррекции шага у решётки применяется
    // собственная поза ног. Тут друзья ложатся в разные стороны.
    if (!V.Split) PosadkaRest::Settle(R.Hit,Friend,Rig,Bones,{.94f,-.331f,-.20f});
    auto Next=V;
    Next.T+=.133;Next.Clock+=.133;
    const auto Eyes=Face(Next,Friend);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.28f*F.Glance+Eyes.Glance-F.Glance,-.29f,.29f);
    Layer.EyePitch=std::clamp(.38f*F.Pitch+Eyes.Pitch-F.Pitch,-.19f,.15f);
    Layer.Gaze(Rig,Bones,2.f);
    return std::max({Layer.Closed,R.Rest(),Pulse(R.Hit,.01,.056,.16,.28),
        Friend ? Pulse(R.T,4.94,5.,5.08,5.19):0.f});
}
}
