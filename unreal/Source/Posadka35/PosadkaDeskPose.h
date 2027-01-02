// №91. По очереди работают правая ладонь у трубы и левая у телефона.
// До разгибания локтя задаём точку касания. Колени и пятки решаются отдельно.
#pragma once
#include "PosadkaDeskProps.h"
#include "PosadkaSuiteStage.h"

namespace PosadkaDesk
{
inline double Knock(const Take& V,bool Friend)
{
    const auto Impact=[](double Age){return Peak(Age,-.093,0.,.027,.144);};
    const auto Pair=[&](double T,double First)
    {
        return Impact(T-First)+Impact(T-First-.37);
    };
    if (!Friend)
    {
        if (V.Now==Phase::Entry) return Pair(V.T,2.4);
        if (V.Now==Phase::Choice && V.Reply.Now==WallReply::State::Example) return Pair(V.Reply.T,.09);
    }
    else
    {
        if (V.Now==Phase::Answer && V.Pick==1 && !V.Matched) return Pair(V.T,.15);
        if (V.Now==Phase::Choice && V.Reply.Active() && V.Strike)
        {
            // Мягкий старт и ускорение к трубе, затем отскок.
            const double U=std::clamp(1.+V.SinceStrike/Take::Downswing,0.,1.);
            return U*U*(1.45-.45*U)*(1.-Fade(V.SinceStrike,.027,Take::Rebound));
        }
    }
    return 0.;
}
inline double Listen(const Take& V)
{
    if (V.Now==Phase::Choice && V.Rhythm) return V.Reply.Active() ? 1.:.58;
    if (V.Now==Phase::Answer && V.Pick==1) return 1.-Fade(V.T,.69,1.71)+Peak(V.T,5.61,6.1,9.,9.82);
    if (V.Now==Phase::Entry) return Peak(V.T,2.38,3.15,4.05,5.2)+Peak(V.T,10.3,11.84,15.,15.83);
    if (V.Now==Phase::Exit) return Peak(V.T,2.76,3.4,7.23,8.4);
    return 0.;
}
inline double LeafContact(const Take& V)
{
    if (V.Now==Phase::Paper) return 1.;
    if (V.Now==Phase::Exit) return 1.-Fade(V.T,.08,.91);
    if (V.Now==Phase::Answer) return Fade(V.T,10.69,12.);
    return 0.;
}
inline double CheckCall(const Take& V)
{
    if (V.Now==Phase::Copy) return Peak(V.T,0.,.44,.57,1.31)+.39*Peak(V.T,6.34,6.96,7.58,8.62);
    if (V.Now==Phase::Answer && V.Pick==3) return Peak(V.T,.14,.94,2.32,2.97);
    return 0.;
}
inline Point UtugFinger(const Take& V,bool Left)
{
    if (Left)
    {
        const double U=CheckCall(V);
        return {43.+7.3*U,-26.-6.*U,Level+.054+U*1.01+16.*U*(1.-U)};
    }
    const bool Choice=V.Now==Phase::Choice && V.Reply.Active();
    const bool Reply=V.Now==Phase::Answer && V.Pick==1 && !V.Matched;
    const double W=Choice ? 1.:Reply ? 1.-Fade(V.T,.68,1.48):0.;
    const double U=LeafContact(V);
    const double Gesture=Speaking(V,Voice::Utug) ? Peak(Slot(V),.15,.68,1.57,2.61)*(1.-W)*(1.-U):0.;
    const auto A=Attach({Page,PaperAngle(V),0.},{9.86,0.,.15});
    const double Slide=V.Strike==4 ? Peak(V.SinceStrike,0.,.08,.13,.35):0.;
    const double H=Pipe.Z+.046+6.1*(1.-Knock(V,true));
    const double L=1.-W-U;
    return {42.*L+A.X*U+Pipe.X*W-2.4*Gesture,21.*L+A.Y*U+(Pipe.Y-4.*Slide)*W+4.6*Gesture,
            (Level+.054)*L+A.Z*U+H*W+13.*Gesture+17.*(W*(1.-W)+U*(1.-U))};
}
inline Point TsarevFinger(const Take& V,bool Left)
{
    const bool Rest=V.Now!=Phase::Choice && !(V.Now==Phase::Entry && V.T<3.);
    const double Talk=Speaking(V,Voice::Tsarev) ? Peak(Slot(V),.14,.63,1.58,2.41):0.;
    if (Left) return {-7.,132.+Talk*5.,68.+Talk*11.};
    return {Pipe.X,126.,Pipe.Z+.046+(Rest ? 1.1+.62*std::sin(2.6*V.Clock):6.6*(1.-Knock(V,false)))};
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    const float T=Slot(V);
    const float Alert=float(Listen(V));
    const float Peek=V.Now==Phase::Copy ? 1.f:float(LeafContact(V)+.77*CheckCall(V));
    const bool Talk=Speaking(V,Friend ? Voice::Utug:Voice::Tsarev);
    const float VoiceWeight=Talk ? PosadkaFace::Beat(T,.12f,.63f,1.84f,2.73f):0.f;
    const float Alarm=V.Now==Phase::Exit ? float(Peak(V.T,6.16,6.49,8.13,9.)):0.f;
    // Царёв усмехается на своей реплике. Утюг отвечает на обратном плане.
    const double Grin=Friend ? Peak(V.T,8.78,9.13,9.47,10.32):Peak(V.T,6.41,7.25,7.91,8.94);
    const float Smile=V.Now==Phase::Answer && V.Pick==1 ? float(Grin)*(V.Matched ? .45f:.21f):0.f;
    PosadkaFace::Cue F;
    F.Glance=Friend ? .08f+.85f*Alert-.25f*Peek-.81f*Alarm:-.22f-.36f*VoiceWeight;
    F.Pitch=Friend ? -.038f-.41f*Peek-.13f*Alert:-.18f+.17f*VoiceWeight;
    F.Pitch+=.035f*std::sin(float(1.47*V.Clock))-.073f*VoiceWeight;
    F.Brow=-.21f-.32f*Peek+.34f*Alert+.43f*VoiceWeight+.26f*Alarm;
    F.Squint=.115f+.18f*Peek+.18f*Alarm+.13f*VoiceWeight;
    F.Smile=Smile*(Friend ? .56f:1.f);
    F.Downturn=V.Pick==2 ? .29f:.11f;
    F.Tension=.55f+.19f*VoiceWeight+.18f*Alarm-.42f*Smile;
    if (Talk) PosadkaFace::Say(F,V.Say().Text,T-VoiceStart(V)-.058f,VoiceSpan(V)-.15f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* B)
{
    if (!B) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance*.68f;P.Pitch=F.Pitch;P.Shoulders=.24f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,B,&P);
    PosadkaSuite::Sit(B,Friend);
    const float Lean=Friend ? .18f+.15f*float(LeafContact(V))+.13f*float(CheckCall(V)):.13f;
    PosadkaFirst::Bow(B,Lean+.039f*float(Knock(V,Friend))+.016f*std::sin(Clock*1.48f));
    PosadkaFooting::Align(Rig,B,0.f,0,0);
    for (bool Left:{false,true})
    {
        const auto Q=Friend ? UtugFinger(V,Left):TsarevFinger(V,Left);
        const auto Goal=PosadkaFirst::Local(Where(V,Friend),{float(Q.X),float(Q.Y),float(Q.Z)});
        PosadkaBenchHand::Hand(Left,B,1.f,Goal,Slot(V),0.f,0.f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=.37f*F.Glance;Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,B,2.f);
    return Layer.Closed;
}
}
