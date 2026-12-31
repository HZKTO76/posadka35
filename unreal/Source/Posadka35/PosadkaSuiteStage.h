// №60. Камера остаётся на одной стороне стола. У каждого своя пластика,
// замок ключницы и экран трогаем в локальных координатах костей P35H.
#pragma once
#include "PosadkaSuiteProps.h"
#include "PosadkaBenchHand.h"
#include <cstring>

namespace PosadkaSuite
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.4*V.Part(),0.,2.4));}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(LocalTime(V),0.f,2.4f);
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{117.-12.*U,-29.*S,166.-4.*U},{5.,46.*S,156.},40.,Friend ? 383:382};
    };
    const auto Single=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        // Разные этажи. Поворот к экрану друга остаётся за границей кадра.
        if (V.Pick==2)
            return Shot{{123.-8.*U,17.*S,84.+6.*U},{24.,49.*S,120.},43.,Friend ? 394:393};
        if (V.Now==Phase::Night && !Friend)
            return Shot{{124.-9.*U,-27.*S,88.+6.*U},{32.,46.*S,108.},44.,389};
        return Shot{{118.-14.*U,-34.*S,115.+4.*U},{14.,46.*S,125.},43.,Friend ? 390:389};
    };
    const auto Tap=[&](bool Friend)
    {
        const double Y=(Friend ? 47.:-47.);
        return Shot{{43.+(V.Now==Phase::Signal ? 0.:2.*U),Y-6.,127.},{49.,Y,74.},44.,Friend ? 392:391};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!V.Part()) return {{242.-22.*U,34.-20.*U,164.+5.*U},{5.,0.,145.},54.,381};
        return Close(V.Part()==1);
    case Phase::Desk:case Phase::Choose:return {{45.,0.,222.},{62.,0.,97.},60.,384};
    case Phase::Wrong:return Close(V.Utug);
    case Phase::Card:
        if (V.Part()) return Close(V.Utug);
        return {{38.+3.*U,V.Utug ? 52.:-52.,149.},{49.,V.Utug ? 46.:-46.,96.},45.,V.Utug ? 386:385};
    case Phase::Answer:
        if (V.Say().Actor==Voice::Vika) return {{61.-8.*U,0.,154.},{78.,0.,101.},56.,387};
        return Close(V.Say().Actor==Voice::Utug);
    case Phase::Night:
        if (V.Pick==2) return V.Part()==1 ? Tap(true):Single(false);
        if (V.Part()==1) return Single(true);
        if (V.Part()==2) return Single(false);
        return {{205.-18.*U,12.,142.-11.*U},{12.,0.,105.},53.,388};
    case Phase::Signal:return Tap(true);
    case Phase::Support:
        if (!V.Part()) return V.Helped ? Tap(true):Single(true);
        return Single(V.Part()==2);
    case Phase::Review:
        if (V.Pick==2) return !V.Part() ? Tap(false):Single(true);
        if (!V.Part()) return Single(false);
        return {{187.+24.*U,-18.+14.*U,126.+4.*U},{11.,0.,108.},54.,395};
    default:return {{215.,0.,145.},{8.,0.,145.},56.,381};
    }
}

inline bool Speaking(const Take& V,bool Friend)
{
    const auto W=V.Say();
    return !V.Knocking() && !W.Silent && W.Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}

inline float Sleep(const Take& V,bool Friend)
{
    if (Friend || V.Pick!=1 || !V.InRoom() || V.Now==Phase::Review) return 0.f;
    if (V.Now!=Phase::Support) return 1.f;
    const float Start=V.Helped ? .87f:1.69f;
    return 1.f-PosadkaFace::Ramp(float(V.T),Start,Start+.62f);
}

inline float Meet(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    if (V.InRoom() && V.Pick==2) return 0.f;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,1.27f,2.12f,5.98f,7.07f);
    case Phase::Wrong:return Beat(T,1.89f,2.58f,3.48f,4.50f);
    case Phase::Answer:return Beat(T,1.12f,1.86f,4.02f,4.76f);
    case Phase::Night:return Friend ? Beat(T,.24f,1.04f,6.17f,7.19f):0.f;
    case Phase::Support:return PosadkaFace::Ramp(T,Friend ? .51f:1.86f,Friend ? 1.2f:2.82f);
    case Phase::Review:return 1.f-PosadkaFace::Ramp(T,3.5f,4.79f);
    default:return 0.f;
    }
}

// Пока Царёв дремлет на стуле, его глаза на 26 см ниже и на 33 см
// ближе к столу. В конце вопроса Утюг поднимает взгляд к кровати.
inline float WatchSleep(const Take& V,bool Friend)
{
    if (!Friend || V.Pick!=1 || V.Now!=Phase::Night) return 0.f;
    return 1.f-PosadkaFace::Ramp(float(V.T),4.15f,4.8f);
}
inline float Direction(const Take& V,bool Friend,float Blend)
{
    const float Desk=V.InRoom() ? (V.Pick==2 ? (Friend ? .016f:-.039f):.085f):.24f;
    const float Gaze=.99f-.328f*WatchSleep(V,Friend);
    return Desk+(Gaze-Desk)*Blend;
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const bool Talk=Speaking(V,Friend);
    const float T=LocalTime(V),D=float(V.T),S=Friend ? -1.f:1.f;
    const float Listen=Meet(V,Friend,0.f),Rest=Sleep(V,Friend);
    const float W=Beat(T,.04f,.36f,1.62f,2.33f);
    const float Jolt=V.Now==Phase::Support && V.Helped && !Friend ? Beat(D,.85f,1.28f,1.45f,2.32f):0.f;
    const bool Worried=V.Now==Phase::Night || V.Now==Phase::Wrong || V.Now==Phase::Support;
    F.Glance=S*Direction(V,Friend,Listen);
    F.Pitch=-(V.InRoom() ? V.Pick==2 ? .53f:.71f:.45f)*(1.f-Listen)-.13f*Rest-.20f*WatchSleep(V,Friend)*Listen;
    const float Nod=Beat(T,.56f,.83f,.95f,1.33f);
    F.Pitch-=(Talk ? .068f:.049f)*Nod;
    F.Tension=W*(Worried ? .51f:.12f);
    F.Brow=(Worried ? -.44f:.20f)*W+.26f*Nod+.54f*Jolt;
    F.Squint=W*(Worried ? .19f:.072f);
    if (V.Now==Phase::Entry) F.Smile=(Friend ? .29f:.18f)*Beat(D,2.34f,3.48f,4.2f,5.66f);
    if (V.Now==Phase::Review && V.Helped)
    {
        const auto Ease=Beat(D,.72f,1.81f,3.35f,4.66f);
        F.Smile=(Friend ? .32f:.19f)*Ease;F.Brow+=.19f*Ease;
    }
    if (Talk)
    {
        const float Lead=float(V.SpeechLead());
        PosadkaFace::Say(F,V.Say().Text,T-Lead-.04f,2.30f-Lead);
        F.Jaw*=1.f-.51f*Rest;
    }
    return F;
}

inline float Press(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float D=float(V.T);
    if (V.Now==Phase::Card && V.Utug==Friend) return Beat(D,.01f,.74f,1.89f,2.39f);
    if (!V.InRoom()) return 0.f;
    if (V.Now==Phase::Night && Friend && V.Part()==2)
        return PosadkaFace::Ramp(D,6.4f,7.19f);
    if (V.Now==Phase::Signal) return Friend ? 1.f:0.f;
    if (V.Now==Phase::Support && !V.Part() && Friend)
        return 1.f-PosadkaFace::Ramp(D,.95f,1.68f);
    return V.Pick==2 && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev)
        ? Beat(LocalTime(V),.02f,.62f,.85f,1.62f):0.f;
}
inline float Lift(const Take& V,bool Friend)
{
    if (!Friend) return 0.f;
    if (V.Now==Phase::Night && V.Part()==2) return 1.1f;
    if (V.Now==Phase::Signal) return 1.1f;
    if (V.Now!=Phase::Support || V.Part()) return 0.f;
    if (!V.Helped) return 1.1f;
    return 3.4f*PosadkaFace::Beat(float(V.T),.075f,.39f,.56f,.8f);
}
inline PosadkaRig::Vec Pad(const Take& V,bool Friend)
{
    const auto A=V.InRoom() ? PhoneAt(Friend):CardAt(V,Friend);
    return {float(A.X),float(A.Y),float(V.InRoom() && V.Pick==1 ? 74.:A.Z)+Lift(V,Friend)};
}

// Таз опирается на мягкое сиденье. Пятки на полу, 44 и 42 см до колена.
// У второй ноги другой вынос стопы. Новые суставы в риг не добавляем.
inline void Sit(float* B,bool Friend)
{
    using namespace PosadkaReunion::Gesture;
    const Vec Shift=Vec{0,.565f,.027f}+Get(B,0).Point({0,.94f,0})*(-1);
    for (int K=0;K<25;++K)
    {
        B[12*K+3]+=Shift.X;B[12*K+7]+=Shift.Y;B[12*K+11]+=Shift.Z;
    }
    for (float Side:{1.f,-1.f})
    {
        const int I=Side>0 ? 13:17;
        const Vec Hip{.095f*Side,.94f,0},Knee{Hip.X,.50f,0},Ankle{Hip.X,.08f,0};
        const Vec Base=Get(B,0).Point(Hip);
        const Vec Foot{.147f*Side,.08f,.431f+.046f*Side*(Friend ? -1.f:1.f)};
        const Vec To=Foot+Base*(-1),Axis=To.Unit();
        const float Along=(To.Size2()+.44f*.44f-.42f*.42f)/(2*std::sqrt(To.Size2()));
        const Vec Forward{.076f*Side,0,1},Bend=(Forward+Axis*(-Axis.Dot(Forward))).Unit();
        const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.44f*.44f-Along*Along));
        const Vec Lower=To+Upper*(-1),Hinge=Cross(Upper,Lower).Unit();
        const auto Thigh=Axes::Aim(Upper,Hinge).Put(B,I,Hip,Base);
        const auto Shin=Axes::Aim(Lower,Hinge).Put(B,I+1,Knee,Thigh.Point(Knee));
        const Axes Flat{{1,0,0},{0,1,0},{0,0,1}};
        Flat.Put(B,I+2,Ankle,Shin.Point(Ankle));
        std::memcpy(B+12*(I+3),B+12*(I+2),12*sizeof(float));
    }
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Press(V,Friend),S=Friend ? -1.f:1.f;
    const float T=LocalTime(V),Rest=Sleep(V,Friend);
    const float Head=Meet(V,Friend,.12f),Chest=Meet(V,Friend,.18f);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=S*Direction(V,Friend,Head);
    P.Shoulders=S*(.09f*(1.f-Chest)+.36f*Chest);
    P.Pitch=F.Pitch+.52f*(Head-Meet(V,Friend,0.f))+.09f*K;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    if (V.InRoom()) Sit(Bones,Friend);
    PosadkaFirst::Bow(Bones,.035f-.17f*P.Pitch+.14f*K+.24f*Rest);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto A=Pad(V,Friend);
    const float Speak=Speaking(V,Friend) && V.Now!=Phase::Card ? Beat(T,.04f,.68f,1.06f,1.91f):0.f;
    const auto Goal=PosadkaFirst::Local(Where(V,Friend),A);
    if (V.InRoom())
    {
        // Ладони лежат на столе. К экрану тянется только рука отправителя.
        const PosadkaRig::Vec Base{-S*.18f,.74f,.48f};
        const PosadkaRig::Vec To=Base*(1.f-K)+Goal*K+PosadkaRig::Vec{0,.029f*4.f*K*(1.f-K),0};
        PosadkaBenchHand::Hand(Friend,Bones,1.f,To,T,0,0);
        PosadkaBenchHand::Hand(!Friend,Bones,1.f,{S*.20f,.74f,.47f},T,0,0);
    }
    else PosadkaBenchHand::Hand(Friend,Bones,K,Goal,T,Speak,0);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance+.72f*S*(Meet(V,Friend,0.f)-Head),-.245f,.245f);
    Layer.EyePitch=(V.InRoom() && V.Pick==2 ? .65f:.34f)*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return std::max(Layer.Closed,Rest);
}
}
