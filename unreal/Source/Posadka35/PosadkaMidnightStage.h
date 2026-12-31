// №70. По одну сторону стола, не пересекая ось взглядов. После Tab право
// голоса переходит к Царёву, сами актёры и их позиции не меняются.
#pragma once
#include "PosadkaMidnightProps.h"
#include "PosadkaBenchHand.h"

namespace PosadkaMidnight
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(LocalTime(V),0.f,2.4f);
    // Соседние фразы одного говорящего идут одним проездом.
    int First=V.Part(),Last=First;
    while (First>0 && V.Say(First-1).Actor==V.Say().Actor && !V.Say(First-1).Silent) --First;
    while (Last+1<V.Parts() && V.Say(Last+1).Actor==V.Say().Actor && !V.Say(Last+1).Silent) ++Last;
    const double Move=Ramp(float(V.T-Seconds*First),0.f,float(Seconds*(1+Last-First)));
    const auto FaceShot=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{101.-12.*Move,-27.*S,161.-3.*Move},{6.,44.*S,159.},47.,Friend ? 569:570};
    };
    const auto Speaker=[&](){return FaceShot(V.Say().Actor==Voice::Utug);};
    switch (V.Now)
    {
    case Phase::Entry:
        if (!V.Part()) return {{220.-24.*U,39.-24.*U,157.+12.*U},{5.,0.,142.},59.,568};
        if (V.Say().Actor==Voice::Bpanchik)
            return {{34.+3.*U,29.,141.},{52.,32.,94.},40.,571};
        return Speaker();
    case Phase::Desk:return {{36.,9.,200.},{58.,14.,94.},51.,572};
    case Phase::Inspect:
        if (V.Part()) return Speaker();
        if (V.Item==1) return {{28.+6.*U,33.,142.},{52.,32.,94.},44.,573};
        return {{38.+5.*U,13.,161.},{61.,11.-4.*Slide(V),94.},59.,574};
    case Phase::Switch:return {{194.,-16.,163.},{7.,0.,145.},61.,575};
    case Phase::Debate:
        if (!V.Part()) return {{170.+24.*U,28.-48.*U,157.},{5.,0.,145.},63.,576};
        return Speaker();
    case Phase::Choose:return {{41.,-23.,212.},{58.,-20.,94.},51.,577};
    case Phase::Count:return {{27.,-31.,150.},{56.,-33.,98.},59.,578};
    case Phase::Miss:return {{126.,-14.,151.},{10.,-48.,146.},71.,579};
    case Phase::Broadcast:
        if (!V.Part())
        {
            if (V.Sent==3) return {{29.+6.*U,-12.,149.},{51.,-9.,97.},49.,580};
            return {{29.+4.*U,-34.,152.},{54.,-34.,98.},61.,581};
        }
        if (V.Say().Actor==Voice::Utug) return FaceShot(true);
        if (V.Sent==3) return FaceShot(false);
        return {{105.-8.*Move,-10.+11.*Move,156.+3.*Move},{12.,-51.,156.},55.,582};
    case Phase::Review:
    {
        const double Pull=Ramp(float(V.T),0.f,3.f);
        return {{171.+34.*Pull,-16.+24.*Pull,163.+9.*Pull},{5.,0.,145.},63.,583};
    }
    default:return {{217.,0.,145.},{8.,0.,145.},56.,568};
    }
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline float Meet(const Take& V,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,1.69f,2.31f,4.44f,5.16f)+Beat(T,6.92f,7.72f,8.44f,9.34f);
    case Phase::Inspect:return Beat(T,3.84f,4.71f,5.91f,6.92f);
    case Phase::Switch:return PosadkaFace::Ramp(T,0.f,.63f);
    case Phase::Debate:return 1.f-PosadkaFace::Ramp(T,5.82f,6.99f);
    case Phase::Miss:return Beat(T,.05f,.49f,1.52f,2.16f);
    case Phase::Broadcast:return Beat(T,8.94f,9.81f,10.72f,11.76f);
    case Phase::Review:return PosadkaFace::Ramp(T,.64f,1.43f);
    default:return 0.f;
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const bool Talk=Speaking(V,Friend);
    const float T=LocalTime(V),S=Friend ? -1.f:1.f;
    const float Listen=Meet(V,0.f),Word=Beat(T,.04f,.36f,1.62f,2.32f);
    const bool Address=Open(V) && !Friend && V.Sent!=3;
    const float Mic=Address ? Beat(float(V.T),1.55f,2.32f,8.92f,9.59f):0.f;
    const bool Read=V.Now==Phase::Inspect && V.Item==2;
    const float Desk=(Read ? .65f:.27f)-.51f*Mic;
    F.Glance=S*(Desk+(.99f-Desk)*Listen);
    const float Nod=Beat(T,.56f,.83f,.95f,1.33f);
    F.Pitch=(-.54f+.38f*Mic)*(1.f-Listen)-(Talk ? .074f:.04f)*Nod;
    const bool Strain=V.Now==Phase::Miss || V.Now==Phase::Debate || V.Pick==2;
    F.Tension=(Friend ? .26f:.14f)+(Strain ? .58f:.26f)*Word;
    F.Brow=Talk ? (.16f-F.Tension)*Word+.34f*Nod:(Friend ? -.42f:.33f)*Word;
    F.Squint=(.05f+.19f*F.Tension)*Word;
    if (V.Now==Phase::Debate)
    {
        const float Memory=Beat(float(V.T),1.34f,2.69f,3.78f,5.28f);
        F.Smile=(Friend ? .43f:.22f)*Memory;
        F.Squint+=.11f*Memory;
        F.Tension*=1.f-.86f*Memory;
        F.Brow+=.32f*Memory;
    }
    if (V.Now==Phase::Entry && Friend)
    {
        const float Thought=Beat(float(V.T),1.68f,2.61f,4.29f,5.34f);
        F.Tension+=.42f*Thought;
        F.Pitch-=.11f*Thought;
        F.Brow-=.28f*Thought;
    }
    if (Talk) PosadkaFace::Say(F,V.Say().Text,T-.04f,2.30f);
    F.Jaw*=.76f;
    if (Friend && F.Round<0.f) F.Round*=.32f;
    return F;
}
inline float Reach(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    if (V.Now==Phase::Inspect && Friend) return Beat(float(V.T),.02f,.67f,1.69f,2.32f);
    if (V.Now==Phase::Broadcast && !Friend) return Beat(float(V.T),0.f,.29f,.86f,1.65f);
    return 0.f;
}
inline Site Pad(const Take& V,bool Friend)
{
    if (Friend)
    {
        if (V.Item==1) return Place(V,Cursor);
        const auto A=Place(V,Ledger);
        return {A.X-10.,A.Y+5.,A.Z+1.06};
    }
    if (V.Sent==3) return Place(V,RecordLamp);
    const auto A=Place(V,Button);
    return {A.X,A.Y,A.Z+1.68};
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Reach(V,Friend),S=Friend ? -1.f:1.f;
    const float D=float(V.T),T=LocalTime(V);
    const float Head=Meet(V,.12f),Chest=Meet(V,.18f),Eyes=Meet(V,0.f);
    auto& P=Layer.Posture;
    P.Focus=1.f; P.Turn=F.Glance+.7f*S*(Head-Eyes);
    P.Shoulders=S*(.09f*(1.f-Chest)+.36f*Chest);
    P.Pitch=F.Pitch+.52f*(Head-Eyes)+.09f*K;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*P.Pitch+.19f*K);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto A=Pad(V,Friend);
    // К собственному телефону ведём кисть над углом консоли.
    const float LiftPhone=V.Sent==3 && !Friend ? .135f*(1.f-K):0.f;
    const PosadkaRig::Vec Goal{float((Where(Friend).Y-A.Y)*.01),float(A.Z*.01)+LiftPhone,float(A.X*.01)};
    const bool Gesture=(Friend ? V.Now!=Phase::Inspect:V.Now!=Phase::Broadcast) && Speaking(V,Friend);
    const float Speak=Gesture ? Beat(T,.04f,.68f,1.06f,1.91f):0.f;
    const float Pull=Friend && V.Now==Phase::Debate ? Beat(D,.04f,.69f,1.67f,2.26f):0.f;
    PosadkaBenchHand::Hand(Friend,Bones,K,Goal,T,Speak,Pull);
    // В паузе локоть опускается, кисть расслабляется. При движении
    // к столу возвращаем приоритет контакту с поверхностью.
    const float Rest=1.f-K;
    if (Rest>0.f)
        PosadkaReunion::Gesture::Reach(Bones,-S,{-S*.237f,1.038f+.059f*Speak,.104f+.040f*Speak},
            {S*.22f,-.83f,.52f},{.38f,S*.46f,-S*.52f},Rest*Rest*(1.f-.22f*Speak),-.85f);
    if (V.Missed && V.Now==Phase::Miss && !Friend)
    {
        // «У меня лапки». Локти прижаты, кисти поднимаются вместе,
        // пальцы свисают. После реплики обе кисти возвращаются к покою.
        const float Paw=Beat(D,.18f,.84f,1.54f,2.27f);
        const float Lift=Beat(D,.82f,1.01f,1.18f,1.39f);
        for (float Side:{1.f,-1.f})
            PosadkaReunion::Gesture::Reach(Bones,Side,{Side*.109f,1.331f+.03f*Lift,.197f},
                {Side*.13f,-.98f,.36f},{.11f,Side*.24f,Side*.96f},Paw,-.64f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance+.72f*S*(Eyes-Head),-.245f,.245f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
