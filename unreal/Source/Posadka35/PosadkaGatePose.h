// «Столько зим». Координаты площадки в см UE. С улицы (+Y) смотрим на ворота.
// Оба героя, включая дубль без ответа, играют на одной временной шкале.
#pragma once
#include "PosadkaGateTake.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"

namespace PosadkaGate
{
using PosadkaFirst::Window;
using PosadkaFirst::Ramp;
using PosadkaRig::Vec;

inline constexpr PosadkaFirst::Mark Stage(bool Utug)
{
    return Utug ? PosadkaFirst::Mark{54,0,0,172}:PosadkaFirst::Mark{-54,0,0,8};
}

inline PosadkaFirst::Shot Camera(const Take& Scene)
{
    const double T=Scene.T;
    // Не пересекаем линию диалога. На стуках опускаемся к нагрудному карману.
    if (T<1.47) return {{-28+12*T,333-23*T,146},{0,-4,128},57,0};
    if (T<2.92)
    {
        const double Down=Ramp(float((T-1.62)/.53));
        return {{-65,102-5*T,162-14*Down},{45,3,161-12*Down},50,1};
    }
    // От появления подсказки до размыкания рук видны и глаза, и кулаки.
    if (T<5.25) return {{-12+7*(T-3),211-6*(T-3),148},{0,4,148},48,2};
    if (T<6.84) return {{72,77-5*(T-5),161},{-44,3,161},38,3};
    if (T<8.61) return {{-81,85-6*(T-7),165},{44,3,161},38,4};
    return {{21-9*(T-8.61),224+14*(T-8.61),143},{0,-1,142},49,5};
}

inline PosadkaFace::Cue Face(const Take& Scene,bool Utug)
{
    const float T=float(Scene.T);
    const float Search=Window(T,-.32f,.44f,1.42f,2.25f);
    const float Wait=Window(T,2.41f,3.12f,4.f,4.66f);
    const float Meet=Window(T,4.f,4.69f,5.17f,6.36f);
    const float Truth=Window(T,5.05f,5.83f,6.58f,7.48f);
    const float Home=Window(T,6.85f,7.59f,9.3f,10.58f);
    const bool Uneasy=Scene.Lie || Scene.Late;
    PosadkaFace::Cue C{};
    C.Smile=(Uneasy ? .02f:.21f)*Search+(Scene.Hit ? (Utug ? .65f:.43f)*Meet:0.f)
        +(Scene.Lie ? .12f:Scene.Hit ? .48f:.26f)*Home;
    C.Brow=(Utug ? .49f:-.18f)*Search+.23f*Wait+
        (Scene.Hit ? .32f:-.38f)*Meet+(Scene.Lie ? -.58f:.16f)*Truth+.11f*Home;
    C.Tension=(Uneasy ? .41f:.09f)*Search+.25f*Wait+
        (Scene.Hit ? .02f:.38f)*Meet+(Uneasy ? .47f:.06f)*Truth+.05f*Home;
    C.Squint=(Scene.Late ? .21f:.05f)*Search+.16f*Meet+.14f*Home;
    if (Utug)
    {
        PosadkaFace::Say(C,Scene.Opening(),T-.30f,1.75f);
        PosadkaFace::Say(C,Scene.Closing(),T-6.85f,2.85f);
    }
    else PosadkaFace::Say(C,Scene.Answer(),T-4.15f,2.4f);
    return C;
}

// Плечо и локоть P35G. Кулак задаём от пясти, не притягиваем вершины
// к руке партнёра. Пальцы складываются в два приёма, большой ложится позже.
inline void Fist(float* Bones,float Weight,Vec WristTarget,float Angle,float Clench,float Tilt,float Bump)
{
    using namespace PosadkaReunion::Gesture;
    if (Weight<=0) return;
    const auto Chest=Get(Bones,2);
    constexpr Vec Shoulder{-.1803f,1.383f,-.005f},Elbow{-.1803f,1.093f,-.005f},Wrist{-.1803f,.838f,-.005f};
    const Vec D=WristTarget+Chest.Point(Shoulder)*(-1);
    // При сближении кулаков подводим локоть под пясть. Оставляем
    // расстояние до куртки, цель контакта и разворот костяшек прежние.
    const Vec Axis=D.Unit(),Pole{-.72f+.55f*Bump,-1.f+.10f*Bump,-.16f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float L=std::clamp(std::sqrt(D.Size2()),.0351f,.5449f);
    const float Along=(L*L+.29f*.29f-.255f*.255f)/(2*L);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along),Lower=Axis*L+Upper*(-1);
    const Vec Hinge=Cross(Lower,Upper).Unit();
    const Vec Side{std::cos(Angle),0,-std::sin(Angle)},Vertical{0,1,0},Forward{std::sin(Angle),0,std::cos(Angle)};
    const Vec Palm=Vertical*std::sin(Tilt)+Forward*(-std::cos(Tilt));
    const Vec Across=Vertical*std::cos(Tilt)+Forward*std::sin(Tilt);
    const float RollIn=0.22f*Bump;
    const Vec Back=Side*std::cos(RollIn)+Across*(-std::sin(RollIn));
    const Vec Up=Across*std::cos(RollIn)+Side*std::sin(RollIn);
    const auto BendFingers=[&](float A)
    {
        const float C=std::cos(A),S=std::sin(A);
        return Axes{Back*C+Palm*S,Palm*C+Back*(-S),Up};
    };
    const auto Set=[&](int I,Vec Bind,const PosadkaRig::Transform& Parent,Axes Goal)
    {
        return Goal.BlendFrom(Axes::Read(Get(Bones,I)),Weight).Put(Bones,I,Bind,Parent.Point(Bind));
    };
    const auto A=Set(9,Shoulder,Chest,Axes::Aim(Upper,Hinge));
    const auto B=Set(10,Elbow,A,Axes::Aim(Lower,Hinge*.47f+Back*.53f));
    const auto Hand=Set(11,Wrist,B,BendFingers(0));
    const auto Inner=Set(12,{-.1783f,.723f,-.0027f},Hand,BendFingers(.37f+.87f*Clench));
    Set(22,{-.1673f,.6914f,-.0081f},Inner,BendFingers(.8f+1.59f*Clench));
    const auto Thumb=BendFingers(-.04f*Clench);
    const float Roll=.64f*Clench;
    const Vec Pad=Up*std::cos(Roll)+Thumb.Y*(-std::sin(Roll));
    const Vec Base=Thumb.Y*std::cos(Roll)+Up*std::sin(Roll);
    const float C=std::cos(.65f*Clench),S=std::sin(.65f*Clench);
    Set(24,{-.1463f,.7826f,.0413f},Hand,{Thumb.X*C+Pad*(-S),Base,Thumb.X*S+Pad*C});
}

inline float Knock(float T)
{
    return Window(T,2.04f,2.20f,2.22f,2.40f)+Window(T,2.42f,2.58f,2.60f,2.78f);
}

inline float Pose(const Take& Scene,bool Utug,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Avatar,float* Bones)
{
    if (!Bones) return 0;
    const float T=std::isfinite(Scene.T) ? std::clamp(float(Scene.T),0.f,10.f):0.f;
    const bool Reply=Scene.Hit && T>4;
    const float Tap=Knock(T);
    const float Nod=Window(T,4.22f,4.65f,4.71f,5.27f);
    const float Down=Window(T,Utug ? 2.51f:1.85f,Utug ? 3.19f:2.57f,4.26f,5.12f);
    const float Shame=Window(T,5.06f,5.72f,6.33f,7.31f);
    const float Go=Window(T,8.18f,8.96f,9.31f,10.30f);
    const float Lift=Utug ? Window(T,1.15f,2.01f,5.36f,6.39f):
                      Window(T,3.03f,4.02f,4.98f,6.06f);
    const float Bump=Reply ? Window(T,4.01f,4.60f,4.72f,5.43f):0.f;
    const float Offer=Ramp((T-2.77f)/.92f);
    auto Layer=PosadkaDuoPose::State{}.Frame(T,Utug,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Shoulders=-.089f*Lift+.041f*Go;
    P.Turn=(Utug ? .14f:-.14f)-P.Shoulders+(Utug ? .41f:-.28f)*Go;
    P.Pitch=-.28f*Down-(Reply ? .094f:.17f)*Nod+(Utug ? -.031f*Tap:
        -(Scene.Lie || Scene.Late ? .21f:.04f)*Shame);
    Layer.EyePitch=-.25f*Down+(Utug ? -.042f*Tap:-.095f*Shame);
    Layer.EyeYaw=(Utug ? .16f:-.18f)*Window(T,8.05f,8.55f,9.16f,9.8f);
    Layer.Gaze(Avatar,Bones,2);
    Gait.Sample(T,0,0,0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,.061f*Bump+.016f*Down);
    if (Lift>0)
    {
        const float Arc=4*Lift*(1-Lift);
        const auto M=Stage(Utug);
        const Vec Meet=PosadkaFirst::Local(M,{Utug ? 12.566f:-12.566f,Utug ? 2.09f:7.91f,134});
        const Vec Start=Utug ? Vec{-.063f,1.339f,.264f-(.0446f+.0016f*Ramp((T-2.24f)/.14f))*Tap}:
                               Vec{-.245f,1.036f,.261f};
        const Vec Waiting=Utug ? Vec{-.118f,1.26f,.301f}:Start;
        const Vec Target=(Start*(1-Offer)+Waiting*Offer)*(1-Bump)+Meet*Bump+
                         Vec{-.11f*Arc,-.018f*Arc,.042f*Arc};
        const float Angle=(Utug ? 1.41f-.96f*Offer:.28f)*(1-Bump)+(Utug ? -.139626f:.139626f)*Bump;
        const float Curl=Utug ? 1.f-.43f*Ramp((T-4.86f)/.57f):.18f+.82f*Bump;
        Fist(Bones,Lift,Target,Angle,Curl,-0.11f*Bump,Bump);
    }
    return Layer.Closed;
}

// У четырёх пальцев в P35G общие фаланги. Доворачиваем ногтевые
// фаланги вокруг местного сгиба и собираем веер от мизинца к указательному.
inline void Grip(const Take& S,bool Friend,const float* Bones,const PosadkaRig::Vertex& V,
                 Vec& P,Vec* N=nullptr,Vec* Tangent=nullptr)
{
    if (V.P.Y>.764f || V.P.Y<.60f || V.P.X>-.11f || V.P.X<-.25f) return;
    float Amount=0;
    for (int I=0;I<4;++I)
        if (V.Joint[I]==11 || V.Joint[I]==12 || V.Joint[I]==22) Amount+=V.Weight[I]/255.f;
    const float T=float(S.T);
    Amount*=Friend ? Window(T,2.79f,3.64f,5.1f,5.92f):
        S.Hit ? Window(T,4.01f,4.56f,4.78f,5.4f):0.f;
    if (Amount<=0.f) return;
    const auto Hand=PosadkaFirst::Get(Bones,11);
    const auto Wrist=Hand.Point({-.1803f,.838f,-.005f}).UE(100);
    const Vec In=Hand.Rotate({1,0,0}).UE(),Forward=Hand.Rotate({0,-1,0}).UE(),Up=Hand.Rotate({0,0,1}).UE();
    const Vec D=P+Wrist*(-1);
    const float Across=100*V.P.Z;
    const float Pinky=Ramp((-Across-1.2f)/2.9f),Index=Ramp((Across-1.4f)/2.f);
    const float Fold=Ramp((.763f-V.P.Y)/.049f)*Amount;
    const float Angle=Amount*Ramp((.693f-V.P.Y)/.036f)*(1.19f-.57f*Index);
    const float C=std::cos(Angle),Sin=std::sin(Angle);
    const auto Turn=[&](Vec A)
    {
        const float X=A.Dot(In),Y=A.Dot(Forward);
        return In*(X*C+Y*Sin)+Forward*(Y*C-X*Sin)+Up*A.Dot(Up);
    };
    const Vec Joint=In*(4.22f-.15f*Index)+Forward*(9.25f+.59f*Pinky);
    P=Wrist+Joint+Turn(D+Joint*(-1))+Forward*(Fold*(-1.36f*Pinky-.25f+.52f*Ramp((.682f-V.P.Y)/.04f)))+
        Up*(Fold*(-.14f*Across+.54f*Pinky+.81f*Ramp((-Across+.4f)/2.2f)));
    if (N) *N=Turn(*N);
    if (Tangent) *Tangent=Turn(*Tangent);
}
}
