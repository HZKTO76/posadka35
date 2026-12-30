// №13. Оба хвата следуют одной оси микрофона. Камера и зал со стороны +X UE.
#pragma once
#include "PosadkaRow.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"

namespace PosadkaRow
{
using PosadkaFirst::Window;
using PosadkaFirst::Ramp;
using PosadkaRig::Vec;
inline constexpr PosadkaFirst::Mark Stage(bool Utug)
{
    return Utug ? PosadkaFirst::Mark{0,-51,0,43}:PosadkaFirst::Mark{0,51,0,-43};
}

inline bool Pass(const Take& S) {return S.Pick==1 && S.Hit && !S.Refusal;}
inline float Lift(float T) {return Ramp((T-7.48f)/.74f);}
inline float Offer(float T) {return Ramp((T-5.87f)/.79f);}

inline PosadkaFirst::KeyFrame Mic(const Take& S)
{
    const float T=float(S.T),Beat=std::sin(T*9.4f);
    const float Out=Offer(T),Back=Pass(S) ? Lift(T):Ramp((T-7.11f)/.82f);
    const float Finish=Ramp((T-10.74f)/1.21f);
    const auto Verse=[&](bool Utug)
    {
        return Vec{26.4f+.67f*Beat,Utug ? -45.f:45.f,(Utug ? 145.2f:147.3f)+.97f*Beat};
    };
    const Vec Centre{21,0,137};
    const bool Crowd=S.Pick==3 && S.Hit;
    const bool Down=S.Refusal || !S.Hit;
    const float Position=Down ? 0.f:1.f;
    const Vec Start=Verse(false)*(1-Out)+Centre*Out;
    const Vec Goal=Crowd ? Vec{38.5f,34.f,144.6f+1.8f*Beat}:
        Down ? Vec{26,35,S.Refusal ? 108.f:126.f}:Verse(Pass(S));
    const Vec End{26,Pass(S) ? -28.f:28.f,112};
    const Vec P=(Start*(1-Back)+Goal*Back)*(1-Finish)+End*Finish;
    const float Tilt=((1-Out)*(-.72f)+Back*(Crowd ? .64f:-.72f*Position))*(1-Finish);
    const Vec X{std::sin(Tilt),0,std::cos(Tilt)},Y{0,1,0};
    return {P,X,Y,PosadkaFirst::Cross(X,Y)};
}

inline PosadkaFace::Cue Face(const Take& S,bool Utug)
{
    const float T=float(S.T);
    PosadkaFace::Cue C{};
    const float Beat=Window(T,.1f,.56f,5.65f,5.84f);
    const float Drop=Window(T,5.8f,6.01f,6.41f,7.33f);
    const float Response=Window(T,7.1f,7.59f,10.81f,11.81f);
    C.Smile=Beat*(Utug ? .20f:.09f)+(S.Refusal || !S.Hit ? 0.f:.43f)*Response;
    C.Brow=.17f*Beat+.73f*Drop+(S.Refusal ? -.68f:S.Hit ? .27f:-.34f)*Response;
    C.Squint=.14f*Beat+(S.Refusal ? .24f:.09f)*Response;
    C.Tension=.18f*Beat+.52f*Drop+(S.Refusal || !S.Hit ? .49f:.1f)*Response;
    if (!Utug)
    {
        PosadkaFace::Say(C,S.Opening(),T-.40f,3.45f);
        PosadkaFace::Say(C,S.Bridge(),T-4.1f,1.7f);
    }
    if (Utug==S.Answers() && !(S.Pick==3 && S.Hit))
        PosadkaFace::Say(C,S.Reply(),T-7.4f,3.4f);
    return C;
}

namespace Performance
{
using namespace PosadkaReunion::Gesture;
inline float Contact(const Take& S,bool Utug)
{
    if (!Pass(S)) return Utug ? 0.f:1.f;
    return Utug ? Ramp((float(S.T)-7.10f)/.156f):1-Ramp((float(S.T)-7.31f)/.17f);
}

inline void Hold(const Take& S,bool Utug,float* Bones)
{
    const float T=float(S.T);
    const bool Accept=S.Pick==1 && !S.Refusal;
    const float Weight=Utug ? (Accept ? Ramp((T-6.12f)/.70f)*(Pass(S) ? 1.f:1-Ramp((T-7.12f)/.77f)):0.f)
                            : (Pass(S) ? 1-Ramp((T-7.5f)/.73f):1.f);
    if (Weight<=0) return;
    Take Hand=S;
    if (Utug) Hand.T=S.Hit ? std::max(7.10,S.T):7.10;
    else if (Pass(S)) Hand.T=std::min(7.48,S.T);
    const auto M=Mic(Hand);
    const float Side=Utug ? -1.f:1.f;
    const int I=Utug ? 9:5;
    const float TakeUp=Contact(S,Utug);
    const float Meet=Utug ? 1-Lift(float(Hand.T)):Offer(T)*(Pass(S) ? 1.f:1-Ramp((T-7.11f)/.82f));
    const float Reach=Side*(.07f+1.11f*Meet);
    const Vec Forward=M.Z*(-std::cos(Reach))+M.Y*(-std::sin(Reach));
    const Vec Across=Cross(Forward,M.X);
    const Vec In=Across*(-Side);
    const Vec Centre=M.At+M.X*(Utug ? 3.09f:-6.24f);
    const Vec At=Centre+Forward*(-8.93f)+In*(-3.84f)+Vec{-11,Side*20.f,Utug ? 5.f:-5.f}*(1-TakeUp);
    const auto Root=Stage(Utug);
    const auto AxisOf=[&](Vec V){return PosadkaFirst::Local({0,0,0,Root.Yaw},V*100.f);};
    const auto Chest=Get(Bones,2);
    const Vec Shoulder{Side*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec D=PosadkaFirst::Local(Root,At)+Chest.Point(Shoulder)*(-1);
    const Vec Axis=D.Unit(),Pole{Side*.82f,-1.2f,-.36f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float L=std::clamp(std::sqrt(D.Size2()),.0351f,.5449f);
    const float Along=(L*L+.29f*.29f-.255f*.255f)/(2*L);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*L+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Set=[&](int J,Vec Bind,const PosadkaRig::Transform& Parent,Axes Target)
    {
        return Target.BlendFrom(Axes::Read(Get(Bones,J)),Weight).Put(Bones,J,Bind,Parent.Point(Bind));
    };
    const auto Palm=[&](float A)
    {
        const float C=std::cos(A),K=std::sin(A)*Side;
        return Axes{AxisOf(Across*C+Forward*K),AxisOf(Across*K+Forward*(-C)),AxisOf(M.X)};
    };
    const auto HandAxes=Palm(0);
    const auto A=Set(I,Shoulder,Chest,Axes::Aim(Upper,Hinge));
    const auto B=Set(I+1,Elbow,A,Axes::Aim(Lower,Hinge+HandAxes.X*.84f));
    const auto Base=Set(I+2,Wrist,B,HandAxes);
    const auto K=Set(I+3,{Side*.1783f,.723f,-.0027f},Base,Palm(.42f+.50f*TakeUp));
    Set(Utug ? 22:21,{Side*.1673f,.6914f,-.0081f},K,Palm(.89f+1.17f*TakeUp));
    const float C=std::cos(.70f*TakeUp),Q=std::sin(.70f*TakeUp)*Side;
    Set(Utug ? 24:23,{Side*.1463f,.7826f,.0413f},Base,
        {HandAxes.X*C+HandAxes.Z*Q,HandAxes.Y,HandAxes.Z*C+HandAxes.X*(-Q)});
}
}

inline float Pose(const Take& S,bool Utug,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Avatar,float* Bones)
{
    if (!Bones) return 0;
    const float T=float(S.T),Side=Utug ? -1.f:1.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(T,Utug,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    const float Listen=Window(T,5.81f,6.29f,7.34f,8.4f);
    const float Refuse=S.Refusal ? Window(T,6.07f,6.56f,9.1f,11.05f):0.f;
    const float Reader=Window(T,.04f,.44f,5.82f,6.05f)+Window(T,7.31f,8.13f,10.72f,11.67f);
    const float Beat=Reader*std::sin((T-(Utug ? .09f:0.f))*9.4f);
    const float Check=Window(T,5.78f,5.99f,6.14f,6.49f);
    const float Crowd=Utug && T>7.10f ? Ramp((T-7.1f)/.88f):0.f;
    const float Turn=.30f-.90f*Crowd;
    P.Focus=1;
    P.Shoulders=Side*(.18f-.32f*Listen+.031f*Beat);
    P.Turn=Side*(.65f-.19f*Listen)-P.Shoulders;
    if (Utug) P.Turn=Turn-P.Shoulders-.26f*Refuse+.15f*Refuse*std::sin(11.f*T);
    else P.Turn-=1.02f*Listen;
    P.Pitch=-.093f-.085f*Beat-.33f*Check-.11f*Refuse;
    Layer.EyeYaw=Side*(.086f-.235f*Listen);
    Layer.EyePitch=-.034f-.19f*Check;
    Layer.Gaze(Avatar,Bones,2);
    Gait.Sample(T,0,0,0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,.03f*Reader+.058f*Listen);
    const float Accent=Window(T,.21f,.86f,5.73f,6.41f)+Window(T,7.17f,7.89f,10.85f,11.85f);
    if (Accent>0)
        PosadkaReunion::Gesture::Reach(Bones,-Side,{-Side*(.26f+.12f*Refuse),1.20f+.079f*Beat+.17f*Refuse,.305f},
            {-Side*.21f,.27f+.42f*Refuse,.81f},{0,Side,0},Accent,-.44f);
    Performance::Hold(S,Utug,Bones);
    return Layer.Closed;
}

inline void Grip(const Take& S,bool Utug,const float* Bones,const PosadkaRig::Vertex& V,Vec& P,
                 Vec* N=nullptr,Vec* Tangent=nullptr)
{
    const float W=Performance::Contact(S,Utug);
    if (W<=0 || V.P.Y>.827f || V.P.Y<.59f || (Utug ? V.P.X>-.09f:V.P.X<.09f)) return;
    const auto Hand=PosadkaFirst::Get(Bones,Utug ? 11:7);
    const Vec Root=Hand.Point({Utug ? -.1803f:.1803f,.838f,-.005f}).UE(100);
    const Vec Up=Hand.Rotate({0,0,1}).UE();
    const Vec Delta=P+Root*(-1);
    const auto In=Hand.Rotate({Utug ? 1.f:-1.f,0,0}).UE();
    const auto Along=Hand.Rotate({0,-1,0}).UE();
    const float Across=Delta.Dot(Up);
    const float Thumb=Ramp((V.P.Z-.036f)/.024f);
    const float Tip=Ramp((.71f-V.P.Y)/.061f);
    const float Close=Ramp((.827f-V.P.Y)/.066f)*W;
    const float Out=1.32f*Tip+.65f*Thumb-.46f*(1-Tip)*(1-Thumb);
    const float Reach=1.55f*Tip-1.37f*Thumb;
    const float X=Delta.Dot(In)-3.84f+Out,Y=Delta.Dot(Along)-8.93f+Reach;
    const float Stretch=std::max(0.f,1.905f/std::sqrt(std::max(.01f,X*X+Y*Y))-1);
    P=P+Up*(-.46f*Close*Across)+In*((Out+Stretch*X)*Close)+Along*((Reach+Stretch*Y)*Close);
    // Во время размыкания верхнего и нижнего хвата ось относительно
    // запястья движется. Проверяем боковину, пока пальцы её огибают.
    if (W<1.f)
    {
        const auto F=Mic(S);
        const auto R=Stage(Utug);
        const auto Rod=PosadkaFirst::Local({0,0,0,R.Yaw},F.X).UE(100);
        const auto D=P+PosadkaFirst::Local(R,F.At).UE(-100);
        const float Height=D.Dot(Rod);
        const auto Radial=D+Rod*(-Height);
        const float Radius=std::sqrt(Radial.Size2());
        if (Height>=-8.3f && Height<=8.5f && Radius<1.91f)
            P=P+(Radius>.001f ? Radial*(1.f/Radius):In)*(1.91f-Radius);
    }
    const auto Fix=[&](Vec* Vectors,float Scale)
    {
        if (Vectors) *Vectors=(*Vectors+Up*(Scale*Vectors->Dot(Up))).Unit();
    };
    Fix(N,.46f*Close/(1-.46f*Close));
    Fix(Tangent,-.46f*Close);
}
}
