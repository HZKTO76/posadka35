// №92. После побега герои идут по плоскости дороги. Mark в см дорожного
// участка, локальные цели в метрах P35H, +X влево, +Y вверх, +Z вперёд.
#pragma once
#include "PosadkaTermsRun.h"
#include "PosadkaClashStage.h"
#include "PosadkaClashPose.h"

namespace PosadkaTerms
{
namespace Players
{
using PosadkaFirst::Mark;
using namespace PosadkaReunion::Gesture;
using PosadkaClash::Road::Height;
using PosadkaClash::Acting::Ease;
using PosadkaClash::Acting::Mix;
using PosadkaClash::Acting::Pulse;
constexpr float Rad=.01745329252f;

inline Vec Place(Mark M,Vec P)
{
    const float C=std::cos(M.Yaw*Rad),S=std::sin(M.Yaw*Rad);
    return {M.X+100.f*(P.Z*C+P.X*S),M.Y+100.f*(P.Z*S-P.X*C),M.Z+P.Y*100.f};
}

inline Mark ExitMark(const Take& V,int Actor)
{
    const auto B=PosadkaClash::Position(V.Start,PosadkaClash::Coach);
    const auto A=PosadkaClash::Where(V.Start,Actor==1);
    const auto P=PosadkaClash::On(B,{A.X,A.Y,A.Z});
    return {float(P.X),float(P.Y),float(P.Z),float(std::remainder(A.Yaw+B.Yaw,360.))};
}

// Короткий разгон и замедление. Между ними равномерный шаг.
inline float Distance(double Seconds,double Span)
{
    const double U=std::clamp(Seconds/Span,0.,1.);
    const double D=U<.5 ? U:1.-U;
    const double L=(D<.16 ? D*D/.32:D-.08)/.84;
    return float(U<.5 ? L:1.-L);
}
struct Path
{
    Mark Begin;
    int Actor;
    double Delay,Span;
    int Steps;
    Path(const Take& V,int I)
        : Begin(I==2 ? Mark{1043.f,-338.f,0,180.f}:ExitMark(V,I)),Actor(I),
          Delay(I==2 ? 0.:I==1 ? .83:.47),Span(I==2 ? 6.28:I==1 ? 5.34:4.3),
          Steps(I==2 ? 14:I==1 ? 12:9) {}
    Mark At(double T) const
    {
        const float D=Distance(T-Delay,Span);
        float X,Y,Yaw;
        if (Actor==2)
        {
            X=1043.f-580.f*D;
            Y=-338.f-4.f*Ease(-X,-1043,-788)+4.f*Ease(-X,-788,-575)+9.f*Ease(-X,-575,-463);
            Yaw=180.f-98.f*Ease(T,4.46,6.47);
        }
        else
        {
            const bool U=Actor==1;
            X=Begin.X+((U ? 351.f:520.f)-Begin.X)*D;
            Y=Begin.Y+((U ? -81.f:-125.f)-Begin.Y)*D;
            const float Heading=U ? -135.f:-130.f;
            Yaw=Begin.Yaw+(Heading-Begin.Yaw)*Ease(T,Delay-.26,Delay+.74)+
                ((U ? -66.f:-106.f)-Heading)*Ease(T,Delay+Span-1.58,Delay+Span+.12);
        }
        return {X,Y,float(Height(X,Y)),Yaw};
    }
    double Count(double T) const {return std::clamp((T-Delay)*Steps/Span,0.,double(Steps));}
    Vec Foot(double T,float Side) const
    {
        const double N=Count(T);
        const int Pick=Side>0.f ? 0:1;
        const int Index=2*int(std::floor((N-Pick)*.5))+Pick;
        const auto Shoe=[&](int I)
        {
            const auto M=At(I<=0 ? 0.:I>=Steps ? 7.:Delay+Span*I/Steps);
            const auto Q=Place(M,{Side*.14f,0,0});
            return Vec{Q.X,Q.Y,float(Height(Q.X,Q.Y))+(Actor==1 ? 8.78f:9.14f)};
        };
        const float W=Ease(N,Index,Index+1.);
        Vec P=Mix(Shoe(Index),Shoe(Index+2),W);
        if (Index>=0 && Index<Steps) P.Z+=4.f*W*(1.f-W)*(Actor==2 ? 8.5f:7.f);
        return P;
    }
};

inline double SinceShot(const Take& V)
{
    return V.Pick==2 ? V.ResultAge()-1.25:-2.;
}
inline float Raise(const Take& V)
{
    return Ease(V.Clock,4.75,6.5)*(1.f-(V.Pick==1 ? Ease(V.ResultAge(),.12,1.93):Ease(SinceShot(V),.44,2.12)));
}
inline float Kick(const Take& V){return Pulse(SinceShot(V),0.,.065,.082,.34);}
inline float Breath(const Take& V,int I)
{
    return std::sin(float(std::fmod(V.Clock,2512.)*(I==2 ? 2.19:1.79)+I*.79));
}
inline float Voice(const Take& V,int I)
{
    return V.Speaker()==I ? float(V.Voice()):0.f;
}
inline float Gesture(const Take& V,int I)
{
    const float T=float(std::fmod(V.Clock,2512.));
    return (.5f+.5f*std::sin(3.21f*T+I))*(.58f+.42f*std::sin(1.95f*T))*
        Ease(T,6.4,7.1)*(1.f-Ease(V.ResultAge(),0.,.58));
}
}

inline PosadkaFirst::Mark Where(const Take& V,int Actor)
{
    return Players::Path(V,Actor).At(V.Clock);
}

// И кисть, и предмет используют одну систему координат. Начало в середине
// рукояти, ось +X направлена к дульному срезу, верх +Z.
inline float Tilt(const Take& V)
{
    using namespace Players;
    return -71.f+67.f*Raise(V)+14.f*Kick(V)+.59f*Breath(V,0);
}
inline PosadkaFirst::Mark Grip(const Take& V)
{
    using namespace Players;
    const auto M=Where(V,0);
    const float W=Raise(V),K=Kick(V),B=Breath(V,0);
    const float Draw=Pulse(V.Clock,4.71,5.14,5.27,5.8);
    const Vec Local{-.222f+.125f*W-.04f*Draw,
        .881f+.538f*W+.034f*Draw+.053f*K+.005f*B,
        .063f+.5f*W+.106f*Draw-.046f*K};
    const auto P=Place(M,Local);
    const float Aim=std::atan2(-329.f-P.Y,463.f-P.X)/Rad;
    return {P.X,P.Y,P.Z,M.Yaw+W*std::remainder(Aim-M.Yaw,360.f)};
}

inline PosadkaFace::Cue RoadFace(const Take& V,int Actor)
{
    using namespace Players;
    const auto M=Where(V,Actor);
    const bool U=Actor==1,C=Actor==2;
    const auto Other=Where(V,C ? 0:2);
    const float B=Breath(V,Actor),Talk=Voice(V,Actor);
    const float Focus=std::remainder(std::atan2(Other.Y-M.Y,Other.X-M.X)-M.Yaw*Rad,6.28318531f);
    const float Look=U ? Pulse(V.Clock,5.2,5.8,6.37,7.4):0.f;
    const float Relax=V.Pick==1 ? Ease(V.ResultAge(),.18,1.7):0.f;
    const float Jolt=Pulse(SinceShot(V),.013,.084,.144,.47),Down=Ease(SinceShot(V),.31,1.58);
    const float Still=C ? 1.f-Down:1.f;
    const float Side=Gesture(V,Actor);
    PosadkaFace::Cue F;
    F.Glance=Still*std::clamp(Focus+.032f*B+(C ? .22f:-.17f)*Side+Look*.73f+Jolt*(U ? -.54f:.04f),-.88f,.88f);
    F.Pitch=Still*(-.037f-.063f*Side+.022f*B-.057f*Talk+.16f*Jolt)-
        Down*(C ? .39f:.57f)-Relax*(C ? .14f:.07f);
    F.Squint=.15f*Still+.27f*Jolt+.09f*Raise(V);
    F.Brow=Still*((C ? .26f:-.18f)+.32f*Talk-.19f*Side+.42f*Jolt);
    F.Smile=Relax*(C ? .19f:U ? 0.f:.02f);
    F.Downturn=U ? .77f+.19f*Down-.15f*Relax:.18f+Down*.27f;
    F.Tension=Still*(.49f+.28f*Raise(V)+.17f*Talk-.29f*Relax);
    F.Jaw=.026f+.66f*Talk+.21f*Jolt;
    F.Round=Talk*(.36f+.2f*B);
    if (V.Speaker()==Actor)
    {
        PosadkaFace::Cue Phoneme;
        PosadkaFace::Say(Phoneme,V.Cue().Text,float(V.Elapsed()),.001f*V.Cue().Limit);
        F.Jaw=std::max(0.f,.57f*F.Jaw+.43f*Phoneme.Jaw);
        F.Round=.31f*F.Round+.69f*Phoneme.Round;
    }
    return F;
}

// На выходе из автозака предыдущая эмоция уходит в том же темпе,
// что поза тела и поворот глаз. У капитана нет предыдущего плана.
inline constexpr double JoinSeconds=.34;
inline PosadkaFace::Cue Face(const Take& V,int Actor)
{
    auto F=RoadFace(V,Actor);
    if (Actor==2 || V.Clock>=JoinSeconds) return F;
    const auto Prior=PosadkaClash::Face(V.Start,Actor==1);
    const float W=Players::Ease(V.Clock,0.,JoinSeconds);
    using Cue=PosadkaFace::Cue;
    for (auto Field:{&Cue::Smile,&Cue::Tension,&Cue::Brow,&Cue::Squint,&Cue::Jaw,
                     &Cue::Round,&Cue::Glance,&Cue::Pitch,&Cue::Downturn})
        F.*Field=Prior.*Field+W*(F.*Field-Prior.*Field);
    return F;
}

namespace Players
{
inline void Legs(const Take& V,const Path& Route,float* B)
{
    const auto M=Route.At(V.Clock);
    const int I=Route.Actor;
    const double Shot=SinceShot(V);
    const float Fall=I==2 ? Ease(Shot,.08,.58):0.f;
    const float Drop=I==1 ? Pulse(Shot,.06,.31,.49,1.39):0.f;
    const float N=float(Route.Count(V.Clock));
    const float Weight=std::sin(N*3.14159265f);
    Vec Feet[2];
    const float Sway=.019f*Weight+.018f*Breath(V,I)*(1.f-Fall)*Ease(V.Clock,5.,7.);
    Vec Hip{Sway,.922f-.019f*Weight*Weight-.46f*Fall-.097f*Drop,.023f*Drop};
    for (int J:{0,1})
    {
        const float S=J ? -1.f:1.f;
        Feet[J]=PosadkaFirst::Local(M,Route.Foot(V.Clock,S));
        if (Fall>0.f) Feet[J]=Mix(Feet[J],{.126f*S,.09f,-.115f+S*.077f},Fall);
        const auto D=Feet[J]+Vec{Hip.X+.095f*S,Hip.Y,Hip.Z}*(-1);
        Hip.Y=std::min(Hip.Y,Feet[J].Y+std::sqrt(std::max(.1f,.858f*.858f-D.X*D.X-D.Z*D.Z)));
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
        const Vec Pole{(.14f+.125f*Fall)*S,0,1};
        const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
        const float D=std::clamp(std::sqrt(Delta.Size2()),.1f,.859f);
        const float Length=(D*D+.44f*.44f-.42f*.42f)/(2.f*D);
        const Vec Upper=Axis*Length+Bend*std::sqrt(std::max(0.f,.44f*.44f-Length*Length));
        const auto Lower=Axis*D+Upper*(-1);
        const auto Hinge=Cross(Upper,Lower).Unit();
        const auto A=Axes::Aim(Upper,Hinge).Put(B,K,Base,Start);
        const auto L=Axes::Aim(Lower,Hinge).Put(B,K+1,Knee,A.Point(Knee));
        const float Toe=Fall*(1.02f-.15f*S)+.24f*Weight*std::max(0.f,S*Weight);
        const float C=std::cos(Toe),Sin=std::sin(Toe);
        const Axes Boot{{1,0,0},{0,C,Sin},{0,-Sin,C}};
        Boot.Put(B,K+2,Ankle,L.Point(Ankle));
        std::memcpy(B+12*(K+3),B+12*(K+2),12*sizeof(float));
    }
}

inline void Arm(float* B,float S,Vec Wrist,Vec Direction,Vec Back,float Fold,float Elbow)
{
    const auto Body=Get(B,2);
    const auto A=Axes::Read(Body);
    const auto InChest=[&](Vec P){return Vec{P.Dot(A.X),P.Dot(A.Y),P.Dot(A.Z)};};
    const Vec Shoulder{S*.1803f,1.383f,-.005f};
    const auto D=Wrist+Body.Point(Shoulder)*(-1);
    const auto Goal=Shoulder+InChest(D.Unit()*std::clamp(std::sqrt(D.Size2()),.143f,.544f));
    Reach(B,S,Goal,InChest(Direction),InChest(Back),1.f,Elbow);
    if (Fold<=0.f) return;
    const int I=S>0 ? 7:11;
    const auto Palm=Get(B,I);
    const auto P=Axes::Read(Palm);
    const auto Curl=[&](float Angle)
    {
        const float C=std::cos(Angle),Sin=std::sin(Angle)*S;
        return Axes{P.X*C+P.Y*(-Sin),P.Y*C+P.X*Sin,P.Z};
    };
    const Vec Base{S*.1783f,.723f,-.0027f},Tip{S*.1673f,.6914f,-.0081f};
    const auto Finger=Curl(.09f+1.21f*Fold).Put(B,I+1,Base,Palm.Point(Base));
    Curl(.216f+2.494f*Fold).Put(B,S>0 ? 21:22,Tip,Finger.Point(Tip));
}

inline void Hands(const Take& V,const Path& Route,float* B)
{
    const int I=Route.Actor;
    const auto M=Route.At(V.Clock);
    const double Shot=SinceShot(V);
    const float RaiseHands=Ease(V.Clock,4.12,6.12);
    const float Wave=std::sin(float(Route.Count(V.Clock))*3.14159265f);
    const float H=Gesture(V,I),Breathe=Breath(V,I);
    const float Deal=V.Pick==1 ? Ease(V.ResultAge(),0.,2.):0.f;
    const float Fall=Ease(Shot,.13,.81),Jolt=Pulse(Shot,.015,.23,.31,.77);
    const float Rest=Ease(Shot,.68,1.43);
    for (float S:{1.f,-1.f})
    {
        Vec Direction{-.24f*S,-.95f,.22f},Back{.51f,S*.71f,S*.06f};
        Vec Target{S*.261f,.81f+.036f*Wave*Wave,.059f+.19f*S*Wave};
        float Curl=0.f,Elbow=-.74f;
        if (I==0 && S<0)
        {
            const auto G=Grip(V);
            const float U=Ease(V.Clock,3.82,4.75);
            const float TiltRad=Tilt(V)*Rad,Angle=(G.Yaw-M.Yaw)*Rad;
            const Vec Forward{-std::sin(Angle)*std::cos(TiltRad),std::sin(TiltRad),
                              std::cos(Angle)*std::cos(TiltRad)};
            const Vec Side{std::cos(Angle),0,std::sin(Angle)};
            Direction=Mix(Direction,Forward*.96377f+Side*(-.26673f),U);
            Back=Mix(Back,Side,U);
            const Vec Goal=PosadkaFirst::Local(M,{G.X,G.Y,G.Z})+Forward*(-.0492f)+Side*(-.04765f)+Cross(Forward,Side)*.007f;
            const auto Wrist=Mix(Target+Direction.Unit()*(-.0575f),Goal,U);
            Arm(B,S,Wrist,Direction,Back,U,Elbow);
            // Разворот предплечья вокруг локтевой кости освобождает край
            // рукава над рукоятью без смещения запястья или кисти.
            const auto Forearm=Get(B,10);
            const auto Axis=Axes::Read(Forearm);
            const float Moving=Pulse(V.Clock,4.82,5.09,5.84,6.23)+
                (V.Pick==1 ? Pulse(V.T,.41,.84,1.48,1.84):Pulse(Shot,.69,1.11,1.63,1.99));
            const float Turn=(1.09f-.262f*Moving)*U;
            const Vec Bind{-.1803f,1.093f,-.005f};
            const Vec Across=Axis.X*std::cos(Turn)+Axis.Z*std::sin(Turn);
            Axes::Aim(Axis.Y*(-1),Across).Put(B,10,Bind,Forearm.Point(Bind));
            continue;
        }
        if (I==0)
        {
            const float K=Pulse(V.Clock,3.47,4.03,4.45,5.2);
            const float U=Raise(V)*.62f+.21f*H+K;
            Target=Mix(Target,{.112f,1.24f,.37f},U);
            Direction=Mix(Direction,{-.64f,.16f,.82f},U);
            Back=Mix(Back,{.84f,-.32f,.42f},U);
            Curl=.38f*U;
        }
        else if (I==1)
        {
            const float Stop=S>0.f ? 0.f:.61f*RaiseHands*(1.f-Deal)*(1.f-Fall);
            const float U=std::min(1.f,H*.55f+Stop+Jolt+.18f*Fall);
            Target=Mix(Target,{S*.232f,1.25f+.115f*Jolt,.383f},U);
            Direction=Mix(Direction,{-.35f*S,.48f,.76f},U);
            Back=Mix(Back,{.91f,S*.36f,0},U);
        }
        else
        {
            const float U=Ease(V.Clock,S>0.f ? 4.48:4.08,S>0.f ? 6.17:5.76);
            const float W=U*(1.f-.92f*Deal)*(1.f-Fall);
            const Vec Raised{S*(.369f+.064f*H),1.434f+.055f*S+.022f*Breathe-.132f*H+.073f*Jolt,
                             .28f+.055f*H};
            Target=Mix(Target,Raised,W);
            const Vec Palm{S*.21f,1.f,-.08f};
            Direction=Mix(Direction,{S*.12f,.17f,1.f},U*(1.f-W)*4.f*W);
            Direction=Mix(Direction,Palm,W);
            Back=Mix(Back,{.13f,-.09f,-S},W);
            Target=Mix(Target,{S>0.f ? -.085f:-.185f,1.16f+.116f*S,.364f+.066f*S},Fall);
            Direction=Mix(Direction,{-.25f*S,-.63f,.72f},Fall);
            Back=Mix(Back,{1,0,0},Fall);
            Curl=.57f*Fall*(1.f-.66f*Rest);
            Elbow+=(S>0.f ? 1.68f:.71f)*Fall;
        }
        Arm(B,S,Target+Direction.Unit()*(-.0575f),Direction,Back,Curl,Elbow);
    }
}

// При потере опоры колени подгибаются первыми. Затем вес переносится
// на бок вдоль отбойника. Профиль асфальта учитывается и под плечом.
inline void Fall(const Take& V,float* B)
{
    const float U=Ease(SinceShot(V),.17,1.26);
    const float TiltBody=U*1.58f-.064f*Pulse(SinceShot(V),1.1,1.3,1.33,1.57);
    if (U<=0.f) return;
    const auto H=Get(B,0).Point({0,.94f,0});
    const float C=std::cos(TiltBody),S=std::sin(TiltBody);
    for (int K=0;K<25;++K)
    {
        auto* M=B+12*K;
        for (int I=0;I<4;++I)
        {
            const float X=M[I],Y=M[I+4];
            M[I]=X*C-Y*S;
            M[I+4]=X*S+Y*C;
        }
        M[3]+=H.X*(1.f-C)+H.Y*S-.113f*U;
        M[7]+=H.Y*(1.f-C)-H.X*S;
        M[11]-=.088f*U;
    }
}

inline void Ground(const PosadkaRig::Model& Rig,Mark M,float* B,bool Fallen)
{
    const float C=std::cos(M.Yaw*Rad),S=std::sin(M.Yaw*Rad);
    const float Front=float(Height(M.X+C*20.,M.Y+S*20.)-Height(M.X-C*20.,M.Y-S*20.))*.025f;
    const float Side=float(Height(M.X+S*20.,M.Y-C*20.)-Height(M.X-S*20.,M.Y+C*20.))*.025f;
    float Low=2.f;
    for (const auto& U:Rig.Parts[PosadkaRig::Body].Rest)
    {
        if (!Fallen && U.P.Y>.135f) continue;
        const auto P=PosadkaRig::Bone(B,U).Point(U.P);
        Low=std::min(Low,P.Y-P.X*Side-P.Z*Front);
    }
    for (int K=0;K<25;++K) B[K*12+7]-=Low;
}

// Первые кадры сохраняют поворот кузова, включая крен и тангаж. При
// переходе к шагу меняются повороты суставов, точки сгиба остаются на месте.
inline float Join(const Take& V,int Actor,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones,float Lids)
{
    if (Actor==2 || V.Clock>=JoinSeconds) return Lids;
    float Previous[27*12]{};
    const float Before=PosadkaClash::Pose(V.Start,Actor==1,Gait,Rig,Previous);
    const auto Body=PosadkaClash::Position(V.Start,PosadkaClash::Coach);
    const auto Old=PosadkaClash::Where(V.Start,Actor==1);
    const auto M=Where(V,Actor);
    const float W=Ease(V.Clock,0.,JoinSeconds);
    const auto Across=[&](Vec Q)
    {
        const auto P=Place(Old,Q);
        const auto R=PosadkaClash::On(Body,{P.X,P.Y,P.Z});
        return PosadkaFirst::Local(M,{float(R.X),float(R.Y),float(R.Z)});
    };
    const auto D=Across({});
    const Axes Frame{Across({1,0,0})+D*(-1),Across({0,1,0})+D*(-1),Across({0,0,1})+D*(-1)};
    constexpr int Parent[]={-1,0,1,2,3,2,5,6,7,2,9,10,11,0,13,14,15,0,17,18,19,8,12,7,11};
    constexpr Vec Bind[]={
        {0,.94f,0},{0,1.06f,0},{0,1.22f,0},{0,1.49f,-.005f},{0,1.57f,.007f},
        {.1803f,1.383f,-.005f},{.1803f,1.093f,-.005f},{.1803f,.838f,-.005f},{.1783f,.723f,-.0027f},
        {-.1803f,1.383f,-.005f},{-.1803f,1.093f,-.005f},{-.1803f,.838f,-.005f},{-.1783f,.723f,-.0027f},
        {.095f,.94f,0},{.095f,.50f,0},{.095f,.08f,0},{.095f,.035f,.12f},
        {-.095f,.94f,0},{-.095f,.50f,0},{-.095f,.08f,0},{-.095f,.035f,.12f},
        {.1673f,.6914f,-.0081f},{-.1673f,.6914f,-.0081f},{.1463f,.7826f,.0413f},{-.1463f,.7826f,.0413f}
    };
    float Temp[12];
    const auto ToRoad=Frame.Put(Temp,0,{},D);
    for (int I=0;I<25;++I)
    {
        const auto Now=Get(Bones,I),Was=Get(Previous,I);
        const Vec Origin=I ? Get(Bones,Parent[I]).Point(Bind[I]):
            Mix(ToRoad.Point(Was.Point(Bind[I])),Now.Point(Bind[I]),W);
        Axes::Read(Now).BlendFrom(Axes::Read(Was).InChest(ToRoad),W).Put(Bones,I,Bind[I],Origin);
    }
    BlendEyes(Rig,Previous,Bones,W);
    return Before+(Lids-Before)*W;
}
}

inline float Pose(const Take& V,int Actor,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Players;
    // Join ниже уже смешивает кости, глаза и моргание. Для них
    // нужна целевая поза без повторного затухания.
    const auto F=RoadFace(V,Actor);
    const double Shot=SinceShot(V);
    const bool Captain=Actor==2;
    const float Rest=Captain ? Ease(Shot,.68,1.43):0.f;
    const float Clock=float(std::fmod(V.Start.Clock+V.Clock-(Captain ? std::max(0.,Shot-1.5):0.),2512.));
    const float Jolt=Pulse(Shot,.01,.12,.14,.42);
    const auto Route=Path(V,Actor);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Actor==1,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.71f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.19f*F.Glance;
    P.Lean=(Actor==0 ? -.035f:.026f)*Players::Raise(V)+.106f*Jolt;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    Legs(V,Route,Bones);
    const float Lean=.061f+.028f*Gesture(V,Actor)+.036f*F.Jaw+
        (Captain ? -.31f*Jolt+.273f*Ease(Shot,.18,.66)-.19f*Rest:
         Actor==1 ? .25f*Jolt+.072f*Ease(Shot,.4,1.6):.055f*Raise(V)-.08f*Kick(V));
    PosadkaFirst::Bow(Bones,Lean);
    const bool Falling=Captain && Shot>.17;
    if (!Falling) Ground(Rig,Route.At(V.Clock),Bones,false);
    Hands(V,Route,Bones);
    if (Falling)
    {
        Fall(V,Bones);
        Ground(Rig,Route.At(V.Clock),Bones,true);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.36f*F.Glance;Layer.EyePitch=.36f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Join(V,Actor,Gait,Rig,Bones,std::max({Layer.Closed,Rest,Pulse(Shot,.018,.07,.132,.255)}));
}
}
