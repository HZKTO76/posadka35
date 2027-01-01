// №89. Между грузом и водой монтажная склейка на треске досок.
// Во всех фазах после сигнала камера остаётся с одной стороны линии броска.
#pragma once
#include "PosadkaLandingProps.h"
#include "PosadkaCrouch.h"
#include "PosadkaPassenger.h"
#include "PosadkaBenchHand.h"

namespace PosadkaLanding
{
using PosadkaFirst::Mark;

inline Mark Where(const Take& V,bool Friend)
{
    const double T=Rescue(V);
    if (!Friend) return {-44.f,-55.f,0.f,float((V.Pick==2 ? 23.:55.)*Blend(T,7.96,9.48))};
    const double A=Approach(V);
    return {float(-1120.+Progress(V)*100.+175.*A),float(12.+77.*A),0.f,
        float(12.*Blend(Steps(V),660.,750.)+8.*A)};
}
inline float Duck(const Take& V,bool Friend)
{
    const double T=Rescue(V);
    if (Friend)
        return V.Pick==1 ? 0.f:float(.87*Blend(T,8.68,10.1));
    return SavesMan(V) ? float(.92*Blend(T,7.91,9.21)):0.f;
}
// P35G проходит 159 см за цикл при полном весе. Амплитуду короткого шага
// выбираем один раз для отрезка: деление текущей координаты на мгновенный
// вес давало бы скачки фазы в момент торможения. Вход и выход — по скорости.
struct Footfall
{
    float Cycle=0,Weight=0;

    explicit Footfall(const Take& V)
    {
        const double Length=PosadkaGait::Library::StrideCm(0.f)*.01;
        if (V.Now==Phase::Trail)
        {
            // Назад идём в обратной фазе. Перед жёсткой остановкой на границе
            // управления ноги уже сходятся, даже если кнопку не отпустили.
            Cycle=float(.10+Progress(V)/Length); // пятка опускается при фазе 0,1
            const double End=std::min(V.Metres,Reach-V.Metres);
            // AtCargo разрешает осмотр уже при 0,25 м/с. Не сбрасываем
            // остаток шага одним кадром при переходе в Found.
            const double Rest=.25*Blend(std::abs(V.Metres-Cargo),Margin+.25,Margin);
            Weight=float(Blend(std::abs(V.Speed),Rest,Walk)*Blend(End,0.,.32));
        }
        else if (V.Now==Phase::Found || V.Now==Phase::Distress)
        {
            // Подстройка к ящику (до 65 см) за один шаг, по диагонали к
            // спасательному кругу — за три. На паузе опорная нога под тазом.
            const bool Align=V.Now==Phase::Found;
            const double Span=Align ? Cargo-V.AtStop:std::hypot(1.75,.77);
            const double Count=Align ? .5:1.5;
            const double U=std::clamp(Align ? V.T/.7:(V.T-.2)/(2.87-.2),0.,1.);
            const double Travel=Align ? Progress(V)-V.AtStop:Span*Approach(V);
            if (std::abs(Span)<1.e-6) return;
            Cycle=float(.31+Count*Travel/std::abs(Span));
            // При доводке на несколько сантиметров часть пути выбираем
            // переносом веса. Полный мах нужен только на длинном шаге.
            const double Swing=.64+.36*Blend(std::abs(Span),.10,.40);
            const double ReachWeight=std::min(1.,std::abs(Span)/(Count*Length));
            Weight=float(Swing*ReachWeight*Blend(4.*U*(1.-U),0.,.55));
        }
    }
};
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    const double T=Rescue(V);
    const float Talk=Speaking(V,Friend) ? PosadkaFace::Beat(Slot(V),.03f,.47f,1.72f,2.73f):0.f;
    const float Crack=V.Now==Phase::Found ? PosadkaFace::Beat(float(V.T),5.34f,5.5f,6.03f,6.84f):0.f;
    const float Strain=float(Window(T,.19,.47,7.84,9.23));
    const float ReleaseT=float(Blend(T,9.85,12.38));
    const float Relief=V.Pick==3 ? ReleaseT:.24f*ReleaseT;
    const float Look=V.Now==Phase::Entry ? PosadkaFace::Beat(float(V.T),.73f,1.31f,2.21f,3.03f):
        V.Now==Phase::Distress ? PosadkaFace::Beat(float(V.T),4.89f,5.73f,6.67f,7.93f):0.f;
    PosadkaFace::Cue F;
    F.Glance=Friend ? .35f-.84f*Look-.61f*float(Approach(V))+.28f*ReleaseT:
        .17f+.48f*Look+.38f*float(V.Pick==2)-.17f*Strain;
    F.Pitch=(Friend ? -.38f:-.29f)+.22f*Duck(V,Friend)+.36f*Crack+.039f*std::sin(float(V.Clock)*2.81f);
    F.Pitch+=.32f*float(Window(T,.38,.61,.89,1.37))-.24f*float(Window(T,5.8,7.58,9.7,10.43));
    F.Tension=.51f+.26f*Talk+.18f*Strain+.21f*Crack-.41f*Relief;
    F.Squint=.15f+.32f*Strain+.42f*Crack+.083f*Talk;
    F.Brow=-.23f+.91f*Crack-.34f*Talk-.14f*Strain+.29f*Relief;
    F.Downturn=.32f+.31f*Strain+(V.Pick==3 ? -.22f:.45f)*ReleaseT;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,Slot(V)-.069f,2.81f);
        F.Round=std::max(0.f,F.Round);
        F.Jaw=std::min(.87f,F.Jaw+.082f*Talk);
    }
    if (Friend && V.Pick==3 && V.Signal==3)
    {
        const float W=float(Window(T,1.68,1.74,1.84,1.96)+Window(T,2.17,2.24,2.31,2.49));
        F.Round+=.89f*W;F.Jaw+=.082f*W;
    }
    return F;
}

namespace Acting
{
inline void Wrist(float* Bones,Mark A,bool Left,Point W,PosadkaRig::Vec Fingers,float K)
{
    using namespace PosadkaReunion::Gesture;
    if (K<=0.f) return;
    const auto Spine=Get(Bones,2);
    const auto Ax=Axes::Read(Spine);
    const auto Local=[&](Vec P)->Vec{return {P.Dot(Ax.X),P.Dot(Ax.Y),P.Dot(Ax.Z)};};
    const auto Q=PosadkaFirst::Local(A,{float(W.X),float(W.Y),float(W.Z)});
    PosadkaReunion::Gesture::Reach(Bones,Left ? 1.f:-1.f,Local(Q+Spine.Point({})*(-1)),Local(Fingers),Local({0.f,-1.f,.21f}),K,-.48f);
}
inline void Follow(const Take& V,float* Bones)
{
    const auto At=Where(V,true);
    const double T=Rescue(V);
    const double Radio=V.Now==Phase::Found ? Window(V.T,.15,.72,1.98,2.88)+Blend(V.T,8.53,9.61):
        V.Now==Phase::Signal ? 1.:V.Now==Phase::Distress ? 1.-Blend(V.T,.04,.65):0.;
    // Гарнитура на левом ухе, правая указывает на груз.
    Wrist(Bones,At,true,{At.X+15.,At.Y-17.,145.},{-.18f,.97f,-.33f},float(Radio));
    const double Pointing=V.Now==Phase::Entry ? Window(V.T,3.48,4.22,5.66,7.31):
        V.Now==Phase::Found ? Window(V.T,.27,.84,2.24,2.98):0.;
    Wrist(Bones,At,false,{At.X+47.,At.Y+36.,128.},{-.23f,-.31f,.89f},float(Pointing));
    const float W=Duck(V,true);
    if (W>0.f)
    {
        Wrist(Bones,At,true,{-176.,77.,61.},{-.2f,-.7f,.57f},W);
        // Кисть под подбородком, кончики пальцев перед мочкой носа.
        Wrist(Bones,At,false,{-161.,126.,63.},{-.04f,.31f,1.f},float(Blend(T,8.84,10.31)));
    }
    if (V.Pick==1)
        Wrist(Bones,At,false,{-162.,113.,102.},{.19f,.43f,.84f},float(Blend(T,10.6,11.64)));
}
inline Point CastHand(const Take& V)
{
    const double T=Rescue(V);
    if (T<=Release) return Mount({Hoop(V),0.,Tilt(V)},{-29.,0.,6.68});
    const double Through=Blend(T,Release,.72),Retract=Blend(T,.81,1.56);
    const double Pull=Window(T,2.44,2.84,7.14,7.68);
    const auto Q=Mount({{30.,-25.,117.},0.,6.},{-29.,0.,6.68});
    const auto Reach=Lerp(Q,{13.,-28.,133.},Through);
    return Lerp(Reach,{-9.+14.*Pull*std::cos(5.3*T),-48.,105.+4.*Pull*std::sin(5.3*T)},Retract);
}
inline void Cast(const Take& V,float* Bones)
{
    const auto A=Where(V,false);
    const double T=Rescue(V);
    const auto Touch=[&](bool Left,Point Goal)
    {
        const auto Target=PosadkaFirst::Local(A,{float(Goal.X),float(Goal.Y),float(Goal.Z)});
        PosadkaBenchHand::Hand(Left,Bones,1.f,Target,float(T),0.f,0.f);
    };
    Touch(true,LeftHand(V));Touch(false,CastHand(V));
    if (SavesMan(V))
    {
        const auto Man=Captain(V);
        const auto U=Blend(T,8.41,10.89);
        const Point Hand=Lerp({-9.,-33.,62.},{Man.P.X-3.,-21.,40.},U);
        Wrist(Bones,A,false,Hand,{-.17f,-.48f,.83f},float(Blend(T,7.91,9.26)));
        Wrist(Bones,A,true,{-16.,-54.,49.},{.11f,-.79f,.42f},float(Blend(T,7.82,9.04)));
    }
    else
    {
        const auto U=float(Blend(T,7.56,8.61));
        Wrist(Bones,A,true,{-14.,-72.,104.},{-.2f,-.68f,.72f},U);
        Wrist(Bones,A,false,{-22.,-16.,105.},{.15f,-.59f,.69f},U);
    }
}
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    const auto F=Face(V,Friend);
    const double T=Rescue(V);
    const float W=Duck(V,Friend);
    const Footfall Step(V);
    const float Pull=Friend ? 0.f:float(Window(T,2.38,2.76,7.35,7.82)*std::sin(T*5.3));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance*.82f;P.Pitch=F.Pitch+.42f*W;
    P.Shoulders=.21f*F.Glance+.084f*Pull;P.ArmSwing=.1f;
    Gait.Sample(Clock,Step.Cycle,Friend ? Step.Weight:0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaCrouch::Lower(Bones,Friend,W,.51f,.337f);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const float Throw=Friend ? 0.f:float(-.12*Window(T,0.,.16,.24,.48)+.19*Window(T,.26,.5,.74,1.46));
    PosadkaFirst::Bow(Bones,.061f+.65f*W+Throw-.086f*Pull);
    if (Friend) Acting::Follow(V,Bones);else Acting::Cast(V,Bones);
    Layer.Clock=0.f;
    Layer.EyeYaw=.37f*F.Glance;Layer.EyePitch=.39f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}

template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,8>{{
        {{-1095.,-129.,319.},1.f,.64f,.37f,2980.f,710.f,false},
        {{-552.,183.,279.},.57f,.78f,1.f,2350.f,703.f,false},
        {{-261.,-145.,243.},1.f,.66f,.35f,2180.f,551.f,false},
        {{71.,-86.,244.},.57f,.74f,1.f,1860.f,642.f,false},
        {{344.,-188.,192.},1.f,.59f,.27f,2133.f,542.f,false},
        {{234.,243.,175.},.57f,.78f,1.f,1780.f,562.f,false},
        {{2199.,-432.,462.},.46f,.63f,1.f,20500.f,5831.f,false},
        {{43.,137.,131.},1.f,.79f,.47f,1146.f,416.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==7)
    {
        const double Light=V.Pick==3 && V.Signal==2 ? Blend(Rescue(V),3.45,4.03):0.;
        return float(.11+.89*Light);
    }
    if (I==5 && V.Now==Phase::Found) return float(1.-.83*Window(V.T,5.41,5.53,5.74,6.45));
    return I==4 ? float(.93+.07*std::sin(4.*V.Clock)):1.f;
}

inline Shot Camera(const Take& V)
{
    const int I=V.Part();
    const double A=Blend(Slot(V),0.,3.),T=Rescue(V);
    const auto U=Where(V,true),H=Where(V,false);
    const auto D=Path(V);
    const auto Sailor=Captain(V);
    const auto Portrait=[&](bool Friend,int Cut)
    {
        const auto P=Friend ? U:H;
        const double Z=162.-65.*Duck(V,Friend);
        return Shot{{P.X+104.-8.*A,P.Y-52.,Z-1.},{P.X+10.,P.Y,Z},53.,Cut};
    };
    const auto Dog=[&](int Cut)
    {
        return Shot{{D.At.X-128.+8.*A,D.At.Y-102.,33.},{D.At.X-30.,D.At.Y,-12.},52.,Cut};
    };
    const auto Both=[&](int Cut)
    {
        return Shot{{67.+18.*A,-353.,166.},{391.,31.,-11.},61.,Cut};
    };
    const auto RescueView=[&](int Cut)
    {
        return Shot{{243.,-339.+24.*A,230.},{-109.,29.,40.},61.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (I==0) return {{-782.-38.*A,-361.,167.},{-1032.,48.,91.},62.,910};
        if (I==1) return Portrait(true,911);
        return {{D.At.X+119.-13.*A,7.,76.},{D.At.X+33.,78.,69.},56.,912};
    case Phase::Trail:
        return {{U.X-147.,-341.,161.},{U.X+96.,33.,86.},72.,913};
    case Phase::Found:
        if (!I) return {{-251.+34.*A,-303.,111.},{-236.,71.,88.},68.,914};
        if (I==1) return Portrait(true,915);
        return I==2 ? Dog(916):Portrait(true,917);
    case Phase::Signal:return {{31.,-364.,267.},{75.,71.,45.},88.,918};
    case Phase::Distress:
        if (!I) return Portrait(false,919);
        if (I==1) return Both(920);
        return Portrait(true,921);
    case Phase::Choice:return Both(922);
    case Phase::Aim:return {{-193.,-512.,213.},{145.,31.,49.},69.,923};
    case Phase::Pull:
        if (!I)
        {
            if (T<1.67) return {{159.,-631.,271.},{183.,14.,65.},67.,924};
            if (V.Pick==2) return Dog(925);
            return {{324.,-152.,48.},{431.,-47.,-15.},54.,926};
        }
        if (I==1)
        {
            if (V.Pick==2 || (V.Pick==3 && T>4.16)) return Dog(927);
            return {{Sailor.P.X-124.,-207.,39.},{Sailor.P.X-29.,-43.,-17.},58.,928};
        }
        if (I==2) return V.Pick==2 ? Shot{{106.,-156.,134.},{147.,118.,-11.},59.,929}:
            Shot{{127.,-334.,164.},{68.,-4.,19.},72.,930};
        if (I==3)
        {
            if (V.Pick==2) return {{-142.,-46.,102.},{D.At.X-32.,121.,49.},72.,931};
            return {{121.-43.*A,-153.,132.},{-19.,-18.,56.},74.,932};
        }
        if (V.Pick==1) return {{-28.,-10.,161.},{-166.,100.,126.},72.,933};
        if (V.Pick==2) return {{97.-8.*A,-4.,78.},{-63.,124.,56.},69.,934};
        return {{-176.,-61.+13.*A,85.},{-148.,114.,76.},65.,935};
    case Phase::Review:return RescueView(936);
    default:return {};
    }
}
}
