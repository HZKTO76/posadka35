// №51 «Доля за работу». Оба героя сохраняют свою сторону пульта.
// Камеры и реквизит в сантиметрах UE, позы P35G в метрах.
#pragma once
#include "PosadkaStudioProps.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaBenchHand.h"
#include "PosadkaExpression.h"

namespace PosadkaStudio
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}

inline Shot Camera(const Take& V)
{
    const auto Ease=[](double X){X=std::clamp(X,0.,1.);return X*X*(3.-2.*X);};
    const double U=Ease(.5*LocalTime(V));
    const double S=V.Friend ? 1.:-1.;
    const int I=V.Part();
    const auto Close=[](bool Friend,double K,bool Across)
    {
        const double Side=Friend ? 1.:-1.;
        if (Across) return Shot{{70.-7.*K,-61.*Side,163.},{8.,39.*Side,161.},42.,Friend ? 299:298};
        return Shot{{119.-14.*K,-12.*Side,158.+6.*K},{10.,41.*Side,154.},44.,Friend ? 289:290};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I)
            return {{240.-40.*U,-34.+23.*U,144.+7.*U},{0.,0.,155.},57.,288};
        if (I==2) return {{188.-16.*U,25.,146.},{7.,0.,151.},63.,301};
        return Close(false,U,I==1);
    case Phase::Desk:
        if (V.Passing() && Handoff::Time(V)>=Take::ReachDelay)
        {
            // Отдельный парный план. В кадр входят амбушюры у пульта,
            // обе кисти и лица героев, в середине движения камера приближается.
            const double D=Handoff::Time(V);
            const double Push=Ease((D-.29)/.97)*Ease((2.31-D)/.97);
            const double From=Handoff::Source(V) ? 1.:-1.;
            const double Side=From*(18.-32.*Ease(D/Take::TransferLength));
            return {{202.-44.*Push,Side,151.+6.*Push},{14.,0.,132.+5.*Push},69.,301};
        }
        // Вид со стороны работающих. При Tab левый и правый каналы
        // остаются на местах, под локтями видны обе рукоятки.
        return {{31.,0.,183.},{58.,0.,103.},54.,291};
    case Phase::Listen:
        if (!I) return {{36.+3.*U,9.*S,156.-4.*U},{54.,18.*S,104.},60.,292};
        return Close(V.Friend,U,false);
    case Phase::Cue:
        return {{38.,0.,175.},{58.,0.,104.},55.,293};
    case Phase::Miss:
        return {{169.+13.*U,-32.,155.+9.*U},{10.,0.,144.},63.,294};
    case Phase::Mix:
        if (!I) return {{36.+3.*U,0.,175.},{54.,0.,105.},55.,295};
        if (I==1) return {{188.-16.*U,25.,146.},{7.,0.,151.},63.,301};
        if (I==2) return {{60.+4.*U,0.,145.-4.*U},{77.,0.,101.6},56.,296};
        return Close(true,U,false);
    case Phase::Choose:
        return {{39.,54.,165.},{56.,54.,100.},50.,297};
    case Phase::Answer:
        if (I<2) return Close(I==1,U,true);
        if (I==2) return {{37.+6.*U,54.,161.},{56.,54.,100.},52.,300};
        return Close(false,U,false);
    case Phase::Review:
        if (V.T<3.)
        {
            const double K=Ease(V.T/3.);
            return {{180.+16.*K,-41.+38.*K,150.},{8.,0.,151.},60.,302};
        }
        // Оставляем «ЭФИР» между героями и после конца реплики.
        {
            const double K=Ease(V.T-3.);
            return {{209.+16.*K,0.,156.+6.*K},{-16.,0.,177.},56.,303};
        }
    default:return {{240.,-34.,144.},{0.,0.,155.},57.,288};
    }
}

namespace Mixer
{
using namespace PosadkaReunion::Gesture;
struct Attention
{
    float Turn,Pitch;
    Vec Target; // сантиметры UE
};

inline Attention Focus(const Take& V,bool Friend)
{
    using PosadkaFace::Ramp;
    using PosadkaFace::Beat;
    const float S=Friend ? -1.f:1.f,D=float(V.T);
    const auto PropTop=[&](Prop Item,float H)
    {
        const auto Q=Place(V,Item);
        return Vec{float(Q.X),float(Q.Y),float(Q.Z)+H};
    };
    const auto Pad=[&](bool Channel){return PropTop(Channel ? Right:Left,2.8f);};
    const float Reach=float(V.Fader(!Friend));
    // При наклоне к дальнему концу дорожки лицо смещается вперёд.
    const Attention Partner{S*1.035f,0.f,
        {(Friend ? 5.5f:6.5f)+5.8f*Reach,Where(!Friend).Y*.76f,Friend ? 165.3f:164.4f}};
    const Attention Booth{S*.24f,-.16f,{155,0,140}};
    const Attention Sheet{Friend ? .05f:.77f,Friend ? -.74f:-.38f,PropTop(Card,.16f)};
    Attention A{S*.49f,-.71f,Pad(Friend)};
    const auto Look=[&](const Attention& To,float W)
    {
        A.Turn+=(To.Turn-A.Turn)*W;
        A.Pitch+=(To.Pitch-A.Pitch)*W;
        // Сначала переводим глаза, затем доворачиваем шею и плечи.
        A.Target=A.Target+(To.Target+A.Target*(-1))*(W+.41f*W*(1.f-W));
    };
    switch (V.Now)
    {
    case Phase::Entry:
        Look(Partner,Beat(D,Friend ? .06f:.38f,Friend ? .69f:1.f,7.2f,7.94f));
        Look(Booth,Beat(D,3.69f,4.44f,5.89f,6.55f));
        break;
    case Phase::Listen:
        if (Friend!=V.Friend) Look({S*.64f,-.56f,Pad(V.Friend)},Beat(D,.05f,.59f,2.21f,2.69f));
        Look(Partner,Beat(D,Friend==V.Friend ? 1.65f:2.04f,Friend==V.Friend ? 2.29f:2.71f,3.23f,3.95f));
        break;
    case Phase::Miss:
        Look(Booth,Beat(D,Friend ? .09f:.18f,Friend ? .56f:.69f,1.37f,1.96f));
        break;
    case Phase::Mix:
        if (V.Mixed) Look(Sheet,1.f-Ramp(D,.03f,.64f));
        Look(Partner,Ramp(D,Friend ? 1.32f:1.44f,Friend ? 2.03f:2.17f));
        Look({S*.37f,-.45f,{77,0,101.6f}},Beat(D,3.99f,4.71f,6.09f,6.86f));
        Look(Sheet,Ramp(D,7.22f,7.98f));
        break;
    case Phase::Choose:
        A=Sheet;
        break;
    case Phase::Answer:
        A=Sheet;
        Look(Partner,Ramp(D,Friend ? .23f:.02f,Friend ? .88f:.65f));
        Look(Booth,Ramp(D,3.8f,4.54f));
        Look(Partner,Beat(D,6.14f,6.83f,7.31f,7.98f));
        break;
    case Phase::Review:
        A=Booth;
        Look(Partner,Ramp(D,1.75f,2.43f));
        Look(Sheet,Ramp(D,3.28f,3.98f));
        break;
    default:break;
    }
    if (V.Passing())
    {
        const auto Center=Handoff::Center(V);
        const float Lift=float((Center.Z-106.3)/28.7);
        const float Clock=float(Handoff::Time(V));
        Look({S*(.69f+.23f*Lift),-.69f+.19f*Lift,
              {float(Center.X),float(Center.Y)-S*9.f,float(Center.Z)}},Beat(Clock,.13f,.64f,1.95f,2.56f));
    }
    // Tab возвращает от карточки к пульту. Ввод следующей команды
    // может сменить фазу раньше, чем герой успеет опустить голову.
    if (V.FromCard>=0.) Look(Sheet,1.f-Ramp(float(V.Clock-V.FromCard),.02f,.64f));
    return A;
}

inline void Watch(Vec Target,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    // Две оптические оси сходятся на одной точке. В P35G глаза
    // остаются в локальной системе головы даже при наклоне корпуса.
    const auto Point=PosadkaFirst::Local(Where(Friend),Target);
    const auto Head=Get(Bones,4);
    const auto A=Axes::Read(Head);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Point+Head.Point(C)*(-1);
        const float X=D.Dot(A.X),Y=D.Dot(A.Y),Z=D.Dot(A.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.38f,.38f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.36f,.27f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        const Axes Aim{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}};
        Aim.Put(Bones,25+I,C,C);
    }
}

inline PosadkaFace::Cue Expression(const Take& V,bool Friend,const Attention& Aim)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    PosadkaFace::Cue F;
    const float T=LocalTime(V),D=float(V.T);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Solo=V.Pick==2;
    const float W=Beat(T,.03f,.36f,1.37f,1.96f);
    const float Nod=Beat(T,.42f,.65f,.74f,1.15f);
    F.Glance=Aim.Turn;
    F.Pitch=Aim.Pitch;
    switch (V.Now)
    {
    case Phase::Entry:
        F.Brow=(V.Deal==2 ? (Friend ? -.62f:.43f):V.Part()==2 ? .47f:-.19f)*W;
        F.Tension=(V.Deal==2 ? .72f:.27f)*W;
        F.Smile=(V.Deal==3 && Friend && !V.Part() ? .32f:0.f)*W;
        F.Squint=(V.Deal==2 && Friend ? .25f:.1f)*W;
        break;
    case Phase::Listen:
    {
        const float Meet=Beat(D,Friend==V.Friend ? 1.65f:2.14f,Friend==V.Friend ? 2.29f:2.71f,3.23f,3.93f);
        F.Brow=(V.Part() ? .49f:-.31f)*W;
        F.Smile=(V.Coin && V.Friend ? .54f:.16f)*Meet;
        F.Squint=.18f*W;
        break;
    }
    case Phase::Cue:
        F.Tension=.24f*W;F.Brow=-.22f*W;F.Squint=.1f*W;
        break;
    case Phase::Miss:
        F.Tension=.58f*W;F.Squint=.29f*Nod;F.Brow=.43f*W;
        break;
    case Phase::Mix:
    {
        const float Together=Beat(D,1.32f,2.13f,3.69f,4.29f);
        const float Phone=Beat(D,4.14f,4.71f,6.09f,6.86f);
        F.Smile=(Friend ? .46f:.27f)*Together;
        F.Tension=.75f*Beat(D,5.94f,6.51f,7.46f,8.f);
        F.Brow=Phone*.51f+(Friend ? -.63f:.36f)*F.Tension;
        F.Squint=.24f*F.Tension;
        break;
    }
    case Phase::Choose:
        F.Tension=.28f*Ramp(D,0.f,.45f);
        break;
    case Phase::Answer:
        F.Tension=(Solo ? .84f:V.Pick==3 && !V.Part() ? .56f:.26f)*W;
        F.Brow=(Solo ? (Friend ? -.74f:-.37f):V.Part()==2 ? .66f:.20f)*W;
        F.Squint=(Solo ? .3f:.09f)*W;
        // В паузе перед ответом Утюг ещё сдерживается. Иначе на каждом
        // стыке реплик челюсть и брови на долю секунды теряли напряжение.
        if (Solo && Friend)
        {
            const float Hold=Beat(D,.47f,1.51f,3.67f,4.33f);
            F.Tension=std::max(F.Tension,.95f*Hold);
            F.Brow=std::min(F.Brow,-.71f*Hold);
            F.Squint=std::max(F.Squint,.27f*Hold);
        }
        F.Smile=(!Solo && V.Part()==1 ? (Friend ? .43f:.27f):0.f)*W;
        break;
    case Phase::Review:
        F.Brow=(Solo ? -.48f:.29f)*W;
        F.Tension=(Solo ? .62f:.28f)*W;
        break;
    default:break;
    }
    if (Talk)
    {
        F.Pitch-=.081f*Nod;
        PosadkaFace::Say(F,V.Line(),T-.05f,1.82f);
    }
    return F;
}

inline float Press(const Take& V,bool Friend)
{
    if (V.Now==Phase::Mix) return PosadkaFace::Beat(float(V.T),.01f,.39f,4.67f,5.18f);
    if (V.Now==Phase::Listen && Friend==V.Friend)
        return PosadkaFace::Beat(float(V.T),.01f,.39f,3.47f,3.97f);
    return 0.f;
}

// К чашке идём снаружи по дуге от фактического запястья. Шарнир
// остаётся привязан к грудной клетке при развороте к собеседнику.
inline void Carry(const Take& V,bool Friend,float* B,float Grip)
{
    if (Grip<=0.f) return;
    const float S=Friend ? 1.f:-1.f;
    const int I=Friend ? 5:9;
    const Vec Shoulder{S*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec Base=Get(B,2).Point(Shoulder);
    const auto Start=Get(B,I+2);
    const auto C=Handoff::Center(V);
    // Площадка на внешней крышке имеет радиус 27,4 мм. Отступ запястья
    // подобран по подушечке у основания большого пальца на обеих P35H.
    const Vec Contact=PosadkaFirst::Local(Where(Friend),{float(C.X),float(C.Y)+S*10.f,float(C.Z)});
    // В верхней точке разворачиваем ладонь вокруг центра чашки,
    // чтобы запястье не заламывалось, а манжета обходила шарнир.
    const float Lift=0.44f*float((C.Z-106.3)/28.7);
    const float Sn=std::sin(Lift),Cs=std::cos(Lift);
    const auto Tilt=[&](Vec Q){return Vec{Q.X,Q.Y*Cs+Q.Z*Sn,Q.Z*Cs-Q.Y*Sn};};
    const Vec Hold=Contact+Tilt({S*(Friend ? -0.028877f:-0.028973f),0.07580f,-0.05650f});
    const float Arc=4.f*Grip*(1.f-Grip);
    const Vec Goal=Start.Point(Wrist)*(1.f-Grip)+Hold*Grip+Vec{-S*.048f,.095f,0}*Arc;
    const auto Grasp=Axes::Aim(Tilt({0.069943f*S,-0.089658f,0.993514f}),Tilt({-0.966540f,0.240312f*S,0.089731f*S}));
    const auto Palm=Grasp.BlendFrom(Axes::Read(Start),Grip);
    const Vec To=Goal+Base*(-1),Axis=To.Unit(),Pole{S*(.62f-1.42f*Grip),-1.f,-.59f+.64f*Grip};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Arm=Axes::Aim(Upper,Hinge).Put(B,I,Shoulder,Base);
    const float Roll=.48f+.21f*Grip;
    const auto Fore=Axes::Aim(Lower,Hinge*Roll+Palm.X*(1.f-Roll)).Put(B,I+1,Elbow,Arm.Point(Elbow));
    const auto Hand=Palm.Put(B,I+2,Wrist,Fore.Point(Wrist));
    const Vec Root{S*.1783f,.723f,-.0027f},End{S*.1673f,.6914f,-.0081f},Thumb{S*.1463f,.7826f,.0413f};
    const auto Curl=[&](float A)
    {
        const float Cos=std::cos(A),Sin=S*std::sin(A);
        return Axes{Palm.X*Cos+Palm.Y*(-Sin),Palm.Y*Cos+Palm.X*Sin,Palm.Z};
    };
    const auto Mid=Curl(.119429f+0.110571f*Grip).Put(B,I+3,Root,Hand.Point(Root));
    Curl(.244979f+0.595021f*Grip).Put(B,Friend ? 21:22,End,Mid.Point(End));
    const float K=S*std::sin(0.680f*Grip),L=std::cos(0.680f*Grip);
    Axes{Palm.X*L+Palm.Z*(-K),Palm.Y,Palm.Z*L+Palm.X*K}.Put(B,Friend ? 23:24,Thumb,Hand.Point(Thumb));
}

inline void Hand(const Take& V,bool Friend,float* B,float Pressed)
{
    const Vec Target{Friend ? .32f:-.32f,1.038f,.47f+.14f*float(V.Fader(Friend))};
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V);
    // Утюг сначала замирает после решения Царёва, затем отводит
    // руку от пульта. Движение заканчивается до возврата к выбору.
    const bool Hurt=V.Pick==2 && Friend;
    const float Speak=Talk && V.Now!=Phase::Listen ?
        (Hurt ? .66f*PosadkaFace::Beat(T,.24f,.72f,.93f,1.61f):
        PosadkaFace::Beat(T,.04f,.67f,1.09f,1.91f)):0.f;
    const float Reset=V.Now==Phase::Review ? PosadkaFace::Beat(float(V.T),2.74f,3.25f,3.42f,3.98f):0.f;
    const float Withdraw=Hurt ? 1.f-(1.f-Speak)*(1.f-Reset):0.f;
    PosadkaBenchHand::Hand(Friend,B,Pressed,Target,T,Speak,Withdraw);
    Carry(V,Friend,B,Handoff::Grip(V,Friend));
}

}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    return Mixer::Expression(V,Friend,Mixer::Focus(V,Friend));
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto Aim=Mixer::Focus(V,Friend);
    const auto F=Mixer::Expression(V,Friend,Aim);
    const float K=Mixer::Press(V,Friend);
    const float Travel=float(V.Fader(Friend));
    auto& P=Layer.Posture;
    P.Focus=1.f;
    // При нажатии на рукоятку плечо почти не поворачивается.
    // Недостающий поворот берёт на себя шея, кисть остаётся на месте.
    P.Turn=F.Glance*(1.f+.27f*K);
    P.Shoulders=F.Glance*(.36f-.27f*K);
    P.Lean+=(Friend ? -.022f:.022f)*Travel;
    P.Pitch=F.Pitch+.093f*Travel;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*F.Pitch+.11f*Travel);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    Mixer::Hand(V,Friend,Bones,K);
    Mixer::Watch(Aim.Target,Friend,Rig,Bones);
    return Layer.Closed;
}
}
