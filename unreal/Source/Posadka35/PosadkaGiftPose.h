// №82. Руки в локальных метрах P35H, шаг от опорной левой ноги.
#pragma once
#include "PosadkaGiftFace.h"
#include "PosadkaFirstPose.h"
#include "PosadkaPassenger.h"

namespace PosadkaGift
{
namespace Movement
{
// Перенос веса начинается чуть позже отрыва правой стопы. Левая
// подошва не едет за корпусом. Длины бедра и голени из hero.gait.
inline void Sidestep(const Take& V,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const float T=float(V.T),Move=Door(V);
    const float Step=V.Now==Phase::After ? PosadkaFace::Beat(T,.43f,1.13f,2.37f,3.17f):0.f;
    const auto Origin=Where(V,false);
    const float Squat=.015f+.025f*Move+.013f*Step*(1.f-Step);
    const float Drop=Get(Bones,0).Point({0,.94f,0}).Y-.94f+Squat;
    for (int I=0;I<25;++I) Bones[12*I+7]-=Drop;
    for (const float Side:{1.f,-1.f})
    {
        const int I=Side>0.f ? 13:17;
        const Vec Hip{.095f*Side,.94f,0},Knee{Hip.X,.50f,0},Ankle{Hip.X,.08f,0};
        const Vec Base=Get(Bones,0).Point(Hip);
        const float U=Side<0.f ? Step:0.f;
        const auto Shift=PosadkaFirst::Local(Origin,{2.5f*U,52.f+25.f*U,0.f});
        const Vec Foot=Shift+Vec{.127f*Side,.08f+.19f*U*(1.f-U),-.026f*Side};
        const Vec To=Foot+Base*(-1),Axis=To.Unit();
        const float Along=(To.Size2()+.44f*.44f-.42f*.42f)/(2*std::sqrt(To.Size2()));
        const Vec Forward{Side*(.09f+U*.3f),0,1};
        const Vec Bend=(Forward+Axis*(-Axis.Dot(Forward))).Unit();
        const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.44f*.44f-Along*Along));
        const Vec Lower=To+Upper*(-1),Hinge=Cross(Upper,Lower).Unit();
        const auto Thigh=Axes::Aim(Upper,Hinge).Put(Bones,I,Hip,Base);
        const auto Shin=Axes::Aim(Lower,Hinge).Put(Bones,I+1,Knee,Thigh.Point(Knee));
        const Axes Flat{{1,0,0},{0,1,0},{0,0,1}};
        Flat.Put(Bones,I+2,Ankle,Shin.Point(Ankle));
        std::memcpy(Bones+12*(I+3),Bones+12*(I+2),12*sizeof(float));
    }
}

inline void Receiver(const Take& V,float* Bones)
{
    const auto A=Where(V,true);
    const auto P=PhonePlace(V);
    PosadkaPassenger::Mount H({0,0,0,float(PhonePitch(V)),-A.Yaw,0,0,0});
    H.Centre=PosadkaFirst::Local(A,{float(P.X),float(P.Y),float(P.Z)});
    H.Centre=H.Point(-.154f,0.f,0.f);
    PosadkaPassenger::Grip(H,Bones,1.f);
    // Перед повтором палец отходит от стекла. Срабатывает только при E,
    // вращаясь вокруг пястного сустава, не растягивая фалангу.
    const float Ready=V.Now==Phase::Listen ? PosadkaFace::Beat(float(V.T),3.15f,3.48f,4.18f,4.73f):0.f;
    const float Press=Click(V);
    const float Angle=.032f*(1.f-Ready)*(1.f-Press)+.0385f*Press;
    const auto Thumb=PosadkaFirst::Get(Bones,23);
    const auto R=PosadkaFirst::Axes::Read(Thumb);
    const auto Rotate=[&](PosadkaRig::Vec D)
    {
        const float C=std::cos(Angle)-1.f,S=std::sin(Angle);
        const float X=D.Dot(H.Forward),Y=D.Dot(H.Right);
        return D+H.Forward*(X*C+Y*S)+H.Right*(Y*C-X*S);
    };
    const PosadkaRig::Vec Pivot{.1463f,.7826f,.0413f};
    PosadkaFirst::Axes{Rotate(R.X),Rotate(R.Y),Rotate(R.Z)}.Put(Bones,23,Pivot,Thumb.Point(Pivot));
}
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    using PosadkaReunion::Gesture::Reach;
    const float T=float(V.T),Clock=float(std::fmod(V.Clock,2512.));
    const auto F=Face(V,Friend);
    const float Speak=Speaking(V,Friend) ? Beat(LocalTime(V),.18f,.64f,1.13f,2.58f):0.f;
    const float Halt=V.Now==Phase::After && V.Matched ? Beat(T,.64f,1.24f,2.38f,3.66f):0.f;
    const float Step=Movement::Door(V),Mic=Movement::WindowMic(V);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.84f*F.Glance;P.Pitch=F.Pitch;
    P.Shoulders=.14f*F.Glance+(Friend ? -.12f*Halt:.23f*Step);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    if (!Friend) Movement::Sidestep(V,Bones);
    PosadkaFirst::Bow(Bones,.038f+.022f*Speak+(Friend ? .11f*Mic:.069f*Mic-.077f*Step));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (Friend)
    {
        Movement::Receiver(V,Bones);
        // Задерживает друга раскрытой правой ладонью, оставляя левую на телефоне.
        // Не складываем повороты ладони из двух разных жестов в начале
        // предупреждения. Иначе предплечье может перейти на другую дугу.
        const float Talk=V.Now==Phase::After && T<3.f ? 0.f:Speak;
        Reach(Bones,-1.f,{-.235f,1.04f,.282f},{.22f,.17f,.88f},{1.f,.12f,.05f},
              .72f*Talk*(1.f-Halt),-.48f);
        if (Halt>0.f)
        {
            const auto A=Where(V,true);
            const auto Chest=PosadkaFirst::Get(Bones,2);
            const auto Axes=PosadkaFirst::Axes::Read(Chest);
            const auto InChest=[&](PosadkaRig::Vec U)
            {
                return PosadkaRig::Vec{U.Dot(Axes.X),U.Dot(Axes.Y),U.Dot(Axes.Z)};
            };
            const auto Wrist=PosadkaFirst::Local(A,{25.f,1.2f,132.4f});
            Reach(Bones,-1.f,InChest(Wrist+Chest.Point({})*(-1)),
                  InChest({-.77f,.26f,.68f}),InChest({-.61f,.18f,-.76f}),Halt,-.52f);
        }
    }
    else
    {
        // Реплика про сахар сопровождается взглядом и рукой к окну.
        // Услышав повтор, Царёв идёт к двери и останавливается вполоборота.
        const float Tea=V.Now==Phase::Entry ? Beat(T,9.09f,9.87f,10.74f,11.98f):0.f;
        const float Bass=V.Now==Phase::Source && V.Pick==2 ? Beat(T,3.14f,3.96f,5.32f,6.58f):0.f;
        Reach(Bones,1.f,{.194f,1.02f,.349f},{-.23f,.22f,.88f},{1.f,.19f,.04f},
              std::max(Tea,.68f*Speak),-.38f);
        Reach(Bones,-1.f,{-.152f,1.203f,.295f},{.64f,.37f,.7f},{.54f,-.67f,-.24f},Bass,-.32f);
        Reach(Bones,-1.f,{-.427f,1.085f,.223f},{-.84f,-.23f,.77f},{.78f,.11f,.88f},Step,-.3f);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.21f*F.Glance;Layer.EyePitch=.27f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
