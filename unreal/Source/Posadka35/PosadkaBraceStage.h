// №56. «Держи дверь». Два прохода глазами людей с лестницы.
// Площадка и камеры в см UE, движение героев в метрах P35H.
#pragma once
#include "PosadkaBraceRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaBrace
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend){return {Friend ? 0.f:-26.f,Friend ? 91.f:-76.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}
inline bool Crossing(const Take& V){return V.Now==Phase::First || V.Now==Phase::Second;}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const float T=float(V.T);
    const double U=Ramp(LocalTime(V),0.f,2.f);
    const double H=V.Height();
    const auto Close=[&](bool Friend)
    {
        // Лица видны из-под планки даже при провисании на 15 см.
        if (Friend) return Shot{{111.-6.*U,23.,122.+4.*U},{9.,91.,161.},51.,342};
        return Shot{{99.-7.*U,-18.,129.+4.*U},{-19.,-76.,161.},49.,341};
    };
    const auto Detail=[&]()
    {
        return Shot{{-15.,28.,H-23.},{27.,72.,H-6.},50.,343};
    };
    const auto Wide=[](double Z)
    {
        return Shot{{131.,7.,Z},{-12.,8.,140.},83.,350};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (V.T<2.) return {{132.-8.*U,20.-14.*U,158.+8.*U},{-9.,8.,147.},87.,340};
        return Close(V.T>=4.);
    case Phase::Ready:return {{-116.,10.,152.},{29.,61.,179.},91.,348};
    case Phase::Fall:
        if (T<1.8f) return {{-116.,10.,152.},{29.,61.,179.+.19*(H-228.)},91.,348};
        if (V.Lost()) return {{-89.,16.,99.},{31.,83.,H-11.},71.,349};
        return Detail();
    case Phase::Result:
        if (V.Lost())
        {
            // Профиль говорящего Утюга, перевод на нижнюю ручку перед подъёмом.
            const double Duck=Ramp(T,1.81f,3.86f),Palm=Ramp(T,2.97f,3.89f);
            return {{17.,-2.,143.-86.*Duck},{4.+9.*Duck+13.*Palm,91.-18.*Palm,
                162.-82.*Duck-37.*Palm},57.,351};
        }
        if (V.Assisted() && T<2.f)
            return {{126.,-4.-11.*U,131.+6.*U},{51.,-57.,H-11.},48.,344};
        return Close(V.Speaker()==Voice::Utug);
    case Phase::Lift:return {{13.,-7.,41.+.55*H},{19.,87.,H-1.},69.,345};
    case Phase::First:case Phase::Second:
    {
        // Оглядка через плечо. Старик ищет глазами опору, кассир
        // следует за жестом Царёва. Каблук задерживает её только в 1-м проходе.
        const bool Elder=V.Senior();
        const bool Snag=!Elder && V.Now==Phase::First;
        const double Halt=Snag ? PosadkaFace::Beat(T,1.84f,2.43f,2.77f,3.87f):0.;
        const double Jolt=Snag ? PosadkaFace::Beat(T,2.02f,2.21f,2.29f,2.65f):0.;
        const double K=Ramp(T,0.f,4.f)-.135*Halt,Pass=PosadkaFace::Beat(T,.23f,1.31f,1.99f,3.18f);
        const double Step=K*(Elder ? 6.:4.)*3.14159265359;
        const double X=114.-224.*K,Y=Elder ? 24.:-18.;
        const double Z=(Elder ? 148.:154.)-(Elder ? 28.:21.)*Pass+1.55*std::sin(Step*2.)-6.*Jolt;
        return {{X,Y+1.86*std::sin(Step)-3.*Jolt,Z},
            {Elder ? 9.:-19.,Elder ? 91.:-76.,161.+2.5*Pass+3.*Jolt},
            86.,Elder ? 347:346};
    }
    case Phase::Exit:return Close(V.T>=2.);
    default:return Wide(119.);
    }
}

inline float Pressure(const Take& V)
{
    using PosadkaFace::Ramp;
    const float T=float(V.T);
    if (V.Now==Phase::Fall)
    {
        if (V.Lost()) return 0.f;
        if (V.Assisted()) return Ramp(T,2.34f,3.34f);
        return Ramp(T,1.69f,2.4f);
    }
    if (V.Now==Phase::Result && V.Lost()) return Ramp(T,1.81f,3.86f);
    return V.Now>=Phase::Result ? 1.f:0.f;
}

inline float Crouch(const Take& V)
{
    if (!V.Lost()) return 0.f;
    if (V.Now==Phase::Result) return PosadkaFace::Ramp(float(V.T),1.81f,3.86f);
    return V.Now==Phase::Lift ? 1.f-PosadkaFace::Ramp(float(V.Height()),46.f,140.f):0.f;
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=LocalTime(V),D=float(V.T);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float W=Beat(T,.02f,.41f,1.33f,1.97f);
    const float Look=V.Now==Phase::Fall ? Beat(D,0.f,.38f,1.91f,2.88f):0.f;
    const float Shock=V.Now==Phase::Fall ? Beat(D,.05f,.19f,.35f,.81f)+
        Beat(D,2.22f,2.41f,2.58f,3.31f):0.f;
    const float Pass=Crossing(V) ? Beat(D,.21f,1.53f,2.61f,3.87f):0.f;
    const float Meet=V.Now==Phase::Entry ? Beat(D,1.73f,2.83f,4.51f,5.81f):
        V.Now==Phase::Exit ? Beat(D,.01f,.85f,2.98f,3.91f):0.f;
    const float Effort=Friend && !V.Ready() ? Pressure(V):0.f;
    const float Low=Crouch(V);
    const float S=Friend ? -1.f:1.f;
    PosadkaFace::Cue F;
    F.Glance=S*std::lerp((.16f+.68f*Pass)*(1.f-Look),.97f,Meet);
    F.Pitch=-.03f+.59f*Look-.17f*Pass-.054f*Shock-.46f*Low;
    F.Brow=(Talk ? .16f:-.08f)*W-.42f*Shock-.39f*Effort+.26f*Look;
    F.Squint=.52f*Shock+.17f*Effort;
    F.Tension=.17f*W+.36f*Shock+.4f*Effort;
    if (Friend && (V.Now==Phase::Entry || (V.Now==Phase::Result && V.Lost())))
    {
        // Сначала услышал механизм, ищет глазами верхнюю направляющую.
        // На словах Антона поджимает губы и переводит взгляд вниз, на ручки.
        const bool Motor=V.Now==Phase::Entry;
        const float Flinch=Motor ? Beat(D,.08f,.5f,.83f,1.82f):Beat(D,.07f,.34f,.69f,1.49f);
        const float Resolve=Motor ? Beat(D,3.65f,4.25f,5.65f,6.f):Beat(D,.28f,1.05f,2.49f,3.97f);
        F.Tension=std::min(1.f,F.Tension+.52f*Flinch+.71f*Resolve);
        F.Pitch+=Motor ? .42f*Flinch+.23f*Resolve:-.31f*Resolve;
        F.Brow+=.34f*Flinch-.42f*Resolve;
        F.Squint+=.15f*Resolve;
    }
    if (Talk)
    {
        F.Pitch-=.064f*Beat(T,.24f,.6f,.71f,.96f);
        PosadkaFace::Say(F,V.Line(),T-.04f,1.86f);
    }
    return F;
}

// Две независимые опоры под рукоятками. Подушечка на каждой руке
// P35H касается цилиндра X=28, Y=91±20, Z=H−1, радиус 1,45 см.
// Длина плеча и предплечья постоянна, центр кисти ниже кромки на 7,803 см.
inline void Brace(float* B,float S,float Raised,float Height)
{
    using namespace PosadkaReunion::Gesture;
    const int I=S>0 ? 5:9;
    const Vec Wrist{S*.1803f,.838f,-.005f},Elbow{S*.1803f,1.093f,-.005f},Shoulder{S*.1803f,1.383f,-.005f};
    const Vec Hold{S*.2f,(Height-7.8032f)*.01f,.13f};
    const float Arc=4.f*Raised*(1.f-Raised);
    const Vec Rest{S*.267f,1.f,.079f};
    const Vec Base=Get(B,2).Point(Shoulder);
    // У опущенной шторы сначала выводим пальцы под рукоятку,
    // далее подводим ладонь снизу без пересечения рейки.
    const bool Low=Height<75.f;
    const Vec Goal=Rest*(1-Raised)+Hold*Raised+
        Vec{S*Arc*.077f,Low ? -Arc*Raised*(.157f+.144f*PosadkaFace::Ramp(Raised,.74f,.96f)):0.f,Arc*(Low ? -.12f:.089f)};
    const Vec To=Goal+Base*(-1),Axis=To.Unit(),Pole{S*.93f,-.51f,-.27f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Resting=Axes::Aim({-.13f*S,-.94f,.39f},{1,0,0});
    const auto BendFinger=[&](float A)
    {
        return Axes::Aim({0,std::sin(A),std::cos(A)},{0,-S,0}).BlendFrom(Resting,Raised);
    };
    const auto Palm=BendFinger(0);
    const auto Arm=Axes::Aim(Upper,Hinge).Put(B,I,Shoulder,Base);
    const auto Fore=Axes::Aim(Lower,Hinge*.4f+Palm.X*.6f).Put(B,I+1,Elbow,Arm.Point(Elbow));
    const auto Hand=Palm.Put(B,I+2,Wrist,Fore.Point(Wrist));
    const Vec Knuckle{S*.1783f,.723f,-.0027f},End{S*.1673f,.6914f,-.0081f},Thumb{S*.1463f,.7826f,.0413f};
    const auto Mid=BendFinger(.1f).Put(B,I+3,Knuckle,Hand.Point(Knuckle));
    BendFinger(.4f).Put(B,S>0 ? 21:22,End,Mid.Point(End));
    Palm.Put(B,S>0 ? 23:24,Thumb,Hand.Point(Thumb));
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float Duck=Friend ? Crouch(V):0.f;
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance;P.Shoulders=F.Glance*(Friend ? .15f:.34f);
    P.Pitch=F.Pitch+.49f*Duck;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    if (Duck>0.f)
    {
        // При полном срыве подхватываем створку из приседа, затем разгибаем
        // ноги без отрыва подошв. Сгиб в тазу вместо растяжения рук.
        for (int I=0;I<25;++I)
        {
            Bones[I*12+7]-=.51f*Duck;
            Bones[I*12+11]-=.341f*Duck;
        }
        const PosadkaSteps::Stride::Motion Base{Clock,0,0,0,0,1};
        Base.Leg(Bones,1.f,true);
        Base.Leg(Bones,-1.f,true);
    }
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.014f+.84f*Duck);
    const float T=float(V.T);
    if (Friend)
    {
        const float H=V.Lost() && V.Now==Phase::Fall ? 185.f:std::min(float(V.Height()),185.f);
        const float K=Pressure(V);
        for (float S:{1.f,-1.f}) Brace(Bones,S,K,H);
    }
    else
    {
        const bool Talk=V.Speaker()==Voice::Tsarev;
        const float Cue=Crossing(V) ? PosadkaFace::Beat(T,.03f,.74f,2.41f,3.43f):0.f;
        const float Sweep=Crossing(V) ? PosadkaFace::Ramp(T,.67f,2.51f):0.f;
        const float Accent=Talk ? PosadkaFace::Beat(LocalTime(V),.04f,.45f,.83f,1.67f):0.f;
        using PosadkaReunion::Gesture::Reach;
        if (Cue>0.f) Reach(Bones,-1.f,{-.29f-.103f*Sweep,1.27f-.085f*Sweep,.32f-.46f*Sweep},
            {-.63f,.08f,.49f-1.24f*Sweep},{.08f,.94f,.14f},Cue,-.21f);
        if (Accent>0.f) Reach(Bones,1.f,{.2f,1.29f,.321f},{-.47f,.45f,.84f},
            {1.f,-.42f,.13f},Accent,-.15f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.41f*F.Glance,-.25f,.25f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
