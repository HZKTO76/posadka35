// №93. Проход по площадке после посадки. Метки в сантиметрах крыши,
// цели суставов в локальных метрах P35H. Время 0..6 — проход, 6..12 —
// кольцо ожидания сигнала, 100..103 — два удара в створку и отход кисти.
#pragma once
#include "PosadkaTermsPose.h"

namespace PosadkaSummit::Walk
{
namespace Detail
{
using PosadkaFirst::Mark;
using namespace PosadkaReunion::Gesture;
using PosadkaTerms::Players::Arm;
using PosadkaTerms::Players::Mix;
using PosadkaTerms::Players::Place;
constexpr float HalfTurn=3.14159265f;

inline float Smooth(double T,double A,double B)
{
    const float X=float(std::clamp((T-A)/(B-A),0.,1.));
    return X*X*(3.f-2.f*X);
}
inline float Pulse(double T,double A,double B,double C,double D)
{
    return Smooth(T,A,B)*(1.f-Smooth(T,C,D));
}

struct Steps
{
    bool Friend;
    int Count;
    double N;

    Steps(double T,bool U):Friend(U),Count(U ? 16:15),
        N(std::clamp((T-(U ? .40:.25))*Count/5.4,0.,double(Count))) {}

    Mark At(double Beat) const
    {
        // Одинаковая длина шагов в середине прохода. Разгон и торможение
        // занимают по полторы доли и сокращают только крайние шаги.
        const double A=std::clamp(Beat,0.,double(Count));
        const double S=std::min(A,Count-A);
        const double D=(S<1.5 ? S*S/3.:S-.75)/(Count-1.5);
        const float W=float(A<Count*.5 ? D:1.-D);
        const float Turn=Smooth(A,Count-2.35,Count);
        return Friend ? Mark{190.f+1150.f*W,61.f-14.f*W,0.f,0.f}:
            Mark{212.f+1063.f*W,-54.f+8.f*W,0.f,19.f*Turn};
    }
    Vec Plant(int I,float Side) const
    {
        const auto M=At(I<=0 ? 0.:I>=Count-1 ? Count:I+.5);
        const float Width=I<=0 || I>=Count-1 ? .135f:.105f;
        return Place(M,{Width*Side,Friend ? .0878f:.0914f,0});
    }

    // Пятка опорной ноги стоит в координатах крыши. Отрыв соседней
    // стопы начинается только после постановки опорной.
    Vec Ankle(float Side,float& Toe) const
    {
        const int Parity=Side<0 ? 0:1;
        const int Prev=int(2*std::floor(.5*(N-Parity)))+Parity;
        const float F=Smooth(N,Prev+1,Prev+2);
        auto Target=Mix(Plant(Prev,Side),Plant(Prev+2,Side),F);
        const float Lift=4.f*F*(1.f-F);
        Target.Z+=(Friend ? 13.8f:11.6f)*Lift;
        Toe=Lift*(.59f-.95f*F);
        auto P=PosadkaFirst::Local(At(N),Target);
        // При вынесенной вперёд голени веса пятки поднимают заднюю часть
        // подошвы. Опускание лодыжки возвращает контакт к удару шага.
        P.Y-=.0112f*Smooth(P.Z,.01,.405);
        return P;
    }
};

inline void Legs(const Steps& Walk,float Duck,float Breath,float Lean,float* Bones)
{
    const float Phase=float(Walk.N)*HalfTurn;
    const float Move=Pulse(Walk.N,0.,1.5,Walk.Count-1.5,Walk.Count);
    const float Heel=std::cos(Phase);
    Vec Hip{-.023f*std::sin(Phase)+.009f*Breath,
            .918f-.064f*Duck-Move*(.017f+.064f*Heel*Heel)+.0035f*Breath,.018f*Lean};
    float Toes[2];
    Vec Ankles[2];
    for (int J=0;J<2;++J)
    {
        const float S=J ? -1.f:1.f;
        Ankles[J]=Walk.Ankle(S,Toes[J]);
        const auto D=Ankles[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        Hip.Y=std::min(Hip.Y,Ankles[J].Y+std::sqrt(std::max(.15f,.854f*.854f-D.X*D.X-D.Z*D.Z)));
    }
    const auto Shift=Hip+Get(Bones,0).Point({0,.94f,0})*(-1);
    for (int K=0;K<25;++K)
    {
        Bones[K*12+3]+=Shift.X;Bones[K*12+7]+=Shift.Y;Bones[K*12+11]+=Shift.Z;
    }
    for (int J=0;J<2;++J)
    {
        const int K=13+4*J;
        const float S=J ? -1.f:1.f;
        const Vec Base{.095f*S,.94f,0},Knee{Base.X,.50f,0},Ankle{Base.X,.08f,0};
        const auto Start=Get(Bones,0).Point(Base);
        const auto D=Ankles[J]+Start*(-1);
        const auto Axis=D.Unit();
        const Vec Pole{.118f*S,0,1};
        const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
        const float Span=std::clamp(std::sqrt(D.Size2()),.1f,.859f);
        const float Along=(Span*Span+.44f*.44f-.42f*.42f)/(2.f*Span);
        const auto A=Axis*Along+Bend*std::sqrt(std::max(0.f,.44f*.44f-Along*Along));
        const auto B=Axis*Span+A*(-1);
        const auto Hinge=Cross(A,B).Unit();
        const auto Thigh=Axes::Aim(A,Hinge).Put(Bones,K,Base,Start);
        const auto Shin=Axes::Aim(B,Hinge).Put(Bones,K+1,Knee,Thigh.Point(Knee));
        const float C=std::cos(Toes[J]),Sin=std::sin(Toes[J]);
        const Axes Boot{{1,0,0},{0,C,Sin},{0,-Sin,C}};
        Boot.Put(Bones,K+2,Ankle,Shin.Point(Ankle));
        std::memcpy(Bones+12*(K+3),Bones+12*(K+2),12*sizeof(float));
    }
}

inline float Hit(double Knock)
{
    return Pulse(Knock,.17,.313,.335,.49)+Pulse(Knock,.785,.931,.95,1.13);
}

inline void Hands(float* Bones,const Steps& Walk,float Breath,double T,double Knock)
{
    const float Move=Pulse(Walk.N,0.,1.86,Walk.Count-1.81,Walk.Count);
    const float Swing=Move*std::cos(HalfTurn*float(Walk.N));
    const float Brace=1.f-Smooth(T,.88,1.84);
    const float Contact=Hit(Knock);
    const float Raised=Smooth(T,4.83,5.84)*(1.f-Smooth(Knock,1.29,1.99));
    for (float S:{1.f,-1.f})
    {
        const float Fold=std::max(S*Swing,0.f);
        Vec Wrist{S*(.252f+.025f*Move),.875f+.091f*Swing*Swing+.079f*Fold+.009f*Breath,
                  .047f+S*Swing*.315f+.015f*Move+.048f*Brace};
        Vec Fingers{-.16f*S,-.98f+.37f*Fold,.28f*Move+.53f*Fold+.04f*Breath};
        Vec Back{.87f,.23f*S,.09f*S};
        float Curl=.16f+.21f*Move;
        if ((Walk.Friend && S<0.f) || (!Walk.Friend && S>0.f))
        {
            // С прикрытой от потока щекой отходят от вертолёта.
            Wrist=Mix(Wrist,{.259f*S,1.315f+.026f*Breath,.412f},Brace);
            Fingers=Mix(Fingers,{-.34f*S,.76f,.39f},Brace);
            Back=Mix(Back,{.93f,.23f*S,.17f*S},Brace);
            Curl*=1.f-Brace;
        }
        if (Walk.Friend && S>0.f)
        {
            // Левая рука взведена до сигнала. Пясть идёт по короткой
            // дуге и уходит до разблокировки замка в 1,58 с.
            Wrist=Mix(Wrist,{.169f,1.365f+.027f*Contact+.012f*Breath,.322f+.14130f*Contact},Raised);
            Fingers=Mix(Fingers,{.05f,.414f*(1.f-Contact),.996f},Raised);
            Back=Mix(Back,{.98f,.18f,.01f},Raised);
            Curl+=Raised*(.98f-Curl);
        }
        else if (!Walk.Friend && S<0.f)
        {
            // Царёв отмечает две доли ладонью, пока Утюг слушает замок.
            const float Signal=Smooth(T,4.61,5.43)*(1.f-Smooth(Knock,1.24,2.11));
            Wrist=Mix(Wrist,{-.213f,1.292f+.019f*Breath-.095f*Contact,.36f},Signal);
            Fingers=Mix(Fingers,{.11f,.66f-.84f*Contact,.92f},Signal);
            Back=Mix(Back,{.82f,.13f,.11f},Signal);
            Curl*=1.f-Signal;
        }
        Arm(Bones,S,Wrist,Fingers,Back,Curl,-.75f);
    }
}
}

inline PosadkaFirst::Mark Where(double T,bool Friend)
{
    const Detail::Steps Walk(T,Friend);
    return Walk.At(Walk.N);
}

inline float Pose(double T,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones || !std::isfinite(T)) return 0.f;
    using namespace Detail;
    const double Knock=T>=100. ? T-100.:-1.;
    const double Time=T<6. ? T:6.+(Knock>=0. ? Knock:std::fmod(T-6.,6.));
    const Steps Walk(Time,Friend);
    const float Duck=1.f-Smooth(Time,.96,2.53);
    const float Lean=Smooth(Knock,.96,1.57)*(1.f-Smooth(Knock,2.33,3.));
    const float Phase=(float(Time)-6.f)*HalfTurn/3.f;
    const float Breath=std::sin(Phase*2.f+(Friend ? .33f:1.67f));
    const float Clock=Time<6. ? float(Time):6.f+.78f*std::sin(Phase);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    const float See=Friend ? -1.f:1.f;
    const float Check=Knock>=0. ? 0.f:Pulse(Time,5.22,5.62,5.63,6.)+
        Pulse(Time,6.44,6.91,7.87,8.44)+Pulse(Time,9.23,9.92,10.46,11.23);
    P.Focus=1.f;
    P.Turn=See*(.025f*Breath+(Friend ? .81f:.48f)*Check)-.09f*Lean;
    P.Shoulders=See*(.091f*Check-.089f*Duck);
    P.Pitch=.21f*Duck-.143f*Lean-.048f*Hit(Knock);
    P.Lean=.016f*Breath-.056f*Lean;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    Legs(Walk,Duck,Breath,Lean,Bones);
    PosadkaFirst::Bow(Bones,.061f+.281f*Duck+.175f*Lean+.035f*Hit(Knock));
    PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    Hands(Bones,Walk,Breath,Time,Knock);
    Layer.Clock=0.f;
    Layer.EyeYaw=See*(.21f*Check+.023f*Breath);
    Layer.EyePitch=.071f*Duck-.045f*Lean;
    Layer.Gaze(Rig,Bones,2.f);
    const float EyeTime=float(Time-6.)+(Friend ? .71f:0.f);
    return T<6. ? Layer.Closed:std::max(Pulse(EyeTime,1.37,1.43,1.45,1.55),
                                        Pulse(EyeTime,4.47,4.54,4.57,4.67));
}
}
