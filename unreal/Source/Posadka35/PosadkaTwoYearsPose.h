// №93. Два года спустя. Мир в см UE, цели суставов в метрах P35H.
// +X от ворот к машине. Оба актёра и камера читают одни часы.
#pragma once
#include "PosadkaApartPose.h"
#include "PosadkaGatePose.h"

namespace PosadkaTwoYears
{
using PosadkaFirst::Mark;
inline constexpr double Touch=7.39,Release=7.53;
namespace Greeting
{
using namespace PosadkaReunion::Gesture;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Place;
using PosadkaTerms::Players::Mix;
using PosadkaTerms::Players::Distance;
using PosadkaTerms::Players::Rad;
using PosadkaClash::Acting::Ease;
using PosadkaClash::Acting::Pulse;

struct Walk
{
    double T,N;
    bool Friend;
    Walk(double Time,bool U):T(std::clamp(Time,0.,12.)),
        N(U ? std::clamp((T-5.15)/.61,0.,2.)+std::clamp((T-8.83)/.61,0.,3.):
              std::clamp((T-1.60)/.61,0.,8.)),Friend(U) {}
    Mark At(double Step) const
    {
        if (Friend)
        {
            const float Approach=Distance(Step,2.);
            const float Turn=Ease(Step,2.,4.83);
            return {445.f-18.f*Approach+5.f*Turn,19.f*Approach+26.f*Turn,
                0.f,180.f+6.f*Approach+104.f*Turn};
        }
        const float D=Distance(Step,8.);
        return {-85.f+390.f*D,-19.f*Ease(D,.16,.85),0.f,
            -4.f*Pulse(D,.12,.33,.62,.91)+6.f*Ease(Step,5.,8.)};
    }
    float Pace() const
    {
        return Friend ? .48f*Pulse(N,0.,.75,1.11,2.)+.64f*Pulse(N,2.,2.94,4.13,5.):
            Pulse(N,0.,1.36,6.71,8.);
    }
    float Swing() const {return std::cos(float(N)*3.14159265f)*Pace();}
    float Meet() const {return Pulse(T,6.96,Touch,Release,7.95);}
    // Пятка и угол ботинка фиксированы в мировых координатах, в том числе
    // когда Утюг пропускает друга вперёд и сам переступает на месте.
    Vec Ankle(float S,float& Toe,float& Angle) const
    {
        const int Odd=S>0.f ? 1:0;
        const int Prev=int(2.*std::floor((N-Odd)*.5))+Odd;
        const auto Plant=[&](int I,float& Heading)
        {
            const double K=I<=0 ? 0.:Friend ? (I<=2 ? 2.:I==3 ? 3.42:5.):I>=7 ? 8.:I+.49;
            const auto M=At(K);
            const bool Turning=Friend && I>=3;
            Heading=M.Yaw-(Turning ? 13.f:4.f)*S;
            const float Width=Turning ? .155f:(I<=0 || Friend || I>=7 ? .132f:.099f);
            return Place(M,{S*Width,Friend ? .0878f:.0914f,0.f});
        };
        float From,To;
        const auto A=Plant(Prev,From),B=Plant(Prev+2,To);
        const float W=Ease(N,Prev+1.,Prev+2.);
        const float Lift=4.f*W*(1.f-W);
        auto P=Mix(A,B,W);
        P.Z+=Lift*(Friend ? 7.4f:9.8f);
        const auto M=At(N);
        Toe=Lift*(.40f-.65f*W);
        Angle=(From+W*(To-From)-M.Yaw)*Rad;
        return PosadkaFirst::Local(M,P);
    }
};
}

inline Mark Where(double T,bool Friend)
{
    const Greeting::Walk R(T,Friend);
    return R.At(R.N);
}

inline PosadkaFace::Cue Face(double T,bool Friend)
{
    using namespace Greeting;
    const Walk R(T,Friend);
    const auto M=Where(T,Friend),Other=Where(T,!Friend);
    const float Yaw=M.Yaw*Rad;
    const float Across=std::remainder(std::atan2(Other.Y-M.Y,Other.X-M.X)-Yaw,6.2831853f);
    const float Car=std::remainder(std::atan2(-70.f-M.Y,640.f-M.X)-Yaw,6.2831853f);
    const float Spot=Ease(T,Friend ? 2.59:3.13,Friend ? 3.39:3.86);
    const float Notice=Pulse(T,2.48,3.27,3.49,4.21);
    const float Smile=Ease(T,Friend ? 3.37:3.71,Friend ? 4.24:4.68);
    const float Joy=Pulse(T,5.85,6.83,7.87,8.78);
    const float Nod=Pulse(T-(Friend ? 0.:.51),3.89,4.14,4.24,4.61);
    const float Hands=Pulse(T,6.39,6.96,7.33,7.84);
    const float Look=Ease(T,Friend ? 8.48:9.1,Friend ? 9.34:10.3);
    const float Remember=Pulse(T,9.26,10.22,10.69,11.65);
    PosadkaFace::Cue F;
    F.Glance=Across*(1.f-Look)+std::clamp(Car,-1.2f,1.2f)*Look+
        (Friend ? -.24f:.26f)*(1.f-Spot);
    F.Pitch=.038f-(Friend ? .012f:.14f)*(1.f-Spot)-.173f*Nod-.365f*Hands-.127f*Look;
    F.Brow=-.21f+.56f*Notice+.34f*Spot+.22f*Joy+.32f*Remember;
    F.Smile=(Friend ? .68f:.57f)*Smile+.19f*Joy+.19f*Remember;
    F.Jaw=.028f+.041f*Notice+.042f*Smile+.101f*Joy+.06f*Remember;
    F.Squint=.096f+.11f*Notice+.16f*Smile+.067f*Joy;
    F.Downturn=(Friend ? .51f:.24f)*(1.f-.92f*Smile);
    F.Tension=.43f-.34f*Smile;
    return F;
}

namespace Greeting
{
inline void Legs(const Walk& R,float* B)
{
    const float Wave=std::sin(float(R.N)*3.14159265f);
    const float Pace=R.Pace();
    Vec Hip{-.023f*Wave,.924f-.03f*Pace-.018f*Wave*Wave-.013f*R.Meet(),.016f*R.Meet()};
    Vec Feet[2];
    float Toes[2],Yaw[2];
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        Feet[J]=R.Ankle(S,Toes[J],Yaw[J]);
        const auto D=Feet[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        Hip.Y=std::min(Hip.Y,Feet[J].Y+std::sqrt(std::max(.1f,.851f*.851f-D.X*D.X-D.Z*D.Z)));
    }
    const auto Shift=Hip+Get(B,0).Point({0,.94f,0})*(-1);
    for (int K=0;K<25;++K)
    {
        B[K*12+3]+=Shift.X;B[K*12+7]+=Shift.Y;B[K*12+11]+=Shift.Z;
    }
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        const float C=std::cos(Yaw[J]),A=std::sin(Yaw[J]);
        const float P=std::cos(Toes[J]),Q=std::sin(Toes[J]);
        const Axes Boot{{C,0,A},{-A*Q,P,C*Q},{-A*P,-Q,C*P}};
        PosadkaApart::Motion::Leg(B,J,Feet[J],Boot,{.14f*S-.55f*A,0,.45f+.55f*C});
    }
}

inline void Hands(const Walk& R,float* B)
{
    const float Swing=R.Swing();
    const float Invite=R.Friend ? Pulse(R.T,8.65,9.47,10.49,11.32):0.f;
    const float Out=Ease(R.T,9.28,10.29);
    const float Pocket=R.Friend ? Pulse(R.T,9.08,9.8,10.53,11.16):0.f;
    const float Press=R.Friend ? Pulse(R.T,10.08,10.18,10.21,10.36):0.f;
    for (float S:{1.f,-1.f})
    {
        Vec Wrist{S*(.304f+.015f*R.Pace()),.902f+.082f*Swing*Swing,.078f+.223f*Swing*S};
        Vec Fingers{-.129f*S,-.92f,.32f+.32f*S*Swing},Back{1.f,.17f*S,.095f*S};
        float Fold=.21f;
        if (S<0.f)
        {
            // Утюг оборачивается сам, затем раскрывает ладонь в сторону машины.
            Wrist=Mix(Wrist,{-.344f-.136f*Out,1.303f-.16f*Out,.156f+.167f*Out},Invite);
            Fingers=Mix(Fingers,{-.66f,.64f-.58f*Out,.43f+.29f*Out},Invite);
            Back=Mix(Back,{.11f,.85f,-.5f},Invite);
            Fold*=1.f-Invite;
        }
        else if (Pocket>0.f)
        {
            Wrist=Mix(Wrist,{.276f,1.002f,.148f},Pocket);
            Wrist.X+=.071f*Pocket*(1.f-Pocket);
            Fingers=Mix(Fingers,{-.14f,-.94f,.074f},Pocket);
            Fold+=.32f*Pocket;
        }
        Arm(B,S,Wrist,Fingers,Back,Fold,-.67f);
        if (S>0.f && Pocket>0.f)
        {
            // Короткий нажим у левого кармана до отклика замка «Читырки».
            const auto Hand=Get(B,7);
            const auto Palm=Axes::Read(Hand);
            const float Angle=.23f*Pocket+.37f*Press;
            const float C=std::cos(Angle),A=std::sin(Angle);
            const Vec At{.1463f,.7826f,.0413f};
            Axes{Palm.X*C+Palm.Z*(-A),Palm.Y,Palm.Z*C+Palm.X*A}.Put(B,23,At,Hand.Point(At));
        }
    }
    // Тот же приветственный жест, что в «Столько зим». Сближаются
    // средние костяшки правых рук. Утюг начинает чуть раньше.
    const float Lift=Pulse(R.T-(R.Friend ? 0.:.15),6.41,6.97,7.75,8.35);
    if (Lift>0.f)
    {
        const float Meet=R.Meet(),Side=R.Friend ? 1.f:-1.f;
        const auto M=R.At(R.N);
        // В точке встречи оставляем между костяшками менее миллиметра.
        const auto End=PosadkaFirst::Local(M,{366.f+Side*12.588f,-Side*2.644f,128.07f});
        const Vec Start{-.236f,1.146f,.263f};
        const Vec Target=Mix(Start,End,Meet)+Vec{-.047f,.078f,.042f}*(4.f*Meet*(1.f-Meet));
        PosadkaGate::Fist(B,Lift,Target,(.31f-.20528025f*Meet),.46f+.54f*Meet,-.11f*Meet,Meet);
        // Обе кисти немного разворачиваются внутрь, костяшками навстречу.
        const float Roll=.215f*Meet;
        if (Roll>0.f)
        {
            const auto Hand=Get(B,11);
            const Vec Wrist=Hand.Point({-.1803f,.838f,-.005f});
            const Vec Axis=Hand.Rotate({0.f,-1.f,0.f});
            const float C=std::cos(Roll),S=std::sin(Roll);
            const auto Rotate=[&](Vec P){return P*C+Cross(P,Axis)*S+Axis*((1.f-C)*Axis.Dot(P));};
            for (int J:{11,12,22,24})
            {
                const auto Old=Get(B,J);
                const auto V=Axes::Read(Old);
                Axes{Rotate(V.X),Rotate(V.Y),Rotate(V.Z)}.Put(B,J,{},Wrist+Rotate(Old.Point({})+Wrist*(-1)));
            }
        }
    }
}
}

inline float Pose(double T,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Greeting;
    const Walk R(T,Friend);
    const float Clock=float(R.T);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(R.T,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Pitch=F.Pitch;
    P.Shoulders=.17f*F.Glance+.113f*R.Swing()-.121f*R.Meet();
    P.Turn=.79f*F.Glance+.102f*R.Meet()-.066f*R.Swing();
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    Legs(R,Bones);
    PosadkaFirst::Bow(Bones,.034f+.038f*R.Pace()+.087f*R.Meet());
    PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    Hands(R,Bones);
    const auto Eyes=Face(R.T+.147,Friend);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.06f*F.Glance+Eyes.Glance-F.Glance,-.31f,.31f);
    Layer.EyePitch=std::clamp(.34f*F.Pitch+Eyes.Pitch-F.Pitch,-.21f,.18f);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}

// Доворачиваем конечные фаланги вокруг сгиба и собираем разведённые
// пальцы правой руки. В P35H четыре пальца делят две кости, большой
// палец имеет свой сустав. P, N и касательная в локальной системе UE.
inline void Grip(double T,bool Friend,const float* Bones,const PosadkaRig::Vertex& V,
                 PosadkaRig::Vec& P,PosadkaRig::Vec* N=nullptr,PosadkaRig::Vec* Tangent=nullptr)
{
    if (!Bones || T<=6.63 || T>=8.18 || V.P.Y>.81f || V.P.Y<.6f || V.P.X>-.09f || V.P.X<-.25f) return;
    using namespace Greeting;
    const float W=Pulse(T,Friend ? 6.63:6.78,7.29,7.66,8.18);
    if (W<=0.f) return;
    float Amount=0.f,Thumb=0.f;
    for (int I=0;I<4;++I)
    {
        const int K=V.Joint[I];
        if (K==11 || K==12 || K==22) Amount+=W*(V.Weight[I]/255.f);
        if (K==24) Thumb+=W*(V.Weight[I]/255.f);
    }
    if (Amount+Thumb<=0.f) return;
    const auto Hand=Get(Bones,11);
    const Vec Wrist=Hand.Point({-.1803f,.838f,-.005f}).UE(100);
    const Vec In=Hand.Rotate({1,0,0}).UE(),Fwd=Hand.Rotate({0,-1,0}).UE(),Up=Hand.Rotate({0,0,1}).UE();
    const float H=V.P.Y*100.f,Z=V.P.Z*100.f;
    if (Thumb>0.f)
    {
        const float Tilt=Thumb*(.22f+.185f*Ease(-H,-76.,-73.));
        const float C=std::cos(Tilt),S=std::sin(Tilt);
        const auto Roll=[&](Vec D)
        {
            const float F=D.Dot(Fwd),U=D.Dot(Up);
            return Fwd*(F*C+U*S)+Up*(U*C-F*S)+In*D.Dot(In);
        };
        const Vec At=Wrist+Fwd*5.54f+In*3.4f+Up*4.63f;
        P=At+Roll(P+At*(-1))+(In*(-2.95f)+Fwd*.44f)*(Thumb*Ease(-H,-78.,-73.));
        if (N) *N=Roll(*N);
        if (Tangent) *Tangent=Roll(*Tangent);
    }
    if (Amount<=0.f || H>76.4f) return;
    // В исходной кисти ось мизинца идёт под углом к соседнему пальцу.
    // Для его короткой последней фаланги сгиб начинается ближе к запястью.
    const float Pinky=Ease(-Z-.38f*(72.f-H),2.14,3.22),Index=Ease(Z,1.4,3.4);
    const float Fold=Ease(-H,-76.3,-71.4)*Amount;
    const float Angle=Amount*(Ease(-H,-69.3,-65.6)*(1.98f-.33f*Index)+
        1.93f*Pinky*Ease(-H,-72.,-68.8));
    const float C=std::cos(Angle),S=std::sin(Angle);
    const auto Curl=[&](Vec D)
    {
        const float X=D.Dot(In),Y=D.Dot(Fwd);
        return In*(X*C+Y*S)+Fwd*(Y*C-X*S)+Up*D.Dot(Up);
    };
    const Vec Joint=Wrist+In*(4.22f-.15f*Index-1.82f*Pinky)+Fwd*(9.25f+2.04f*Pinky);
    const float Ring=Ease(-Z,.98,2.1);
    const float Close=-1.43f*Ease(-Z,1.2,4.1)-.25f+.37f*Index+
        .52f*Ease(-H,-68.2,-64.2)+.84f*Ease(-H,-68.9,-66.4)*Ring;
    const float Spread=-.14f*Z+1.37f*Pinky+.74f*Ease(-Z,-.4,1.8)-.73f*Index+
        .71f*Ease(-H,-68.6,-65.5)*Ring+.46f*Ease(Z,-.62,.25)*(1.f-Index);
    P=Joint+Curl(P+Joint*(-1))+(Fwd*Close+Up*Spread)*Fold;
    if (N) *N=Curl(*N);
    if (Tangent) *Tangent=Curl(*Tangent);
}
}
