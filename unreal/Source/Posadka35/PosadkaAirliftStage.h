// №69. В кадре один Утюг. Бпанчик у окна справа, позади в темноте ангар.
#pragma once
#include "PosadkaAirliftProps.h"
#include "PosadkaContractStage.h"
#include "PosadkaBenchHand.h"

namespace PosadkaAirlift
{
using PosadkaFirst::Shot;
inline PosadkaFirst::Mark Where(bool Friend)
{
    return Friend ? PosadkaFirst::Mark{}:PosadkaFirst::Mark{0.f,0.f,-25.f,0.f};
}

inline Shot Camera(const Take& V)
{
    const int I=V.Part();
    const double U=PosadkaFace::Ramp(Syllable(V),0.f,float(Seconds));
    const auto Face=[&](int K,double Y,double Fov)
    {
        return Shot{{122.-12.*U,Y,157.+4.*U},{8.,4.,159.},Fov,K};
    };
    const auto ApronView=[&](int K,double Y)
    {
        return Shot{{316.-28.*U,Y,167.},{-72.,0.,137.},65.,K};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return ApronView(549,-45.);
        if (I==1) return {{34.+3.*U,5.,169.},{56.,-15.,103.},61.,550};
        if (I==2) return {{49.+5.*U,31.,183.},{83.,34.,106.},58.,551};
        return Face(552,47.,43.);
    case Phase::Sweep:return {{44.,-22.,165.},{75.,-22.,107.},44.,553};
    case Phase::Miss:return Face(554,28.,47.);
    case Phase::Proof:
        if (!I) return {{40.+3.*U,-10.,167.},{51.,-15.,105.},66.,555};
        if (I==1) return V.Copy ? Shot{{38.+4.*U,14.,149.},{51.,14.,100.2},53.,556}:
            Shot{{32.+3.*U,-43.,162.},{51.,-53.,102.},42.,557};
        return {{97.-7.*U,26.,128.},{35.,-12.,119.},46.,558};
    case Phase::Choose:return {{189.,81.,140.},{8.,3.,143.},58.,559};
    case Phase::Answer:
        if (!I && V.Copy)
        {
            const auto P=Ticket(V);
            return {{26.,P.Y,169.},{P.X,P.Y,100.1},58.,V.Pick==1 ? 560:561};
        }
        if (!I) return Face(562,32.,42.);
        if (I==1) return Face(563,57.,39.);
        if (I==2) return {{178.-14.*U,-61.,147.},{4.,1.,147.},46.,564};
        if (I==3) return Face(565,35.,42.);
        return ApronView(566,166.);
    default:return {{328.,-129.,171.},{-99.,-11.,137.},70.,567};
    }
}

inline float Dimmer(const Take& V,int I)
{
    if (I==6) return V.Window() ? 1.f:V.Lit() ? .21f:.02f;
    if (I==7) return .09f+.91f*PosadkaFace::Beat(float(std::fmod(V.Clock,1.67)),.02f,.11f,.17f,.53f);
    if (I==2 && V.Now==Phase::Entry) return .59f+.41f*PosadkaFace::Ramp(float(V.T),.06f,1.52f);
    return 1.f;
}

namespace Acting
{
inline float Read(const Take& V,float Delay)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    const float T=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,1.39f,2.33f,5.29f,6.14f)+Ramp(T,8.45f,9.48f);
    case Phase::Sweep:return 1.f;
    case Phase::Miss:return 1.f-.77f*Beat(T,.13f,.6f,1.52f,2.32f);
    case Phase::Proof:return 1.f-Ramp(T,4.55f,5.87f);
    case Phase::Answer:return V.Copy ? Beat(T,.03f,.42f,1.37f,2.18f):0.f;
    default:return 0.f;
    }
}
inline float Look(const Take& V,float Delay)
{
    const float T=float(V.T)-Delay;
    const float Down=Read(V,Delay);
    const float B=V.Now==Phase::Proof ? PosadkaFace::Ramp(T,1.17f,1.87f)*(V.Copy ? .57f:-.21f):
        V.Now==Phase::Answer ? (V.Pick==1 ? .78f:.47f):0.f;
    return .44f*(1.f-Down)+(-.24f+B)*Down;
}
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    if (!Friend) return F;
    const float T=float(V.T),L=Syllable(V),Down=Acting::Read(V,0.f);
    const float Sky=V.Now==Phase::Entry ? Beat(T,6.45f,7.39f,8.03f,8.64f):0.f;
    const float Fear=V.Now==Phase::Proof ? Beat(T,4.25f,5.39f,6.57f,7.18f):0.f;
    const float Aside=V.Now==Phase::Answer ? Beat(T,3.05f,4.72f,7.f,9.57f):0.f;
    const float Alarm=V.Now==Phase::Entry ? Beat(T,6.81f,7.64f,8.77f,9.57f):
        V.Now==Phase::Answer ? Beat(T,1.87f,2.68f,8.68f,10.04f):0.f;
    const float Speech=Talk(V) ? Beat(L,.03f,.49f,.85f,2.26f):0.f;
    F.Glance=Acting::Look(V,0.f)-.42f*Sky-.19f*Fear-.26f*Aside;
    F.Pitch=-.49f*Down+.19f*Sky-.063f*Speech-.16f*Aside-.075f*Alarm;
    F.Brow=-.28f*Down+.57f*Sky-.39f*Fear+.23f*Speech-.28f*Aside-.57f*Alarm;
    F.Squint=.11f*Down+.22f*Sky+.14f*Aside;
    F.Tension=std::min(1.f,.39f+.46f*Fear+.11f*Speech+.21f*Aside+.56f*Alarm);
    F.Smile=V.Now==Phase::Answer && V.Pick==1 ? .19f*Beat(T,9.91f,10.89f,11.32f,11.99f):0.f;
    if (Talk(V))
    {
        PosadkaFace::Say(F,V.Say().Text,L-.04f,2.28f);
        F.Jaw*=.76f+.16f*Alarm;
        if (F.Round<0.f) F.Round*=.35f;
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.)),T=float(V.T),L=Syllable(V);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance+Acting::Look(V,.1f)-Acting::Look(V,0.f);
    P.Pitch=F.Pitch+.49f*(Acting::Read(V,0.f)-Acting::Read(V,.114f));
    P.Shoulders=.24f*Acting::Look(V,.16f);
    P.Lean+=.046f*Press(V);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.038f-.14f*P.Pitch+.061f*Press(V));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (Friend)
    {
        const float Explain=Talk(V) ? PosadkaFace::Beat(L,.12f,.63f,1.14f,2.16f):0.f;
        const float Shiver=V.Now==Phase::Proof ? PosadkaFace::Beat(T,4.66f,5.26f,6.19f,7.05f):0.f;
        const auto H=Place(V,Handle);
        PosadkaBenchHand::Hand(true,Bones,Hold(V),{float(-H.Y*.01),float(H.Z*.01),float(H.X*.01)},
            L,.56f*Explain+Shiver*(.29f+.12f*std::sin(44.f*T)),.13f*Shiver);
        // Второй рукой придерживает край копии и передвигает к пассажиру
        // или к себе. При отказе рука остаётся возле корпуса.
        const auto Q=Ticket(V);
        const float Move=V.Now==Phase::Answer && V.Copy ? PosadkaFace::Beat(T,.01f,.64f,1.58f,2.34f):0.f;
        PosadkaBenchHand::Hand(false,Bones,Move,{float((4.-Q.Y)*.01),1.0024f,float((Q.X-2.8)*.01)},
            L,.26f*Explain,1.f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.39f*F.Glance+.69f*(F.Glance-P.Turn),-.246f,.246f);
    Layer.EyePitch=.51f*F.Pitch+.49f*(F.Pitch-P.Pitch);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
