// №93. Утюг в опустевшем гараже. Мир UE в сантиметрах, IK в метрах P35H.
// Камера и обе ветви идут по общим часам от входа на девятисекундный план.
#pragma once
#include "PosadkaApartPose.h"

namespace PosadkaStay
{
inline PosadkaFirst::Mark Where(double) {return {-65.f,0.f,0.f,0.f};}
namespace Quiet
{
using namespace PosadkaReunion::Gesture;
using PosadkaClash::Acting::Ease;
using PosadkaClash::Acting::Pulse;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Mix;

inline float Forward(double T){return Pulse(T,2.33,3.73,4.18,5.39);}
inline float Empty(double T){return Pulse(T,4.78,5.64,7.55,8.61);}
inline float Door(double T){return Ease(T,7.49,8.88);}
inline float PhoneLook(double T){return Pulse(T,.08,.52,4.61,5.46);}
inline float Nod(double T,bool Copy){return Copy ? Pulse(T,6.34,6.64,6.71,7.13):0.f;}
}

inline PosadkaFace::Cue Face(double T,bool Copy)
{
    using namespace Quiet;
    const float Look=PhoneLook(T),Chair=Empty(T),Turn=Door(T),Lean=Forward(T);
    const float Swallow=Pulse(T,5.47,6.14,6.53,7.23),Accept=Nod(T,Copy);
    const float Air=.5f+.5f*std::cos(float(T)*2.4f);
    PosadkaFace::Cue F;
    F.Glance=.04f+Look*(.64f+.14f*Lean)-1.26f*Chair-1.48f*Turn;
    F.Pitch=-.086f-.729f*Look+.021f*Lean-.789f*Chair-.013f*Turn-.183f*Accept;
    F.Brow=-.18f-.26f*Look+.31f*Swallow+.23f*Turn;
    F.Jaw=.033f+.084f*Air+.088f*Swallow-.03f*Accept;
    F.Squint=.15f+.21f*Look+.12f*Accept;
    F.Downturn=.39f+.35f*Chair-.12f*Accept;
    F.Tension=.31f+.23f*Look+.37f*Swallow-.16f*Accept;
    return F;
}

namespace Quiet
{
inline void Stance(double T,const PosadkaRig::Model& Rig,float* B)
{
    const float Lean=Forward(T),Chair=Empty(T),Out=Door(T);
    const Vec Hip{-.012f-.016f*Lean+.044f*Chair+.019f*Out,
        .923f-.022f*Lean-.007f*Chair-.017f*Out,.003f-.026f*Lean-.011f*Out};
    const auto Root=Get(B,0).Point({0,.94f,0});
    const float Yaw=-.13f*Chair-.54f*Out,C=std::cos(Yaw),S=std::sin(Yaw);
    for (int I=0;I<25;++I)
    {
        float* M=B+12*I;
        M[3]-=Root.X;M[7]-=Root.Y;M[11]-=Root.Z;
        for (int J=0;J<4;++J)
        {
            const float X=M[J],Z=M[8+J];
            M[J]=C*X-S*Z;M[8+J]=S*X+C*Z;
        }
        M[3]+=Hip.X;M[7]+=Hip.Y;M[11]+=Hip.Z;
    }
    // Стопы развёрнуты врозь. Вес переходит на левую ногу, при этом
    // обе подошвы сохраняют исходные точки контакта до конца плана.
    const auto Plant=[&](int I,float Height)
    {
        const float D=I ? -1.f:1.f,H=I ? .086f:-.293f;
        const float A=std::cos(H),W=std::sin(H);
        const Axes Boot{{A,0,W},{0,1,0},{-W,0,A}};
        PosadkaApart::Motion::Leg(B,I,{.13f*D,Height,-.047f*D},Boot,
            {.24f*D+.38f*Out,0,1});
    };
    for (int I=0;I<2;++I) Plant(I,.08f);
    // На внутренней стороне ботинка есть примесь голени. Повторяем
    // расчёт лодыжки по фактической нижней точке каждой из двух подошв.
    float Low[2]{1.f,1.f};
    for (const auto& R:Rig.Parts[PosadkaRig::Body].Rest)
    {
        if (R.P.Y>.125f) continue;
        auto& Sole=Low[R.P.X<0.f];
        Sole=std::min(Sole,PosadkaRig::Bone(B,R).Point(R.P).Y);
    }
    for (int I=0;I<2;++I)
        if (std::abs(Low[I])<.025f) Plant(I,.08f-Low[I]);
}

inline void ReachPhone(double T,float* B)
{
    const float Reach=Pulse(T,2.47,3.58,4.26,5.04);
    const float Hover=1.f-Pulse(T,3.54,3.9,4.025,4.38);
    const float Arc=4.f*Reach*(1.f-Reach);
    const float Turn=Door(T),Chair=Empty(T);
    const float Breath=std::cos(float(T*2.1));
    Arm(B,1.f,{.209f-.094f*Turn,.938f+.07f*Chair+.008f*Breath,-.015f+.031f*Chair-.16f*Turn},
        {-.27f,-.94f,.11f-.35f*Turn},{1,.12f,.18f},.12f+.16f*Chair,-.66f);
    // Обратная задача от подушечки пальца к запястью. На подходе
    // пальцы ещё согнуты, распрямляются до касания и снова сгибаются на отходе.
    const auto Up=Vec{-.525f,.77f,-.37f}.Unit();
    const auto Side=Cross(Up,{-.855f,-.50f,.17f}).Unit(),Front=Cross(Side,Up);
    const Vec Pad=Vec{-.13525f,.645f,.051375f}+Vec{.1803f,-.838f,.005f};
    const auto Button=PosadkaFirst::Local(Where(T),{-27.7f,29.6f,91.05f+7.3f*Hover});
    const Vec Target=Button+Vec{Side.Dot(Pad),Up.Dot(Pad),Front.Dot(Pad)}*(-1);
    const Vec Rest{-.237f+.181f*Turn,.951f+.038f*Chair+.033f*Turn-.007f*Breath,
        .068f+.15f*Turn+.016f*Chair};
    const auto Wrist=Mix(Rest,Target,Reach)+Vec{-.041f,.092f,.002f}*Arc;
    const auto Fingers=Mix({.14f+.56f*Turn,-.94f,.21f},{-Side.Y,-Up.Y,-Front.Y},Reach);
    const auto Back=Mix({1.f,-.21f,-.11f},{Side.X,Up.X,Front.X},Reach);
    Arm(B,-1.f,Wrist,Fingers,Back,0.f,-.82f);
    const auto Hand=Get(B,11);
    const auto Palm=Axes::Read(Hand);
    const auto Bend=[&](float Angle)
    {
        const float C=std::cos(Angle),S=std::sin(Angle);
        return Axes{Palm.X*C+Palm.Y*S,Palm.Y*C+Palm.X*(-S),Palm.Z};
    };
    const float Fold=(1.f-Reach)*(.29f+.21f*Chair);
    const Vec Base{-.1783f,.723f,-.0027f},Tip{-.1673f,.6914f,-.0081f};
    const auto Middle=Bend(Fold).Put(B,12,Base,Hand.Point(Base));
    Bend(2.f*Fold).Put(B,22,Tip,Middle.Point(Tip));
}
}

inline float Pose(double T,bool Copy,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Quiet;
    const float Clock=float(T);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const auto F=Face(T,Copy);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Pitch=F.Pitch;
    P.Shoulders=.139f*PhoneLook(T)-.46f*Empty(T)-.69f*Door(T);
    P.Turn=.68f*F.Glance-.24f*Door(T);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    Stance(T,Rig,Bones);
    PosadkaFirst::Bow(Bones,.041f+.225f*Forward(T)+.072f*Empty(T)+.035f*Nod(T,Copy));
    PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    ReachPhone(T,Bones);
    const auto Next=Face(T+.126,Copy);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.194f*F.Glance+Next.Glance-F.Glance,-.31f,.31f);
    Layer.EyePitch=std::clamp(.39f*F.Pitch+Next.Pitch-F.Pitch,-.31f,.16f);
    // Голова меняет высоту при переносе веса. Вычисляем поворот глаз
    // от текущего центра головы до стекла, затем до спинки второго стула.
    const auto Look=[&](Vec Goal,float Amount)
    {
        if (Amount<=0.f) return;
        const auto H=Get(Bones,4);
        const auto Axis=Axes::Read(H);
        const auto Mid=H.Point((Rig.Centers[0]+Rig.Centers[1])*.5f);
        const auto D=(PosadkaFirst::Local(Where(T),Goal)+Mid*(-1)).Unit();
        const float Turn=std::atan2(-D.Dot(Axis.X),D.Dot(Axis.Z));
        const float Dip=std::asin(std::clamp(D.Dot(Axis.Y),-1.f,1.f));
        Layer.EyeYaw+=Amount*(std::clamp(Turn,-.36f,.36f)-Layer.EyeYaw);
        Layer.EyePitch+=Amount*(std::clamp(Dip,-.36f,.19f)-Layer.EyePitch);
    };
    Look({-26.f-1.7f*Forward(T),24.f+5.6f*Forward(T),91.05f},Pulse(T,.13,.5,4.5,4.98));
    Look({-60.f,-50.f,77.f},Pulse(T,5.24,5.81,7.26,7.82));
    Layer.Gaze(Rig,Bones,2.f);
    return std::max(Layer.Closed,Pulse(T,5.97,6.073,6.13,6.32));
}
}
