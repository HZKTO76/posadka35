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
    return 1.f-(V.Helped ? PosadkaFace::Ramp(float(V.T),.92f,1.65f):
        PosadkaFace::Ramp(float(V.T),1.69f,2.31f));
}

inline float Meet(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    if (V.InRoom() && V.Pick==2) return 0.f;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,Friend ? 1.69f:1.36f,Friend ? 2.39f:2.18f,5.98f,7.07f);
    case Phase::Wrong:return Beat(T,1.89f,2.58f,3.48f,4.50f);
    case Phase::Answer:return Beat(T,1.12f,1.86f,4.02f,4.76f);
    case Phase::Night:return Friend ? Beat(T,.24f,1.04f,5.96f,7.01f):0.f;
    case Phase::Support:
        if (Friend) return PosadkaFace::Ramp(T,.28f,1.08f);
        return V.Helped ? PosadkaFace::Ramp(T,1.36f,2.32f):PosadkaFace::Ramp(T,1.86f,2.82f);
    case Phase::Review:return 1.f-PosadkaFace::Ramp(T,3.5f,4.68f);
    default:return 0.f;
    }
}

namespace Hotel
{
using PosadkaRig::Vec;
struct Aim
{
    float Turn,Pitch;
    Vec Point;
};

// Отдельные марки глаз для двух этажей и общей комнаты. Глаза идут
// к новой цели раньше головы. Сначала Утюг видит согнувшегося Царёва,
// затем провожает его взглядом, пока тот выпрямляется на стуле.
inline Aim Focus(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    const float T=float(V.T),S=Friend ? -1.f:1.f;
    const auto P=PhoneAt(Friend);
    Aim A=V.InRoom() ? Aim{-.056f*S,-.71f,{float(P.X),float(P.Y),float(P.Z)}}:
        Aim{.34f*S,-.45f,{78,0,101}};
    if (V.InRoom() && V.Pick==2)
    {
        // Взгляд читает текст на своём телефоне, другой герой этажом ниже.
        const float Scan=V.Audible() ? Beat(LocalTime(V),.14f,.52f,1.09f,1.72f):0.f;
        A.Point.Y+=S*1.2f*Scan;
        A.Point.X+=1.5f*Scan;
        A.Pitch=-.68f;
        return A;
    }
    if (V.Now==Phase::Card && V.Utug==Friend)
    {
        const auto C=CardAt(V,Friend);
        const Vec Key{float(C.X),float(C.Y),float(C.Z)};
        const float Head=Beat(T,.02f,.72f,1.96f,2.78f);
        const float Eyes=Beat(T,0.f,.52f,1.91f,2.58f);
        A.Turn+=(-.16f*S-A.Turn)*Head;
        A.Pitch-=.41f*Head;
        A.Point=A.Point+(Key+A.Point*(-1))*Eyes;
    }
    const float Head=Meet(V,Friend,.12f),Eyes=Meet(V,Friend,0.f);
    const float Rest=Sleep(V,Friend);
    float Low=0.f,Lean=0.f;
    if (Friend && V.Now==Phase::Night) Low=Lean=1.f;
    if (Friend && V.Now==Phase::Support)
    {
        Low=Sleep(V,false);
        Lean=1.f-Meet(V,false,.08f);
    }
    const Vec Other=V.InRoom() ? Vec{9.f+21.f*Lean+10.f*Low,S*(37.f+11.f*Lean),129.f-14.f*Lean-11.f*Low}:
                                  Vec{Friend ? 5.f:6.f,S*(Friend ? 43.f:33.f),Friend ? 166.f:164.f};
    A.Point=A.Point+(Other+A.Point*(-1))*Eyes;
    A.Turn+=(S*(.99f-.20f*Lean-.12f*Low)-A.Turn)*Head;
    A.Pitch+=(-.13f*Low-.09f*Lean-A.Pitch)*Head-.13f*Rest;
    return A;
}

// Сходимость рассчитывается для двух центров радужек. Сдвиг костей
// компенсирует вращение вокруг центра глаза в системе головы.
inline void Watch(Vec Point,const Take& V,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const Vec Local=PosadkaFirst::Local(Where(V,Friend),Point);
    const auto Head=Get(Bones,4);
    const auto A=Axes::Read(Head);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Local+Head.Point(C)*(-1);
        const float X=D.Dot(A.X),Y=D.Dot(A.Y),Z=D.Dot(A.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.41f,.41f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.43f,.31f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        Axes{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}}.Put(Bones,25+I,C,C);
    }
}

inline PosadkaFace::Cue Expression(const Take& V,bool Friend,const Aim& Target)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    F.Glance=Target.Turn;
    F.Pitch=Target.Pitch;
    if (!V.Audible()) return F;
    // Поза говорящего готовится до первой фонемы. Не переключаем
    // голову и брови скачком на отметке 0,90 с, когда вступает голос.
    const bool Talk=Speaking(V,Friend);
    const bool WaitForVoice=Friend && V.SpeechLead()>0.;
    const float T=LocalTime(V),D=float(V.T),Rest=Sleep(V,Friend);
    const float W=WaitForVoice ? Beat(T,.73f,1.05f,1.62f,2.33f):
        Beat(T,Talk ? .04f:.19f,Talk ? .36f:.64f,1.62f,2.33f);
    const bool Worried=V.Now==Phase::Night || V.Now==Phase::Wrong || V.Now==Phase::Support;
    const float Nod=WaitForVoice ? Beat(T,1.03f,1.31f,1.45f,1.84f):
        Talk ? Beat(T,.56f,.83f,.95f,1.33f):Beat(T,1.18f,1.52f,1.64f,2.01f);
    F.Pitch-=(Talk ? .053f:.028f)*Nod;
    F.Tension=W*(Worried ? (Talk || WaitForVoice ? .31f:.19f):.12f);
    F.Brow=(Worried ? -.32f:.20f)*W+.18f*Nod;
    F.Squint=W*(Worried ? .14f:.072f);
    if (V.Now==Phase::Entry) F.Smile=(Friend ? .29f:.18f)*Beat(D,2.34f,3.48f,4.2f,5.66f);
    if (V.Pick==1 && V.Now==Phase::Night)
    {
        const float Ward=Friend ? Beat(D,1.1f,1.97f,3.96f,6.81f):Beat(D,.31f,1.19f,5.14f,7.18f);
        F.Tension+=.29f*Ward;
        F.Downturn+=.22f*Ward;
        F.Brow+=(Friend ? .53f:-.44f)*Ward;
    }
    if (V.Pick==1 && V.Now==Phase::Support)
    {
        if (!Friend)
        {
            // Первый удар проходит во сне. После второго Царёв открывает
            // глаза и узнаёт больничный сигнал. При отказе он просыпается сам.
            const float Flinch=V.Helped ? Beat(D,.09f,.21f,.25f,.62f):0.f;
            const float Wake=V.Helped ? Beat(D,.88f,1.16f,1.36f,2.01f):0.f;
            const float Recall=Beat(D,2.18f,2.76f,3.52f,4.48f);
            F.Brow+=-.43f*Flinch+.67f*Wake+(V.Echo && V.Helped ? .57f:.34f)*Recall;
            F.Pitch+=.038f*Flinch+.066f*Wake;
            F.Squint+=.23f*Wake+.10f*Recall;
            F.Tension+=.34f*Flinch+.46f*Wake+.25f*Recall;
            F.Downturn+=.18f*Wake+.22f*Recall;
        }
        else
        {
            const float Wait=Beat(D,.67f,1.28f,3.78f,5.07f);
            const float Promise=V.Helped ? Beat(D,4.81f,5.27f,5.89f,6.94f):0.f;
            F.Tension+=.35f*Wait;
            F.Downturn+=.28f*Wait;
            F.Brow+=.38f*Wait+.41f*Promise;
            F.Pitch+=.046f*Promise;
        }
    }
    if (V.Now==Phase::Review && V.Helped)
    {
        const auto Ease=Beat(D,Friend ? 1.21f:.72f,Friend ? 2.26f:1.81f,3.35f,4.66f);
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
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    return Hotel::Expression(V,Friend,Hotel::Focus(V,Friend));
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
    // Пока сигнал не подтверждён, палец нависает в 1,5 мм от поверхности.
    // Сохраняем этот зазор при промахе и убираем руку при отказе.
    constexpr float Hover=.15f;
    if (V.Now==Phase::Night && V.Part()==2) return 1.1f-(1.1f-Hover)*PosadkaFace::Ramp(float(V.T),6.65f,7.19f);
    if (V.Now==Phase::Signal) return Hover;
    if (V.Now!=Phase::Support || V.Part()) return 0.f;
    if (!V.Helped) return Hover+(1.1f-Hover)*PosadkaFace::Ramp(float(V.T),0.f,.21f);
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
    const auto Target=Hotel::Focus(V,Friend);
    const auto F=Hotel::Expression(V,Friend,Target);
    const float K=Press(V,Friend),S=Friend ? -1.f:1.f;
    const float T=LocalTime(V),Rest=Sleep(V,Friend);
    const float Chest=Meet(V,Friend,.18f);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance;
    P.Shoulders=S*(.09f*(1.f-Chest)+.36f*Chest);
    P.Pitch=F.Pitch+.09f*K;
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
    Hotel::Watch(Target.Point,V,Friend,Rig,Bones);
    // Случайное двойное моргание не должно заслонять пробуждение.
    // Привязываем короткое повторное закрытие век к моменту узнавания.
    if (!Friend && V.Pick==1 && V.Now==Phase::Support)
    {
        const float D=float(V.T);
        const float Recover=V.Helped ? Beat(D,1.61f,1.68f,1.7f,1.86f):0.f;
        Layer.Closed=std::max(Recover,Layer.Closed*PosadkaFace::Ramp(D,3.53f,3.92f));
    }
    return std::max(Layer.Closed,Rest);
}
}
