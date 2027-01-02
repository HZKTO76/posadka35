// №79. Два захвата разных краёв одного билета. Сантиметры реквизита
// переводим в метры P35G один раз на входе в задачу для каждой руки.
#pragma once
#include "PosadkaHaltProps.h"
#include "PosadkaKeyPose.h"

namespace PosadkaHalt
{
inline void PaperPose(const Take& V,bool Friend,PosadkaFirst::Mark M,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    using PosadkaFace::Ramp;
    if (V.Now!=Phase::After) return;
    const float T=float(V.T),Drop=Friend ? PaperRelease:1.42f;
    // Утюг ждёт, пока билет осядет на матрасе. Убирает ладонь
    // со словом «Билет», уже после склейки на надпись.
    const float Weight=Friend ? Ramp(T,.18f,1.04f)*(1.f-Ramp(T,3.f,3.99f)):
                                Ramp(T,.08f,.94f)*(1.f-Ramp(T,1.56f,2.44f));
    if (Weight<=0.f) return;
    const PaperFrame Card79=Pass(std::min(T,Drop));
    const auto Direction=[&](Site P)
    {
        const Site W=Card79.Vector(P);
        return PosadkaFirst::Local({0,0,0,M.Yaw},Vec{float(W.X),float(W.Y),float(W.Z)}*100.f);
    };
    const float S=Friend ? 1.f:-1.f;
    const int I=Friend ? 5:9;
    const float Open=Ramp(T,Drop-.09f,Drop+.055f)+(Friend ? 1.f-Ramp(T,1.05f,1.18f):0.f);
    const float Lift=Friend ? Ramp(T,Drop-.066f,Drop+.11f):Ramp(T,Drop,Drop+.28f);
    const float Out=Lift+(Friend ? 1.f-Ramp(T,.78f,1.18f):0.f);
    const double Edge=Friend && !V.Caught ? 4.31:7.;
    const Site P=Card79.Point({-7.50+(Friend ? -1.2:-.3)*Lift,S*(Edge+10.5+6.*Out),-3.055+1.5*Lift});
    const auto Anchor=PosadkaFirst::Local(M,{float(P.X),float(P.Y),float(P.Z)});
    const Vec Shoulder{S*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const auto Base=Get(Bones,2).Point(Shoulder);
    const auto Rest=Get(Bones,I+2).Point(Wrist);
    // За край куртки отводим пальцы по дуге. В двух вариантах
    // Царёв сначала поднимает ладонь с плеча Антона.
    const float Arc=4.f*Weight*(1.f-Weight);
    Vec Via;
    if (Friend) Via=T>Drop ? Vec{.146f,.036f,.087f}:Vec{};
    else Via=T<Drop ? Vec{V.Pick==1 ? -.065f:-.14f,.03f,.015f}:Vec{-.173f,.031f,.045f};
    const auto To=Rest*(1.f-Weight)+Anchor*Weight+Via*Arc+Base*(-1.f);
    const auto Axis=To.Unit();
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const auto Initial=Get(Bones,I).Point(Elbow)+Base*(-1.f);
    // Утюг выводит локоть вперёд только после того, как Царёв
    // отпустил край. Поворот идёт вокруг оси плечо — запястье.
    const Vec Guide=Friend ? Vec{.12f+.36f*Ramp(T,1.43f,2.20f),-.27f,-.12f+.49f*Ramp(T,1.48f,2.36f)}:
                              Vec{-.24f,-.27f,-.12f};
    const auto Pole=Initial*(1.f-Weight)+Guide*Weight;
    const auto Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1.f);
    const Axes Offer{Direction({0,0,-S}),Direction({-.9,S*.435889894,0}),Direction({-.435889894,-.9*S,0})};
    const auto Palm=Offer.BlendFrom(Axes::Read(Get(Bones,I+2)),Weight);
    const auto Hinge=Cross(Lower,Upper).Unit();
    const auto Arm=Axes::Aim(Upper,Hinge*Weight+Axes::Read(Get(Bones,I)).X*(1.f-Weight)).Put(Bones,I,Shoulder,Base);
    const auto Fore=Axes::Aim(Lower,(Hinge*.48f+Palm.X*.52f)*Weight+Axes::Read(Get(Bones,I+1)).X*(1.f-Weight))
        .Put(Bones,I+1,Elbow,Arm.Point(Elbow));
    const auto Hand=Palm.Put(Bones,I+2,Wrist,Fore.Point(Wrist));
    const auto Pad=[&](int J,Vec Bind,Transform Parent,float Curl)
    {
        const auto Target=Axes::Aim(Offer.Y*(-1.f)+Offer.X*(S*Curl),Offer.X);
        return Target.BlendFrom(Axes::Read(Get(Bones,J)),Weight).Put(Bones,J,Bind,Parent.Point(Bind));
    };
    const auto Mid=Pad(I+3,{S*.1783f,.723f,-.0027f},Hand,.365f-.14f*Open);
    Pad(Friend ? 21:22,{S*.1673f,.6914f,-.0081f},Mid,-.81f+.56f*Open);
    Pad(Friend ? 23:24,{S*.1463f,.7826f,.0413f},Hand,.177f-.416f*Open);
}
}
