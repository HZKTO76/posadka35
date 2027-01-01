// Перехват на руле 2114 и Lanos. Угол колонки задаётся машиной в радианах.
// При обратном движении проходим те же позы от упора до нейтрали.
#pragma once
#include "PosadkaLever.h"
#include "PosadkaSteeringFeed.h"

namespace PosadkaTransfer
{
using PosadkaRig::Vec;
using PosadkaLever::Reach;
using PosadkaLever::Grip;
using PosadkaLever::Axes;
using PosadkaLever::Get;
using PosadkaLever::Cross;

inline void MoveArm(float* Bones,int I,const Shift& Action)
{
    const float Sign=I ? -1.f:1.f;
    const int Arm=I ? 9:5;
    const auto OldHand=Get(Bones,Arm+2);
    const Vec Shoulder{Sign*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec Ref=OldHand.Point({Wrist.X,.730f,Wrist.Z}).UE(100)+Grip::Centre*(-1.f);
    const float Initial=std::atan2(Ref.Dot(Grip::Up),-Sign*Ref.Y);
    const float Angle=Sign*(Action.Arc-Initial);
    // Оси P35G образуют отражённый базис относительно кузова.
    const Vec Pin=Reach::Rig(Grip::Centre)*.01f,Normal=Reach::Rig(Grip::Axis);
    const float C=std::cos(Angle),S=std::sin(Angle);
    const auto Turn=[&](Vec V){return V*C+Cross(Normal,V)*S+Normal*((1.f-C)*V.Dot(Normal));};
    const Vec Begin=Get(Bones,Arm).Point(Shoulder);
    const Vec Goal=Pin+Turn(OldHand.Point(Wrist)+Pin*(-1.f));
    const Vec Span=Goal+Begin*(-1.f),Axis=Span.Unit();
    const float D=std::sqrt(Span.Size2());
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Pole{I ? -.64f:.475f,-1.f,.18f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.29f*.29f-Along*Along));
    const Vec Lower=Span+Upper*(-1.f);
    const Vec Hinge=Cross(Lower,Upper).Unit();
    const auto A=Axes::Aim(Upper,Hinge).Put(Bones,Arm,Shoulder,Begin);
    const auto B=Axes::Aim(Lower,Hinge).Put(Bones,Arm+1,Elbow,A.Point(Elbow));
    const auto Follow=[&](int J,Vec Bind,Vec Origin)
    {
        const auto Old=Axes::Read(Get(Bones,J));
        return Axes{Turn(Old.X),Turn(Old.Y),Turn(Old.Z)}.Put(Bones,J,Bind,Origin);
    };
    const auto Palm=Follow(Arm+2,Wrist,B.Point(Wrist));
    const Vec Root{Sign*.1783f,.723f,-.0027f},End{Sign*.1673f,.6914f,-.0081f},Thumb{Sign*.1463f,.7826f,.0413f};
    const auto Finger=Follow(Arm+3,Root,Palm.Point(Root));
    Follow(21+I,End,Finger.Point(End));
    Follow(23+I,Thumb,Palm.Point(Thumb));
}

struct Pose
{
    float Compression;
    Grip Rim;
    Reach Lever;
    // Левая могла остаться наверху при возврате из полного выворота.
    // Правая берётся ниже и дотягивается до обычного места за левой.
    static Shift RightHand(const Frame& Target,float Brake)
    {
        Shift Right=Target.Hands[1];
        Right.Arc+=(Shift{}.Arc-Right.Arc)*Grip::Ramp(Brake,.06f,.36f);
        const float Excess=Target.Hands[0].Arc+Right.Arc-1.76f;
        if (Excess>0.f)
        {
            // Плавный выход на предел 1,81 рад для суммы двух дуг.
            const float Blend=std::min(1.f,Excess/.1f);
            Right.Arc-=Excess*Blend-.05f*Blend*Blend;
            Right.Slide=std::max(Right.Slide,Blend*Target.Hands[0].Slide);
        }
        return Right;
    }
    static const float* Setup(float* Bones,const Frame& Target,float Brake)
    {
        MoveArm(Bones,0,Target.Hands[0]);
        // После размыкания хвата ведём правую кисть мимо боковой
        // спицы. К моменту отрыва её путь уже не зависит от перехвата.
        MoveArm(Bones,1,RightHand(Target,Brake));
        const float Low=Grip::Ramp(.675f-Get(Bones,7).Point({.1803f,.838f,-.005f}).Y,0.f,.112f);
        if (Low>0)
        {
            Reach::Knee(Bones,13,.095f,.12f*Low);
            Reach::Knee(Bones,17,-.095f,.10f*Low);
        }
        return Bones;
    }
    Pose(float* Bones,bool Utug,float Column,float Brake=0.f,float Lift=0.f)
        :Pose(Bones,Utug,Column,Brake,Lift,Frame(Column,Utug)) {}
    Pose(float* Bones,bool Utug,float Column,float Brake,float Lift,const Frame& Target)
        :Compression(Utug ? .21f:.26f),Rim(Setup(Bones,Target,Brake),Column),Lever(Bones,Utug,Brake,true,Lift)
    {
        Rim.Hands[0].Slide=Target.Hands[0].Slide*.23f;
        Rim.Hands[1].Slide=RightHand(Target,Brake).Slide*.23f*(1.f-Grip::Ramp(Brake,0.f,.12f));
    }
    void Apply(const PosadkaRig::Vertex& V,Vec& P,Vec* N=nullptr,Vec* T=nullptr) const
    {
        Lever.Apply(Rim,V,P,N,T);
        // Мягкий рукав сминается у локтя между боком и стойкой.
        // Веса костей оставляют запястье и пройму в покое.
        if (V.P.X>0 && V.P.Y>.86f && V.P.Y<1.32f)
        {
            int Sleeve=0;
            for (int I=0;I<4;++I)
                if (V.Joint[I]==5 || V.Joint[I]==6) Sleeve+=V.Weight[I];
            if (!Sleeve) return;
            const float K=1.f-Compression*(Sleeve/255.f)*Grip::Ramp(V.P.Y,.86f,1.02f)*Grip::Ramp(V.P.Y,1.32f,1.18f);
            P.Y=(P.Y+26.f)*K-26.f;
            if (N) *N=Vec{N->X,N->Y/K,N->Z}.Unit();
            if (T) *T=Vec{T->X,T->Y*K,T->Z}.Unit();
        }
    }
};
}
