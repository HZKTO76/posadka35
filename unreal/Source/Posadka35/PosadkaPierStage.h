// №75. Ось диалога от Царёва к Утюгу. На словах о лодке — склейка
// с понтона в лодку, на вдохе после подъёма — уже на обеих банках.
#pragma once
#include "PosadkaPierProps.h"
#include "PosadkaSuiteStage.h"

namespace PosadkaPier
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take& V,bool Friend)
{
    const auto B=Hull(V),U=Swimmer(V);
    if (Friend && !Aboard(V)) return {float(U.X),float(U.Y),float(U.Z),180.f};
    if (!Friend && V.Now!=Phase::Pull && !Aboard(V)) return {-58.f,-18.f,16.f,0.f};
    if (Helping(V)) return {float(B.X-57.),float(B.Y-30.),float(B.Z+4.),-46.f};
    return {float(B.X+(Friend ? 69.:-77.)),float(B.Y),float(B.Z+4.),Friend ? 180.f:0.f};
}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const auto T=Where(V,false),W=Where(V,true);
    const double A=Ramp(LocalTime(V),0.f,float(Seconds)),X=Span(V);
    const auto B=Hull(V);
    const int I=V.Part();
    switch (V.Now)
    {
    case Phase::Entry:
        if (I==0) return {{T.X+106.-11.*A,T.Y+68.,T.Z+154.},{T.X+13.,T.Y,T.Z+156.},54.,648};
        if (I==1) return {{X-114.+8.*A,-21.,41.},{X-9.,W.Y,W.Z+158.},54.,649};
        return {{X-342.,382.-38.*A,214.},{X-36.,-131.,23.},66.,650};
    case Phase::Cast:
        // Бросок и возврат в одном кадре. Виден и дальний промах на 9 м.
        return {{321.,796.,326.},{415.,0.,74.},72.,651};
    case Phase::Grip:
        return {{X-173.+27.*A,36.,54.},{X-20.,-52.,24.},55.,652};
    case Phase::Boat:
        return {{215.,269.,149.},{-44.,49.,106.},74.,653};
    case Phase::Pull:
        if (!I) return {{B.X+77.-35.*A,B.Y+102.,123.},{T.X+17.,T.Y-26.,111.},58.,654};
        if (I==1) return {{X-285.+110.*A,575.,266.},{B.X*.58+X*.42,63.,46.},58.,655};
        // В начале подъёма оба лица должны поместиться по высоте.
        // Приближаемся по мере того, как Утюг выходит из воды.
        return {{X+178.-58.*A,167.-26.*A,97.+52.*A},{X-29.,19.,80.+14.*A},62.,656};
    case Phase::After:
        if (I==0 && V.Mechanic && V.T<.96) return {{B.X+2.-4.*A,B.Y+19.,98.},{B.X-49.,B.Y-5.,93.},43.,657};
        if (I==1) return {{T.X+87.,T.Y+51.-6.*A,122.},{T.X+11.,T.Y,T.Z+120.},56.,659};
        return {{W.X-93.,W.Y+40.+8.*A,122.},{W.X-10.,W.Y,W.Z+119.},56.,I==0 ? 658:660};
    default:
    {
        const double Drift=Ramp(float(V.T),0.f,6.f);
        return {{B.X+17.,B.Y+268.+144.*Drift,149.+53.*Drift},{B.X,B.Y,86.},52.,661};
    }
    }
}

inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Ramp;
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float A=LocalTime(V),T=float(V.T);
    const float Breathe=float(std::cos(3.5*V.Clock));
    const float Word=Speaking(V,Friend) ? Beat(A,.024f,.29f,1.87f,2.42f):0.f;
    const float Sore=Friend && V.Hurt ? 1.f:0.f;
    const float Strain=Helping(V) ? Beat(A,.14f,.82f,2.04f,2.54f):0.f;
    const float Relief=V.Now==Phase::After ? Ramp(T,.05f,3.87f):V.Now==Phase::Review ? 1.f:0.f;
    float Pitch=Aboard(V) ? -.12f:Friend ? .34f:-.31f;
    if (V.Now==Phase::Entry)
    {
        F.Glance=Friend ? .59f*Beat(T,3.12f,3.54f,4.36f,4.92f)*Sore:.34f*Beat(T,5.41f,5.84f,6.49f,7.22f);
        Pitch-=.82f*std::abs(F.Glance);
    }
    if (V.Now==Phase::Cast && V.Ring.Now==PosadkaLifebuoy::Phase::Air)
    {
        const float D=float(V.Ring.Elapsed);
        Pitch+=(Friend ? .29f:.14f)*Beat(D,0.f,.18f,.29f,.69f)-.39f*Ramp(D,.34f,.79f);
    }
    if (V.Now==Phase::Grip) Pitch=Friend ? -.43f+.66f*Ramp(T,.88f,1.61f):-.24f;
    if (V.Now==Phase::Boat && !Friend) {Pitch=-.71f;F.Glance=.72f;}
    if (V.Now==Phase::Pull)
    {
        F.Glance=Friend ? -.51f:.33f*(V.Pick==2 ? -1.f:1.f);
        Pitch+=Friend ? .26f*Strain:-.35f*Strain;
    }
    if (V.Now==Phase::After)
    {
        Pitch-=(V.Mechanic ? .56f:.21f)*(1.f-Ramp(T,1.03f,2.61f));
        F.Glance=(Friend ? .48f:-.4f)*Beat(T,5.54f,6.19f,7.05f,7.76f);
    }
    F.Pitch=Pitch+.036f*Breathe-.084f*Word;
    F.Tension=std::min(1.f,.63f+.16f*Sore+.24f*Word+.25f*Strain-.52f*Relief);
    F.Brow=std::max(-1.f,-.35f-.31f*Word-.18f*Sore-.27f*Strain+.33f*Relief);
    F.Squint=std::min(1.f,.21f+.14f*Sore+.52f*Strain+.06f*Breathe-.14f*Relief);
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.05f,2.5f);
        if (F.Round<0.f) F.Round*=.14f;
        F.Round+=.23f*Word;
        F.Jaw=std::max(F.Jaw,.18f*Word);
        if (Friend)
        {
            // Свести уголки губ на выдохе, не растягивать рот на «и».
            F.Round=std::clamp(.31f*Word+.63f*F.Round,0.f,1.f);
            F.Tension=std::min(1.f,F.Tension+.13f*Word);
            F.Squint+=.094f*Word*(1.f-F.Squint);
        }
    }
    return F;
}

// Поддержка длинной грани телефона снизу. Разворот кисти вместо
// зеркального копирования захвата сверху. Центр запястья и длины фаланг
// сохраняются. Локальные векторы в метрах в осях скелета P35G.
inline void Support(float* Bones,PosadkaRig::Vec Goal)
{
    using namespace PosadkaReunion::Gesture;
    const auto Roll=[](Vec V){return Vec{V.X,-.5f*V.Y+.8660254f*V.Z,-.8660254f*V.Y-.5f*V.Z};};
    const auto P=PosadkaBenchHand::Grip(-1.f);
    const auto Pad=P.X*.04092f+P.Y*(-.20325f)+P.Z*.0045f;
    PosadkaBenchHand::Hand(false,Bones,1.f,Goal+Pad+Roll(Pad)*(-1.f),0.f,0.f,0.f);
    const auto Pivot=Get(Bones,11).Point({-.1803f,.838f,-.005f});
    for (int I:{11,12,22,24})
    {
        const auto B=Get(Bones,I);
        const auto A=Axes::Read(B);
        const auto Anchor=Pivot+Roll(B.Point({})+Pivot*(-1.f));
        Axes{Roll(A.X),Roll(A.Y),Roll(A.Z)}.Put(Bones,I,{},Anchor);
    }
}

// Захват у борта. Кисти ложатся навстречу вдоль оси тяги.
// Ориентируем кости в локальных осях каждого героя, сохраняя длину рук.
inline void Catch(const Take& V,bool Friend,float* Bones,float K)
{
    using namespace PosadkaReunion::Gesture;
    const auto H=HandOff(V);
    const auto A=Where(V,Friend);
    const auto Centre=PosadkaFirst::Local(A,{float(H.X),float(H.Y),float(H.Z)});
    const auto Direction=[&](float X,float Y,float Z)
    {
        return (PosadkaFirst::Local(A,{float(H.X)+100.f*X,float(H.Y)+100.f*Y,float(H.Z)+100.f*Z})+Centre*(-1.f)).Unit();
    };
    const float S=Friend ? 1.f:-1.f;
    const int I=Friend ? 5:9;
    const auto Axis=Direction(.51f,-1.f,-1.43f+.91f*float(Heave(V)));
    const auto Outside=Direction(1.f,.51f,0.f);
    const auto Target=Centre+Axis*(.059f*S)+Outside*(.028f*S);
    const auto Palm=Axes::Aim(Axis*(-S)+Outside*(-.14f*S),Outside);
    const Vec Shoulder{S*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const auto Chest=Get(Bones,2);
    const auto D=Target+Chest.Point(Shoulder)*(-1.f);
    const float L=std::clamp(std::sqrt(D.Size2()),.0351f,.5449f);
    const auto Aim=D.Unit(),Pole=Outside*S+Vec{0.f,-.66f,0.f}+(Friend ? Direction(.0f,-.9f,-.1f):Vec{});
    const auto Bend=(Pole+Aim*(-Pole.Dot(Aim))).Unit();
    const float Along=(L*L+.29f*.29f-.255f*.255f)/(2.f*L);
    const auto Arm=Aim*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const auto Fore=Aim*L+Arm*(-1.f),Hinge=Cross(Fore,Arm).Unit();
    const auto Put=[&](int J,Vec P,const PosadkaRig::Transform& Parent,Axes Goal){
        return Goal.BlendFrom(Axes::Read(Get(Bones,J)),K).Put(Bones,J,P,Parent.Point(P));
    };
    const auto Upper=Put(I,Shoulder,Chest,Axes::Aim(Arm,Hinge));
    const auto Lower=Put(I+1,Elbow,Upper,Axes::Aim(Fore,Hinge*.35f+Palm.X*.65f));
    const auto Hand=Put(I+2,Wrist,Lower,Palm);
    const auto BendAt=[&](float Dg){return Axes::Aim(Palm.Y*(-1.f)+Palm.X*(-Dg*S),Palm.X);};
    const auto Mid=Put(I+3,{S*.1783f,.723f,-.0027f},Hand,BendAt(.24f));
    Put(Friend ? 21:22,{S*.1673f,.6914f,-.0081f},Mid,BendAt(.56f));
    Put(Friend ? 23:24,{S*.1463f,.7826f,.0413f},Hand,Palm);
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Ramp;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.)),T=LocalTime(V);
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.81f*F.Glance;P.Pitch=F.Pitch;
    P.Shoulders=.113f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    if (Aboard(V) || (V.Now==Phase::Pull && !Friend)) PosadkaSuite::Sit(Bones,Friend);
    const float Lean=Helping(V) && !Friend ? .41f-.29f*float(Heave(V)):0.f;
    PosadkaFirst::Bow(Bones,.065f+Lean+.044f*float(Friend && V.Hurt));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto Touch=[&](bool Left,Site Q,float Weight)
    {
        const auto Goal=PosadkaFirst::Local(Where(V,Friend),{float(Q.X),float(Q.Y),float(Q.Z)});
        PosadkaBenchHand::Hand(Left,Bones,Weight,Goal,T,0.f,0.f);
    };
    if (Aboard(V))
    {
        for (bool Left:{true,false})
            PosadkaBenchHand::Hand(Left,Bones,1.f,{Left ? .181f:-.181f,.697f,.421f},T,0.f,0.f);
        if (Friend && V.Hurt)
            PosadkaReunion::Gesture::Reach(Bones,1.f,{-.052f,1.288f,.19f},
                {-.87f,-.43f,-.27f},{.21f,-.22f,.89f},1.f,-.59f);
        if (!Friend && V.Mechanic)
        {
            const auto Q=Place(V,Phone);
            // Левой придерживает верхний край, правой подхватывает снизу.
            Touch(true,{Q.X-.59,Q.Y-5.51,Q.Z+3.64},1.f);
            Support(Bones,PosadkaFirst::Local(Where(V,false),
                {float(Q.X+.347),float(Q.Y+4.541),float(Q.Z-4.189)}));
        }
    }
    else if (Helping(V))
    {
        const float K=Ramp(T,.04f,.78f);
        // Царёв принимает здоровое левое предплечье друга. Второй рукой
        // опирается о кромку лодки, не тянет за правое плечо.
        Catch(V,Friend,Bones,K);
        if (!Friend)
        {
            const auto B=Hull(V);
            Touch(true,{B.X-9.,B.Y-61.,B.Z+48.},1.f);
        }
    }
    else if (Friend)
    {
        const auto Q=RingCentre(V);
        const float Hold=!V.Hurt ? 0.f:V.Now==Phase::Grip ? Ramp(T,.29f,.93f):V.Now==Phase::Boat ? 1.f:
            V.Now==Phase::Pull ? 1.f-Ramp(float(V.T),0.f,.39f):0.f;
        const float Paddle=float(std::sin(4.2*V.Clock));
        const auto Rest=PosadkaRig::Vec{.33f,1.23f,.29f+.11f*Paddle};
        const auto Hook=PosadkaFirst::Local(Where(V,true),{float(Q.X),float(Q.Y-21.3),float(Q.Z+5.53)});
        PosadkaBenchHand::Hand(true,Bones,1.f,Rest*(1.f-Hold)+Hook*Hold,T,0.f,0.f);
        if (!V.Hurt) PosadkaBenchHand::Hand(false,Bones,1.f,{-.31f,1.26f,.27f-.11f*Paddle},T,0.f,0.f);
    }
    else if (V.Now==Phase::Pull)
    {
        const auto B=Hull(V);
        const float J=Beat(float(V.T),.15f,.69f,1.08f,1.47f);
        if (V.Pick==2) Touch(true,{B.X-56.,B.Y-59.,B.Z+87.},1.f);
        else Touch(true,{B.X-42.+18.*J,B.Y-65.,B.Z+43.},1.f);
        PosadkaBenchHand::Hand(false,Bones,1.f,{-.23f,.71f,.38f+.07f*J},T,0.f,0.f);
    }
    else if (V.Hurt)
    {
        Touch(true,CordStart(),1.f);
        const auto M=V.Ring.Now;
        const float Release=M==PosadkaLifebuoy::Phase::Air ? Ramp(float(V.Ring.Elapsed),0.f,.23f):
            M==PosadkaLifebuoy::Phase::Aim ? 0.f:M==PosadkaLifebuoy::Phase::Haul ?
            Ramp(float(V.Ring.HaulTime()-V.Ring.Elapsed),0.f,.63f):1.f;
        Touch(false,{-29.+27.*Release,0.,126.68+11.*Release},1.f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance,-.25f,.25f);
    Layer.EyePitch=.41f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
