// №64. Царёв и Утюг в кинобудке. Съёмка со стороны окна и прямые
// врезки на плоскость записи, без переворота оси между друзьями.
#pragma once
#include "PosadkaCinemaProps.h"
#include "PosadkaSuiteStage.h"

namespace PosadkaCinema
{
using PosadkaFirst::Shot;
// У пульта те же стулья и две посадочные отметки, что в №60.
inline PosadkaFirst::Mark Where(const Take&,bool Friend){return PosadkaSuite::Where({},Friend);}
namespace Acting
{
inline float Local(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline float Press(const Take& V,bool Friend)
{
    if (V.Now!=Phase::Play || V.Friend!=Friend) return 0.f;
    return PosadkaFace::Beat(float(V.T-V.Beat()),-1.13f,-.36f,.76f,1.18f);
}
inline float Meet(const Take& V,bool Friend,float Delay)
{
    const float T=float(V.T)-Delay;
    using PosadkaFace::Beat;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,Friend ? .31f:.03f,1.07f,1.63f,2.51f);
    case Phase::Found:return V.Friend ? 0.f:Beat(T,Friend ? .04f:.58f,1.67f,3.46f,4.52f);
    case Phase::Export:return Beat(T,.16f,1.16f,1.59f,2.48f)+Beat(T,4.53f,5.7f,6.12f,7.01f);
    default:return 0.f;
    }
}
inline float Read(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    if (V.Now==Phase::Entry) return Beat(T,2.57f,3.44f,4.29f,5.56f);
    if (V.Now==Phase::Found && V.Friend) return Beat(T,1.27f,2.39f,3.98f,4.61f);
    if (V.Now==Phase::Play && Friend==V.Friend)
        return Beat(T-float(V.Beat()),-1.11f,-.52f,.42f,.96f);
    return 0.f;
}
// Обе посадки сохраняют нейтральную ориентацию на экран в точках,
// где игрок может остановить или повторить просмотр. Каждое движение
// начинается из этой позы, независимо от того, какая дорожка была первой.
using Vec=PosadkaRig::Vec;
using Aim=PosadkaSuite::Hotel::Aim;
inline Aim Focus(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(V.T),S=Friend ? -1.f:1.f;
    const Vec Origin{20.f,-50.f*S,128.f};
    Aim A{.048f*S,.042f,{770.f,0.f,138.f}};
    const auto To=[&](Aim Goal,float W)
    {
        if (W<=0.f) return;
        if (W>=1.f) {A=Goal;return;}
        A.Turn+=(Goal.Turn-A.Turn)*W;
        A.Pitch+=(Goal.Pitch-A.Pitch)*W;
        // Смешиваем направления с поправкой на дистанцию. Прямая
        // интерполяция координат увела бы глаза с экрана на пульт
        // в последние несколько кадров. Взгляд чуть опережает голову.
        const float U=W+.52f*W*(1.f-W);
        const float D=std::sqrt((A.Point+Origin*(-1)).Size2());
        const float E=std::sqrt((Goal.Point+Origin*(-1)).Size2());
        A.Point=A.Point+(Goal.Point+A.Point*(-1))*(U*D/(U*D+(1.f-U)*E));
    };
    if (V.Now==Phase::Entry || (V.Now==Phase::Found && V.Friend))
    {
        const bool Disc=V.Now==Phase::Entry;
        const bool Near=Disc!=Friend;
        const float Side=Disc ? -1.f:1.f;
        const Vec Object=Disc ? Vec{54,-66,77}:Vec{55,65,75};
        // Перед врезкой клейма Утюг дочитывает нижнюю строку глазами.
        // Подбородок остаётся в крупном плане до склейки.
        const float Pitch=Near ? (Disc ? -.70f:-.56f):-.28f;
        To({Side*(Near ? .25f:.81f),Pitch,Object},Read(V,Friend,.08f));
    }
    if (V.Now==Phase::Play)
    {
        // Оператор следит за ползунком, напарник ведёт конверт или
        // отражение перстня. При заморозке взгляд удерживает улику.
        const auto P=V.Friend ? Emblem(V):Place(V,Packet);
        To({.052f*S+.001f*float(P.Y),.041f,{float(P.X),float(P.Y),float(P.Z)}},
            Beat(T,0.f,.68f,4.51f,4.8f));
        if (Friend==V.Friend)
        {
            const auto L=Lever(V,Friend);
            To({.27f*S,-.60f,{float(L.X),float(L.Y),float(L.Z+2.8)}},Read(V,Friend,.076f));
        }
    }
    To({.985f*S,-.01f,{10.6f,S*36.5f,128.5f}},Meet(V,Friend,.097f));
    return A;
}
}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const int I=V.Part();
    const double U=Ramp(Acting::Local(V),0.f,2.4f);
    const auto Close=[&](int Cut,bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{115.-16.*U,9.*S,122.+5.*U},{8.,47.*S,126.},43.,Cut};
    };
    const auto Two=[&](int Cut)
    {
        return Shot{{192.-12.*U,14.-16.*U,109.+9.*U},{5.,0.,120.},54.,Cut};
    };
    const auto Faders=[&](int Cut,double Y)
    {
        return Shot{{31.+3.*U,Y,155.-5.*U},{54.,Y,79.},52.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return Two(442);
        if (I==1) return {{45.,-62.,137.-9.*U},{56.,-65.6,77.},39.,443};
        return {{146.+31.*U,5.,112.+8.*U},{752.,0.,144.},60.,444};
    case Phase::Desk:
        if (V.Seen==3) return {{34.,0.,213.},{57.,0.,77.},59.,447};
        return Faders(V.Friend ? 446:445,V.Friend ? 25.:-25.);
    case Phase::Play:
        if (!V.Friend)
        {
            if (V.T<1.55) return Faders(448,-24.);
            const double Pan=Ramp(float(V.T),1.55f,4.8f);
            return {{385.+81.*Pan,-18.+59.*Pan,142.},{789.,17.*Pan,141.},50.,449};
        }
        if (!I) return {{259.+29.*U,-6.,137.},{750.,0.,137.},55.,450};
        {
            const auto P=Emblem(V);
            const double Zoom=Ramp(float(Tape(V)),2.4f,3.6f);
            return {{637.+45.*Zoom,P.Y-6.,P.Z+4.},{P.X,P.Y,P.Z},41.,451};
        }
    case Phase::Miss:return Close(452,!V.Friend);
    case Phase::Found:
        if (!V.Friend) return I ? Close(454,false):Close(453,true);
        if (!I) return Close(455,true);
        return {{43.+3.*U,65.,140.-9.*U},{55.,65.,75.},48.,456};
    case Phase::Export:
        if (!I) return Close(457,V.Pick==3);
        if (I==1) return V.Pick==3 ? Shot{{314.,0.,136.},{751.,0.,137.},57.,458}:Two(459);
        return V.Pick==3 ? Two(460):Close(461,true);
    default:return {{197.,0.,134.},{5.,0.,116.},53.,462};
    }
}

namespace Acting
{
inline PosadkaFace::Cue Expression(const Take& V,bool Friend,const Aim& A)
{
    using PosadkaFace::Beat;
    const float D=float(V.T),T=Local(V);
    const bool Talk=Speaking(V,Friend);
    const bool Shock=V.Now==Phase::Found || V.Now==Phase::Miss || V.Now==Phase::Export;
    // Не обрываем мимику, когда на плёнке кончается короткая реплика мэра.
    const float Line=V.Now!=Phase::Play && V.Audible() ?
        Beat(T,Talk ? .04f:.18f,Talk ? .41f:.65f,1.54f,2.31f):0.f;
    const float Nod=Talk ? Beat(T,.63f,.92f,1.06f,1.57f):
        Line*Beat(T,1.10f,1.40f,1.49f,1.96f);
    PosadkaFace::Cue F;
    F.Glance=A.Turn;
    F.Pitch=A.Pitch-(Talk ? .052f:.028f)*Nod;
    F.Squint=.13f*std::max(0.f,-A.Pitch)+.08f*Line;
    F.Brow=(Shock ? -.34f:-.13f)*Line+.17f*Nod;
    F.Tension=(Shock ? .38f:.20f)*Line+.14f*Meet(V,Friend,0.f);
    if (V.Now==Phase::Entry && V.Shared && V.Sale!=1)
        F.Smile=(Friend ? .12f:.19f)*Beat(D,.37f,.92f,1.34f,1.99f);
    if (V.Now==Phase::Play)
    {
        const float Breath=Beat(D,3.93f,4.19f,4.26f,4.76f);
        F.Pitch+=.04f*Breath;
        F.Brow+=.51f*Breath;
        F.Tension+=.28f*Breath;
    }
    if (V.Now==Phase::Found)
    {
        // Утюг отмечает деталь, Царёв узнаёт её с задержкой и
        // только потом отвечает. На второй дорожке переводит взгляд на клеймо.
        const float Catch=Friend ? Beat(D,.02f,.22f,.38f,.98f):Beat(D,.26f,.51f,.68f,1.28f);
        const float Think=Beat(D,1.25f,1.77f,2.28f,2.78f);
        F.Brow+=.58f*Catch-.18f*Think;
        F.Pitch+=.058f*Catch;
        F.Downturn+=.26f*Think;
        F.Squint+=.14f*Think;
        F.Tension+=.22f*Catch+.25f*Think;
    }
    if (V.Now==Phase::Miss || V.Now==Phase::Export)
    {
        const bool Doubt=V.Now==Phase::Miss || V.Pick!=3;
        const float Pause=Beat(D,.29f,.80f,1.28f,2.27f);
        F.Downturn+=(Doubt ? .32f:.09f)*Pause;
        F.Brow+=(Doubt ? -.17f:.31f)*Pause;
        F.Pitch-=(Doubt ? .069f:.02f)*Pause;
    }
    if (Talk)
    {
        PosadkaFace::Say(F,V.Say().Text,T-.046f,2.29f);
        F.Jaw*=Friend ? .58f:.72f;
        if (Friend && F.Round<0.f) F.Round*=.38f;
    }
    return F;
}
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    return Acting::Expression(V,Friend,Acting::Focus(V,Friend));
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Acting;
    const float T=Local(V),Clock=float(std::fmod(V.Clock,2512.));
    const float Touch=Press(V,Friend),S=Friend ? -1.f:1.f;
    const auto AimAt=Focus(V,Friend);
    const auto F=Expression(V,Friend,AimAt);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=F.Glance;
    P.Shoulders=.36f*P.Turn;
    P.Pitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaSuite::Sit(Bones,Friend);
    PosadkaFirst::Bow(Bones,.054f-.17f*P.Pitch+.137f*Touch);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto L=Lever(V,Friend);
    using PosadkaRig::Vec;
    const Vec Key=PosadkaFirst::Local(Where(V,Friend),{float(L.X),float(L.Y),float(L.Z)+2.8f});
    const float Speak=Speaking(V,Friend) ? PosadkaFace::Beat(T,.14f,.71f,1.06f,2.19f):0.f;
    // Рабочая рука поднимается от переднего края пульта. Вторая
    // опирается на дерево рядом с панелью, в 0,4 мм от столешницы.
    const Vec Rest{-S*(.182f-.025f*Speak),.746f+(Friend ? .043f:.057f)*Speak,.374f};
    const Vec Goal=Rest*(1.f-Touch)+Key*Touch+Vec{0,.37f*Touch*(1.f-Touch),0};
    PosadkaBenchHand::Hand(Friend,Bones,1.f,Goal,T,0.f,0.f);
    PosadkaBenchHand::Hand(!Friend,Bones,1.f,{S*.124f,.7404f,.403f},T,0.f,0.f);
    PosadkaSuite::Hotel::Watch(AimAt.Point,{},Friend,Rig,Bones);
    return Layer.Closed;
}

inline float Dimmer(const Take& V,int I)
{
    if (I<2)
    {
        if (V.Now==Phase::Entry && V.Part()==1) return .24f;
        if (V.Now==Phase::Desk || (V.Now==Phase::Play && !V.Friend && V.T<1.55) ||
            (V.Now==Phase::Found && V.Friend && V.Part()==1)) return .61f;
    }
    if (V.Now!=Phase::Play) return 1.f;
    const float T=float(Tape(V));
    const float Flicker=.034f*std::sin(24.7f*T)+.029f*std::sin(15.1f*T);
    if (I==0 || I==1) return 1.f+Flicker;
    if (I==5 || I==6) return 1.f+2.f*Flicker;
    if (I==7) return .19f+.64f*PosadkaFace::Beat(T,3.f,3.55f,3.64f,3.92f);
    return 1.f;
}
}
