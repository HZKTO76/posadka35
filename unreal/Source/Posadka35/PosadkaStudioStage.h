// №51 «Доля за работу». Оба героя сохраняют свою сторону пульта.
// Камеры и реквизит в сантиметрах UE, позы P35G в метрах.
#pragma once
#include "PosadkaStudioRun.h"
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

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    PosadkaFace::Cue F;
    const float T=LocalTime(V),D=float(V.T),S=Friend ? -1.f:1.f;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Solo=V.Pick==2;
    const float W=Beat(T,.03f,.36f,1.37f,1.96f);
    const float Nod=Beat(T,.42f,.65f,.74f,1.15f);
    const auto Look=[&](float Yaw,float Pitch,float K)
    {
        F.Glance+=(Yaw-F.Glance)*K;
        F.Pitch+=(Pitch-F.Pitch)*K;
    };
    // Ближняя дорожка. Для взгляда на напарника поворачиваются и плечи.
    F.Glance=S*.39f;
    F.Pitch=-.57f;
    switch (V.Now)
    {
    case Phase::Entry:
        Look(.98f*S,0.f,Beat(D,Friend ? .06f:.38f,Friend ? .62f:.97f,3.51f,4.23f));
        Look(.24f*S,-.15f,Beat(D,4.03f,4.57f,5.66f,6.16f));
        Look(.92f*S,-.04f,Beat(D,6.07f,6.54f,7.2f,7.94f));
        F.Brow=(V.Deal==2 ? (Friend ? -.62f:.43f):V.Part()==2 ? .47f:-.19f)*W;
        F.Tension=(V.Deal==2 ? .72f:.27f)*W;
        F.Smile=(V.Deal==3 && Friend && !V.Part() ? .32f:0.f)*W;
        F.Squint=(V.Deal==2 && Friend ? .25f:.1f)*W;
        break;
    case Phase::Listen:
    {
        const float Meet=Beat(D,Friend==V.Friend ? 1.65f:2.14f,Friend==V.Friend ? 2.29f:2.71f,3.23f,3.93f);
        if (Friend!=V.Friend) Look(.68f*S,-.42f,Beat(D,.05f,.48f,1.64f,2.48f));
        Look(.98f*S,0.f,Meet);
        F.Brow=(V.Part() ? .49f:-.31f)*W;
        F.Smile=(V.Coin && V.Friend ? .54f:.16f)*Meet;
        F.Squint=.18f*W;
        break;
    }
    case Phase::Cue:
        F.Tension=.45f;F.Brow=-.37f;F.Squint=.19f;
        break;
    case Phase::Miss:
        Look(.24f*S,-.13f,W);
        F.Tension=.58f*W;F.Squint=.29f*Nod;F.Brow=.43f*W;
        break;
    case Phase::Mix:
    {
        const float Together=Beat(D,1.32f,2.13f,3.69f,4.29f);
        const float Phone=Beat(D,4.14f,4.71f,6.09f,6.86f);
        Look(.86f*S,-.09f,Together);
        Look(.37f*S,-.45f,Phone);
        Look(.98f*S,-.01f,Beat(D,6.23f,6.84f,7.34f,8.f));
        F.Smile=(Friend ? .46f:.27f)*Together;
        F.Tension=.75f*Beat(D,5.94f,6.51f,7.46f,8.f);
        F.Brow=Phone*.51f+(Friend ? -.63f:.36f)*F.Tension;
        F.Squint=.24f*F.Tension;
        break;
    }
    case Phase::Choose:
        Look(Friend ? -.04f:.72f,Friend ? -.56f:-.32f,1.f);
        F.Tension=.42f;
        break;
    case Phase::Answer:
        Look(Friend ? -.04f:.72f,Friend ? -.56f:-.32f,1.f);
        Look(.99f*S,0.f,Beat(D,Friend ? .23f:.02f,Friend ? .81f:.62f,3.63f,4.24f));
        Look(.24f*S,-.16f,Ramp(D,4.21f,4.81f));
        Look(.91f*S,-.04f,Beat(D,6.26f,6.89f,7.33f,8.f));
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
        Look(.24f*S,-.16f,1.f);
        Look(.98f*S,0.f,Beat(D,1.78f,2.38f,3.46f,3.99f));
        Look(Friend && Solo ? .37f:.33f*S,-.36f,Ramp(D,3.46f,4.f));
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

namespace Mixer
{
using namespace PosadkaReunion::Gesture;
inline float Press(const Take& V,bool Friend)
{
    if (V.Now==Phase::Mix) return PosadkaFace::Beat(float(V.T),.01f,.39f,4.67f,5.18f);
    if (V.Now==Phase::Listen && Friend==V.Friend)
        return PosadkaFace::Beat(float(V.T),.01f,.39f,3.47f,3.97f);
    return 0.f;
}

inline void Hand(const Take& V,bool Friend,float* B,float Pressed)
{
    const Vec Target{Friend ? .32f:-.32f,1.038f,.47f+.14f*float(V.Fader(Friend))};
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V);
    const float Speak=Talk && V.Now!=Phase::Listen ? PosadkaFace::Beat(T,.04f,.67f,1.09f,1.91f):0.f;
    const float Reset=V.Now==Phase::Review ? PosadkaFace::Ramp(float(V.T),2.89f,3.96f):0.f;
    const float Withdraw=V.Pick==2 && Friend ? std::max(Speak,Reset):0.f;
    PosadkaBenchHand::Hand(Friend,B,Pressed,Target,T,Speak,Withdraw);
}

}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Mixer::Press(V,Friend);
    const float Travel=float(V.Fader(Friend));
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=F.Glance;
    P.Shoulders=F.Glance*(.36f-.27f*K);
    P.Lean+=(Friend ? -.022f:.022f)*Travel;
    P.Pitch=F.Pitch+.093f*Travel;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*F.Pitch+.11f*Travel);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    Mixer::Hand(V,Friend,Bones,K);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance,-.245f,.245f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
