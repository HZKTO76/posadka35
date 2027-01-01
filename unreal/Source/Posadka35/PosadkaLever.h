// «Два ключа». Путь правой руки к ручнику Четырки.
// Поза P35G в метрах, салон и точки контакта в см относительно водителя.
#pragma once
#include "PosadkaReunionPose.h"
#include "PosadkaSteeringGrip.h"
#include "PosadkaBrakePose.h"

namespace PosadkaLever
{
using PosadkaRig::Vec;
using PosadkaSteeringGrip::Grip;
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Get;
using PosadkaReunion::Gesture::Cross;

struct Reach
{
    float Open=0,Free=0,Hold=0,Close=0;
    Vec Offset{};
    PosadkaBrakePose::Rotation Lift;
    static Vec Rig(Vec P) {return {-P.Y,P.Z,P.X};}
    static Vec Mix(Vec A,Vec B,float T) {return A*(1.f-T)+B*T;}

    // При правом повороте рукав в исходной посадке задевает правое
    // колено. Поворачиваем цепь вокруг линии бедро — щиколотка.
    // Отводим оба колена, чтобы не свести бёдра. Стопы остаются на месте.
    static void Knee(float* Bones,int J,float X,float A)
    {
        const Vec Base{X,.94f,0},Joint{X,.50f,0};
        const auto Thigh=Get(Bones,J),Shin=Get(Bones,J+1);
        const Vec Hip=Thigh.Point(Base),Ankle=Shin.Point({X,.08f,0});
        const Vec Axis=(Ankle+Hip*(-1.f)).Unit();
        const float C=std::cos(A),S=std::sin(A);
        const auto Turn=[&](Vec V){return V*C+Cross(Axis,V)*S+Axis*((1.f-C)*V.Dot(Axis));};
        const auto Twist=[&](Axes B){return Axes{Turn(B.X),Turn(B.Y),Turn(B.Z)};};
        const auto Leg=Twist(Axes::Read(Thigh)).Put(Bones,J,Base,Hip);
        Twist(Axes::Read(Shin)).Put(Bones,J+1,Joint,Leg.Point(Joint));
    }

    // Сначала запоминаем положение обода (Grip), затем меняем скелет.
    Reach(float* Bones,bool Utug,float T,bool Driving=true,float Angle=0.f):Lift(Angle)
    {
        if (!Driving) return;
        const float Height=Get(Bones,11).Point({-.1803f,.838f,-.005f}).Y;
        const float Low=Grip::Ramp(.675f-Height,0.f,.132f);
        if (Low>0)
        {
            Knee(Bones,17,-.095f,-.115f*Low);
            Knee(Bones,13,.095f,-.095f*Low);
        }
        if (!(T>0 || Low>0)) return;
        Open=Grip::Ramp(T,0,.16f);
        Free=Grip::Ramp(T,.21f,.47f);
        Hold=Grip::Ramp(T,.60f,.90f);
        Close=Grip::Ramp(T,.80f,1.f);
        const float Move=Grip::Ramp(T,.21f,.98f);
        constexpr Vec Shoulder{-.1803f,1.383f,-.005f},Elbow{-.1803f,1.093f,-.005f},Wrist{-.1803f,.838f,-.005f};
        const auto Arm=Get(Bones,9),Fore=Get(Bones,10),Hand=Get(Bones,11);
        const Vec Start=Arm.Point(Shoulder),Base=Hand.Point(Wrist);
        const Vec Ref=Hand.Point({-.1803f,.730f,-.005f}).UE(100)+Grip::Centre*(-1.f);
        const Vec Radial=(Ref+Grip::Axis*(-Ref.Dot(Grip::Axis))).Unit();
        Offset=Radial*(6.f*Grip::Ramp(T,.10f,.33f));
        // Обходим набалдашник КПП со стороны спинки. Небольшая разница
        // в выносе локтя не меняет точку контакта с рукояткой.
        const Vec Pass{.7f,Utug ? 6.f:4.f,7.f};
        const Vec Goal=Mix(Base+Rig(Offset)*.01f,Rig(Lift.Point({-10.2f,36.5f,33.f}))*.01f,Move)
                      +Rig(Pass)*(.04f*Move*(1.f-Move));
        Offset=(Goal+Base*(-1.f)).UE(100);
        const Vec To=Goal+Start*(-1.f),Axis=To.Unit();
        const float D=std::min(.5449f,std::sqrt(To.Size2()));
        const Vec Relax=Mix((Fore.Point(Elbow)+Start*(-1.f)).Unit(),Rig({0,1,0}),.28f*Low);
        const Vec Pole=Mix(Relax,Rig({.11f,1,.33f}),Grip::Ramp(T,.10f,.51f));
        const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
        const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
        const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.29f*.29f-Along*Along));
        const Vec Lower=Axis*D+Upper*(-1.f);
        const Vec Hinge=Cross(Lower,Upper).Unit();
        const auto Palm=Axes::Aim(Rig(Lift.Vector({.14f,.025f,-.99f})),Rig(Lift.Vector({-.32f,-.94f,-.09f})))
                           .BlendFrom(Axes::Read(Hand),Grip::Ramp(T,.26f,.85f));
        const auto A=Axes::Aim(Upper,Hinge).Put(Bones,9,Shoulder,Start);
        const auto B=Axes::Aim(Lower,Mix(Hinge,Palm.X,.58f*Move)).Put(Bones,10,Elbow,A.Point(Elbow));
        if (!(T>0)) return;
        const auto C=Palm.Put(Bones,11,Wrist,B.Point(Wrist));
        const auto Set=[&](int J,const PosadkaRig::Transform& Parent,Vec Joint,float Curl)
        {
            const auto Aim=Axes::Aim(Palm.Y*(-1.f)+Palm.X*Curl,Palm.X);
            return Aim.BlendFrom(Axes::Read(Get(Bones,J)),Free).Put(Bones,J,Joint,Parent.Point(Joint));
        };
        const auto Finger=Set(12,C,{-.1783f,.723f,-.0027f},.08f);
        Set(22,Finger,{-.1673f,.6914f,-.0081f},.22f);
        Set(24,C,{-.1463f,.7826f,.0413f},.46f);
    }

    void Apply(const Grip& Rim,const PosadkaRig::Vertex& V,Vec& P,Vec* N=nullptr,Vec* T=nullptr) const
    {
        if (Open==0 || V.P.X>=0) {Rim.Apply(V,P,N,T);return;}
        if (V.P.Y>=.79f || V.P.Y<.6f || V.P.X>-.09f || V.P.X<-.25f || std::abs(V.P.Z)>.10f) return;
        if (Free<1)
        {
            Vec RimP=P+Offset*(-1.f),RimN=N ? *N:Vec{},RimT=T ? *T:Vec{};
            Rim.Apply(V,RimP,N ? &RimN:nullptr,T ? &RimT:nullptr,Open);
            P=Mix(RimP+Offset,P,Free);
            if (N) *N=Mix(RimN,*N,Free).Unit();
            if (T) *T=Mix(RimT,*T,Free).Unit();
        }
        if (Hold>0) Handle(V,P,N,T);
        if (T && N) *T=(*T+*N*(-T->Dot(*N))).Unit();
    }

    void Handle(const PosadkaRig::Vertex& V,Vec& P,Vec* N,Vec* T) const
    {
        int Palm=0,Thumb=0;
        for (int I=0;I<4;++I)
        {
            const int J=V.Joint[I];
            if (J==11 || J==12 || J==22) Palm+=V.Weight[I];
            if (J==24) Thumb+=V.Weight[I];
        }
        if (!Palm && !Thumb) return;
        const float Y=V.P.Y*100.f,X=-V.P.X*100.f,Z=V.P.Z*100.f;
        const float Thenar=std::max(Thumb/255.f,Grip::Ramp(Z+.68f*(Y-73.f),5.f,9.f)*Grip::Ramp(17.f-X,0.f,3.f));
        const float Oppose=Grip::Ramp(79.f-Y,0.f,6.f)*Thenar*Hold;
        P=P+Lift.Vector({-3.3f,6.45f,-4.99f})*Oppose;
        const float Fold=Grip::Ramp(77.f-Y,0.f,4.f)*(1.f-Thenar)*Hold*Palm/255.f;
        if (Fold<=0) return;
        // Сначала пальцы охватывают рычаг со стороны пассажира,
        // затем подушечки загибаются под трубку. Мизинец ложится на
        // утолщение рукоятки. Размеры взяты с torp_0 в месте сгиба.
        const float D=73.f-Y;
        const int Digit=Z>2.45f+.12f*D ? 0:Z>.25f-.16f*D ? 1:Z>-2.425f-.27f*D ? 2:3;
        constexpr float Root[]={17.16f,17.48f,17.9f,17.65f};
        constexpr float Bend[]={.36f,.316f,.327f,.465f};
        constexpr float Fan[]={.08f,-.17f,-.32f,-.45f};
        const float U=std::max(0.f,D);
        const float Pad=X-Root[Digit]+Bend[Digit]*U;
        const float Arc=Z-Fan[Digit]*U*Grip::Ramp(U,1.8f,4.5f);
        const float BendTo=1.16f+D*(Digit==3 ? .38f:.306f);
        const float Gap=std::max(0.f,BendTo-1.52f)*(1.f-Close);
        const float Phi=BendTo-Gap;
        const float R=3.22f+.74f*Pad-(Digit==3 ? .72f:.05f);
        constexpr Vec Axis{.85749f,0,-.514496f},Up{.514496f,0,.85749f},Side{0,1,0};
        const float C=std::cos(Phi),S=std::sin(Phi);
        const Vec Back=Up*C+Side*S,Forward=Side*C+Up*(-S);
        const auto Rest=Vec{-9.3f,35.23f,19.88f}+Axis*Arc+Back*R+Forward*(Gap*2.6f)+Side*(3.7f*(1.f-Close));
        P=Mix(P,Lift.Point(Rest),Fold);
        const auto Roll=[&](Vec Bind,Vec Base)
        {
            return Mix(Base,Lift.Vector(Back*(-Bind.X)+Forward*(-Bind.Y)+Axis*Bind.Z),Fold).Unit();
        };
        if (N) *N=Roll(V.N,*N);
        if (T) *T=Roll(V.T,*T);
    }
};
}
