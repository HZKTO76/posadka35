// №79. Двое у изголовья. От общего плана к рукам, после двух
// касаний задерживаемся на Царёве. Субъективный план билета — с его стороны.
#pragma once
#include "PosadkaHaltPaper.h"
#include "PosadkaSilenceStage.h"
#include "PosadkaHaltExit.h"

namespace PosadkaHalt
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take& V,bool Friend)
{
    if (Friend) return {-7.f,21.f,0.f,-8.f};
    const double T=Exit::Time(V);
    if (T<0.) return Exit::Bed;
    const Exit::Path R(T);
    return R.At(R.N);
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline float Attend(const Take& V);
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double K=Ramp(LocalTime(V),0.f,float(Seconds));
    const int I=V.Part();
    const auto Close=[&](bool Friend,int Cut)
    {
        if (Friend) return Shot{{122.-5.*K,-11.+4.*K,136.+5.*K},{27.,18.,151.+6.*(1.-Attend(V))},46.,Cut};
        return Shot{{126.-5.*K,-7.+3.*K,139.+4.*K},{27.,-39.,151.+6.*(1.-Attend(V))},46.,Cut};
    };
    // Нажим ручки, шаг за порог, ладонь Антона. Смена плана
    // внутри паузы оставляет встречу с врачом за кадром.
    const auto Palm=[](double K0)
    {
        return Shot{{65.+K0*6.,10.,126.},{34.,-10.,105.},54.,724};
    };
    const auto Threshold=[&](bool Back)
    {
        const auto M=Where(V,false);
        const double K0=Ramp(float(M.X),235.f,354.f);
        // С дальней стороны койки виден и откос, и лицо на подходе.
        // Снимаем до поворота к постели, пока он не пересёк ось камеры.
        if (Back) return Shot{{8.,-169.,147.},{M.X,M.Y,145.-11.*K0},63.,1793};
        return Shot{{72.+14.*K0,-29.,140.},{M.X,40.,143.-9.*K0},62.,1792};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        // В кадре 2,39:1 оставляем место кистям у койки и головам обоих друзей.
        if (I==0) return {{195.-31.*K,-96.+22.*K,148.},{2.,-12.,123.},77.,715};
        if (I==1) return Close(true,716);
        return Close(false,717);
    case Phase::Lift:return {{142.,6.-21.*K,135.+8.*K},{32.,-23.,113.+6.*Pull(V)},67.,718};
    case Phase::Choice:return {{129.,-6.,147.},{7.,-8.,125.},61.,719};
    case Phase::Source:
        if (!I) return {{103.-3.*K,-52.,130.},{21.,-12.,114.},62.,720};
        if (I==1 && V.Pick==1)
        {
            const auto M=Where(V,false);
            // Оставить в кадре и ответ Утюга, и руку у постели.
            // Панорама за Царёвым только с переносом веса на первом шаге.
            const double W=Ramp(float(V.T),4.06f,5.92f);
            return {{171.+55.*W,-20.-54.*W,149.-25.*W},
                {M.X+13.-9.*W,M.Y+29.-26.*W,132.+10.*W},76.-2.*W,721};
        }
        if (I==1) return Close(false,721);
        if (V.Pick==1 && V.T>=8.52) return Threshold(false);
        if (V.Pick==1 && V.T>=7.76)
            return {{229.,-45.,121.},{282.,22.,101.},45.,1791};
        if (V.Pick==1) return {{117.,-51.+14.*K,117.},{21.,13.,144.},53.,722};
        return Close(true,723);
    case Phase::Listen:
        if (V.Pick!=1) return V.T<2.21 ? Palm(K):Close(false,725);
        if (V.T<.86) return Threshold(false);
        if (V.T<2.18) return Palm(K);
        if (V.T<3.64) return Threshold(true);
        if (V.T<2.21+Exit::More) return Palm(K);
        {
            const auto M=Where(V,false);
            const double W=1.-Ramp(float(V.T-Exit::More),2.21f,3.50f);
            return {{121.,-4.-117.*W,143.-19.*W},
                {M.X+34.-26.*W,M.Y+2.,153.7-19.*W},46.+21.*W,725};
        }
    case Phase::After:
        if (!I)
        {
            if (V.T+1.e-6<1.) return Close(V.Pick==3,726);
            const auto P=Pass(std::min(float(V.T),PaperRelease)).At;
            // Держимся чуть дальше кисти. В полёте останавливаем
            // камеру над постелью, не падаем вслед за бумагой.
            const double Lead=4.3*Ramp(float(V.T),1.78f,2.58f);
            return {{P.X-3.+Lead,P.Y-1.,P.Z+41.},{P.X-.4+Lead,P.Y,P.Z-1.},77.,1794};
        }
        if (I==1)
        {
            const auto T=Place(V,Ticket);
            return {{T.X-3.3,T.Y,T.Z+19.97-K},{T.X,T.Y,T.Z},58.,727};
        }
        return I==2 ? Close(true,728):Close(false,729);
    case Phase::Review:return {{158.+14.*K,33.,124.},{11.,-9.,131.},64.,730};
    default:return {{156.,15.,128.},{13.,-17.,116.},58.,730};
    }
}
inline float Attend(const Take& V)
{
    using PosadkaFace::Ramp;
    if (V.Now==Phase::Choice || V.Now==Phase::Source)
        return .20f+.35f*Ramp(float(V.Clock-V.ReturnAt),0.f,1.22f);
    return V.Now==Phase::Entry ? .28f+.72f*Ramp(float(V.T),.2f,6.f):
        V.Now==Phase::Lift ? 1.f-.45f*float(Pull(V)):V.Now==Phase::After ?
        .55f-.35f*Ramp(float(V.T),4.5f,9.f):V.Now==Phase::Review ? .20f:.55f;
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(V.T),A=LocalTime(V),Clock=float(V.Clock);
    const float S=Friend ? 1.f:-1.f;
    // Последняя реакция длится через склейку с планом 726.
    const float Pause=float(V.Pause());
    const float Ache=V.Now==Phase::Listen || V.Now==Phase::After ?
        Beat(V.Now==Phase::Listen ? T:T+Pause,.90f,1.55f,Pause+.15f,Pause+2.64f):0.f;
    const float Look=V.Now==Phase::After ? Beat(T,5.36f,6.68f,9.5f,11.64f):0.f;
    PosadkaFace::Cue F;
    F.Glance=-S*(.12f+.62f*Look)+.03f*std::sin(Clock*1.9f);
    F.Pitch=-.35f+.27f*Look+.17f*Attend(V)+.03f*std::sin(Clock*1.19f)-.052f*Ache;
    F.Squint=.17f+.18f*Ache+.08f*Attend(V);
    F.Tension=std::min(.99f,.67f+.14f*Attend(V)+.16f*Ache);
    if (Friend) F.Downturn=.78f+.15f*Ache+.055f*Attend(V);
    F.Brow=-.32f+.41f*Ache-.13f*Look-.19f*Attend(V);
    const double Elapsed=Exit::Time(V);
    if (Elapsed>=0.)
    {
        // На «Я за врачом» Царёв ищет взгляд друга. Утюг отвечает
        // коротким кивком, не выпуская ладони Антона.
        const float T0=float(Elapsed);
        if (Friend)
        {
            const float Answer=Beat(T0,3.26f,3.74f,4.44f,5.31f);
            F.Glance-=.76f*Answer;
            F.Pitch+=.39f*Answer-.15f*Beat(T0,3.79f,3.97f,4.01f,4.27f);
            F.Brow+=.23f*Beat(T0,3.30f,3.65f,3.78f,4.12f);
        }
        else
        {
            const float Lead=Beat(T0,3.02f,3.57f,3.99f,4.49f);
            F.Glance+=.76f*Lead-.43f*Beat(T0,4.38f,4.92f,5.59f,6.33f)
                +.43f*Beat(T0,9.57f,9.9f,10.32f,10.82f);
            F.Pitch+=.39f*Lead;
            F.Pitch+=.19f*Exit::Abroad(Elapsed)-.15f*Beat(T0,7.20f,7.64f,8.19f,8.70f);
            F.Tension+=.06f*Exit::Abroad(Elapsed);
        }
    }
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.075f,2.83f);
        F.Jaw=std::min(.42f,F.Jaw);
        F.Round*=.46f;
    }
    return F;
}
inline Site Contact(const Take& V)
{
    // Подушечки пальцев Антона встречают ладонь Утюга.
    const auto P=Place(V,Knuckle);
    const double A=Pitch(V,Knuckle)*std::numbers::pi/180.;
    return {P.X-2.895,P.Y+8.44*std::cos(A)+.57*std::sin(A),P.Z-8.44*std::sin(A)+.57};
}
// Плоскость ладони обращена вниз. Якорь ближе к основанию пальцев,
// чем к запястью. При подъёме следуем за плечом, не удлиняя кости руки.
inline void Cradle(float* Bones,bool Friend,PosadkaRig::Vec Target,float Weight,float Turn,const Exit::Door* Handle=nullptr,float ReachOut=0.f)
{
    using namespace PosadkaReunion::Gesture;
    const float S=Friend ? 1.f:-1.f;
    const int I=Friend ? 5:9;
    const Vec Shoulder{S*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const auto Base=Get(Bones,2).Point(Shoulder);
    auto Press=Axes::Aim({S*.145f,-.172f,.985f},{0.f,S,0.f});
    if (Handle)
    {
        // На выдержке Царёв стоит лицом по +X. Кисть и пальцы
        // сохраняют ориентацию в локальных осях бакелита.
        const auto Follow=[&](Vec P)
        {
            const auto Q=Handle->Follow({P.Z,-P.X,P.Y});
            return Vec{float(-Q.Y),float(Q.Z),float(Q.X)};
        };
        Press={Follow(Press.X),Follow(Press.Y),Follow(Press.Z)};
    }
    const auto Palm=Press.BlendFrom(Axes::Read(Get(Bones,I+2)),Turn);
    const Vec Anchor=Target+Press.Y*.09f+Press.X*(.022f*S);
    const auto Rest=Get(Bones,I+2).Point(Wrist);
    const Vec To=Rest*(1.f-Weight)+Anchor*Weight+Base*(-1.f);
    const auto Axis=To.Unit();
    // У койки опускаем локти вдоль корпуса. Широкий замах к рычагу
    // свёл бы рукава между двумя героями.
    const auto Pole=Vec{Handle ? S:-ReachOut,-.39f,-.75f};
    auto Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    // На подходе к рычагу сохраняем направление сгиба свободной руки.
    // Один только вес цели запястья не удерживает локоть на месте.
    if (Handle && Weight<1.f)
    {
        const auto Upper0=Get(Bones,I).Point(Elbow)+Base*(-1.f);
        const auto Axis0=(Rest+Base*(-1.f)).Unit();
        const auto Out=(Upper0+Axis0*(-Upper0.Dot(Axis0))).Unit();
        const auto Guide=Out*(1.f-Weight)+Bend*Weight;
        Bend=(Guide+Axis*(-Guide.Dot(Axis))).Unit();
    }
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Arm=Axes::Aim(Upper,Hinge).Put(Bones,I,Shoulder,Base);
    const float Loose=Handle ? 1.f-Turn:0.f;
    const auto Fore=Axes::Aim(Lower,Hinge*(.48f-.02f*Loose)+Palm.X*(.52f+.02f*Loose)).Put(Bones,I+1,Elbow,Arm.Point(Elbow));
    const auto Hand=Palm.Put(Bones,I+2,Wrist,Fore.Point(Wrist));
    const Vec Knuckle{S*.1783f,.723f,-.0027f},End{S*.1673f,.6914f,-.0081f},Thumb{S*.1463f,.7826f,.0413f};
    const auto Curl=[&](float K){return Axes::Aim(Palm.Y*(-1)+Palm.X*(-K*S),Palm.X);};
    const auto Mid=Curl(.23f-.14f*Loose).Put(Bones,I+3,Knuckle,Hand.Point(Knuckle));
    Curl(.57f-.35f*Loose).Put(Bones,Friend ? 21:22,End,Mid.Point(End));
    Curl(.26f*(1.f-Loose)).Put(Bones,Friend ? 23:24,Thumb,Hand.Point(Thumb));
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Ramp;
    using PosadkaReunion::Gesture::Reach;
    const float Clock=float(std::fmod(V.Clock,2512.)),T=float(V.T);
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.86f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.12f*F.Glance;
    const double Time=Friend ? -1.:Exit::Time(V);
    // У изголовья упереться в ноги. После промаха вместе с плечом
    // Антона снова опускаемся на согнутых коленях. До передачи
    // билета либо перед уходом возвращаемся к свободной стойке.
    const float Load=1.f-float(Pull(V));
    const float Support=V.Now>=Phase::After ? 0.f:Time>=0. ? 1.f-Ramp(float(Time),.12f,2.15f):
        V.Now==Phase::Listen ? 1.f-Ramp(T,1.82f,3.58f):1.f;
    const float Set=Support*(V.ReturnAt<0. ? 1.f:Ramp(float(V.Clock-V.ReturnAt),1.88f,3.42f));
    const float Shift=Friend ? 0.f:Set+PosadkaFace::Beat(float(Time),.12f,2.15f,3.46f,4.42f);
    const float Straighten=(.16f-.02f*Load)*Shift;
    P.Pitch-=Straighten;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    const float Away=Exit::Abroad(Time);
    const Exit::Path Trip(Time);
    PosadkaFirst::Bow(Bones,(.073f+.32f*Attend(V)-Straighten)*(1.f-.70f*Away));
    // Переводим вес на шаг без повторного подмешивания исходной стойки.
    const float Brace=Shift*(1.f-Away);
    // Перед нажимом перенести вес на правую ногу и дать локтю место
    // слева от куртки. Ладонь остаётся в координатах рычага, обе
    // подошвы следуют прежним отметкам. Вернуться до шага за порог.
    const float Open=PosadkaFace::Beat(float(Time),7.31f,7.91f,8.39f,9.06f);
    // У койки не сближать плечи, когда руки встречаются на билете.
    // На обратном пути закончить смену опоры вместе с последним шагом.
    const float Back=Friend ? (V.Now==Phase::After ? PosadkaFace::Beat(T,.14f,1.15f,3.28f,4.95f):0.f):
        Time<0. || Trip.Return ? (1.f-Brace)*(1.f-Away):
        (1.f-Brace)*(1.f-Ramp(float(Time),.02f,1.7f));
    const PosadkaRig::Vec Balance{.08f*(Brace-Open)+.03f*Load*Brace+(Friend ? -.075f:.106f)*Back,
        -.085f*Load*Brace-(Trip.Return ? .017f*Back:0.f),
        -(.045f+.055f*Load)*Brace-.035f*Open-(Friend ? .105f:.069f)*Back};
    if (Away+Brace+Back>0.f) Exit::Legs(Trip,Away+Brace+Back,Bones,Balance);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const bool Leaves=!Friend && V.Pick==1;
    const float Blend=Leaves && V.Now==Phase::After ? 0.f:
        Time>=3.00 ? 1.f-Ramp(float(Time),3.f,4.19f):V.Now==Phase::Entry ? Ramp(T,.30f,2.85f):
        V.Now==Phase::After ? 1.f-Ramp(T,1.10f,1.49f):V.Now==Phase::Review ? 0.f:
        Ramp(float(V.Clock-V.ReturnAt),.09f,1.78f);
    // В воздухе проходим середину дуги равномернее. Раскрываем ладонь
    // до спуска на плечо и в обратном порядке отпускаем перед выходом.
    // На передаче билета кисти уже ведёт отдельная траектория PaperPose.
    const bool Carry=V.Now!=Phase::After && Blend>0.f && Blend<1.f;
    const float Hold=Carry ? Blend+.65f*Blend*(1.f-Blend)*(1.f-2.f*Blend):Blend;
    const float Palm=Carry ? Ramp(Hold,0.f,.75f):Hold;
    auto Target=Friend ? Contact(V):Shoulder(V,47.,-16.,13.);
    if (Friend)
    {
        // Ладонь неподвижна до удара. В момент касания она чуть уступает.
        // В нижней точке двух касаний оставляем четверть миллиметра
        // для округления координат сетки в мире.
        Target.Z+=3.80+1.39*Pull(V)-1.045*Touch(V);
    }
    else
    {
        Target.Z+=9.33-.70*Pull(V);
    }
    auto Tip=PosadkaFirst::Local(Where(V,Friend),{float(Target.X),float(Target.Y),float(Target.Z)});
    if (Carry)
    {
        // Cradle умножает цель на Hold. Дуга поднимает её до 14,8 см
        // над прямой. Царёв обходит край своей куртки спереди, Утюг
        // оставляет сбоку место для правой кисти Царёва.
        Tip.Y+=Hold*(1.f-Hold);
        Tip.X-=(Friend ? .38f:.18f)*(1.f-Hold);
        if (!Friend) Tip.Z+=.18f*(1.f-Hold);
    }
    // Освободить рукав куртки до того, как ладонь пойдёт к бедру.
    const float Room=Friend ? 0.f:Shift+Back;
    const float ElbowGuide=Friend ? -.2f*Set*(1.f-Ramp(Hold,.64f,1.f)):(1.65f+.2f*Load)*Room-.62f*Back*(1.f-Ramp(Hold,.4f,1.f));
    Cradle(Bones,Friend,Tip,Hold,Palm,nullptr,ElbowGuide);
    const float S=Friend ? -1.f:1.f;
    Reach(Bones,S,{(.182f+.078f*Room)*S,1.06f,.24f},{.18f*S,-.62f,.77f},{1.f,.15f,.11f},.93f,-.48f);
    if (Friend && V.Now==Phase::After && T<5.85f)
    {
        // Опустить свободную правую кисть. Иначе она закрывает корешок
        // и пересекает принимающую руку в момент броска.
        const float Lower=PosadkaFace::Beat(T,.06f,1.28f,4.11f,5.85f);
        Reach(Bones,S,{S*.229f,.867f,.062f},{.14f*S,-.96f,.08f},{1.f,0.f,0.f},Lower,-.58f);
    }
    if (Palm<1.f)
        Reach(Bones,-S,{-(.215f+.115f*Room)*S,.862f+.038f*Room,.091f+.049f*Room},{-.14f*S,-.97f,.1f},{1.f,0.f,0.f},1.f-Palm,-.61f);
    if (Away>0.f)
    {
        // В косяке прижать локти к корпусу, укоротить мах.
        const float Narrow=Trip.Return ?
            Exit::Ease(Trip.N,.2,2.)*(1.f-Exit::Ease(Trip.N,9.,11.)):0.f;
        const float Wave=Trip.Moving()*(1.f-.68f*Narrow)*std::cos(float(Trip.N)*std::numbers::pi_v<float>);
        for (float Side:{-1.f,1.f})
        {
            const float Swing=Wave*Side;
            Reach(Bones,Side,{Side*(.32f-.036f*Narrow),.915f+.035f*Swing*Swing,.071f+.201f*Swing},
                {-.10f*Side,-.89f,.34f+.29f*Swing},{1.f,.11f*Side,.16f*Side},Away,-.51f);
        }
        const float Handle=Exit::Latch(Time);
        if (Handle>0.f)
        {
            // При отпускании скорость ладони ещё совпадает со створкой.
            // За 60 мс следование по дуге мягко затухает до возврата пружины.
            const double LetGo=Exit::ReleaseMs*.001;
            const double Tail=std::clamp(Time-LetGo,0.,.060);
            const Exit::Door D(std::min(Time,LetGo)+Tail*(1.-Tail/.120));
            const auto Axis=D.Axis(),Rest=D.Follow({-10.,9.,4.5});
            const auto At=PosadkaFirst::Local(Where(V,false),
                {float(Axis.X+Rest.X),float(Axis.Y+Rest.Y),float(Axis.Z+Rest.Z)});
            Cradle(Bones,true,At,Handle,Handle,&D);
        }
    }
    PaperPose(V,Friend,Where(V,Friend),Bones);
    Layer.Clock=0.f;Layer.EyeYaw=.21f*F.Glance;Layer.EyePitch=.17f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
