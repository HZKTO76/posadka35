// №37. Ось Царёв — Каспер вдоль Y. Утюг за столиком, со стороны окна.
#pragma once
#include "PosadkaWarmRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaWarmActing.h"
#include "PosadkaWarmKeys.h"
#include "PosadkaDelivery.h"

namespace PosadkaWarm
{
inline constexpr PosadkaFirst::Mark Guest{0.f,146.f,0.f,-109.f};
inline PosadkaFirst::Mark Where(bool Friend)
{
    return Friend ? PosadkaFirst::Mark{94.f,-54.f,0.f,145.f}:PosadkaFirst::Mark{0.f,-117.f,0.f,109.f};
}
enum Piece {Kiosk,Bronze,Bill,Marked,Wrap,Tea,Refund,Mic,Fryer,Basket,Mobile,Flowers,Interior,Fob,Blade,Total};
// Обратный план в припаркованной Читырке. Корень водительского
// клипа на 24 см ниже таза. Все точки салона отсчитываем от него.
inline constexpr PosadkaFirst::Mark DriverSeat{0.f,0.f,47.f,0.f};
inline double Slide(const Take& V)
{
    if (V.Now!=Phase::Unbox) return 0.;
    const float T=float(V.T);
    return 12.*PosadkaFace::Beat(T,1.94f,2.63f,4.31f,4.95f);
}
inline PosadkaFirst::Shot ReelCamera(const Take& V)
{
    const double T=V.T;
    const double D=PosadkaFace::Ramp(float(T),0.f,3.2f);
    switch (V.Now)
    {
    case Phase::Greeting:return {{-31.,-44.,165.},{-2.,-105.,159.},76.,124};
    case Phase::Unbox:
        if (T<1.52) return {{-81.+7.*D,-37.,155.},{-9.,-111.,155.},54.,125};
        if (T<2.83) return {{-71.,-22.,168.},{-7.-.4*Slide(V),-3.,118.},54.,126};
        if (T<4.36) return {{-17.,-12.,156.},{84.,-51.,159.},45.,127};
        return {{-69.,-23.,163.},{-7.-.4*Slide(V),-3.,117.},54.,128};
    case Phase::Ponder:return {{-57.+4.*D,-17.-5.*D,158.},{-4.,-104.,158.},55.,129};
    case Phase::Vow:return {{-37.,-23.+6.*D,150.},{80.,-48.,154.},51.,130};
    case Phase::Call:
        if (T<.89) return {{-18.,-30.,125.},{-1.62,-30.,104.},41.,131};
        if (T<1.66) return {{-30.,-36.,151.},{70.,-49.,145.},55.,132};
        // Вставка от торца стойки. Оператор подхватывает движение
        // с небольшой задержкой, когда ключ отрывается от столешницы.
        {
            const float Rise=PosadkaFace::Ramp(float(T),2.10f,2.60f);
            const float Pan=PosadkaFace::Ramp(float(T),2.18f,3.18f);
            return {{-19.+14.*Pan,-52.-9.*Pan,136.+4.*Rise},
                    {13.+25.*Pan,-53.-10.*Pan,107.+11.*Rise-3.*Pan},56.,133};
        }
    case Phase::Squint:return {{53.-4.*D,-51.-4.*D,163.},{5.,-105.,165.},46.,134};
    case Phase::Edit:return {{-330.,-25.,163.},{5.,12.,134.},64.,135};
    case Phase::TakeOne:return {{-101.+4.*D,-48.,156.},{-12.,-109.,156.},45.,136};
    case Phase::Watch:
        // От пассажирской стойки. Неподвижный обод перед глазами,
        // долгая пауза после исчезновения сообщения.
        return {{88.-5.*D,24.-4.*D,134.},{-6.,5.,138.},55.-2.*D,137};
    default:return {{-330.,-25.,163.},{5.,12.,134.},64.,135};
    }
}
inline PosadkaFace::Cue Suspicion(const Take& V)
{
    using PosadkaFace::Beat;
    const float T=float(V.T);
    // Сообщение в чате уже исчезло. Сначала глаза уходят с дисплея,
    // затем подбородок чуть опускается и взгляд замирает на друге.
    const float Read=Beat(T,.12f,.46f,1.37f,1.67f);
    const float Side=Beat(T,1.49f,1.73f,3.86f,4.28f);
    const float Turn=Beat(T,1.60f,2.37f,3.84f,4.60f);
    const float Doubt=Beat(T,1.17f,1.71f,3.98f,4.54f);
    // Пока Царёв молчит, Утюг проверяет, не дрогнули ли губы друга,
    // и снова смотрит ему в глаза. Подбородок следует с задержкой.
    const float Check=Beat(T,2.55f,2.65f,2.84f,2.97f);
    const float Dip=Beat(T,2.66f,2.94f,3.01f,3.41f);
    const float Press=Beat(T,2.99f,3.33f,3.51f,4.11f);
    PosadkaFace::Cue F;
    // Пассажирское место справа (+Y в UE). Сначала саккада,
    // затем шея догоняет взгляд и глаза возвращаются ближе к центру.
    F.DriverYaw=18.f*Turn;
    F.DriverPitch=-6.f*Read-3.1f*Doubt-1.22f*Dip;
    F.Glance=.105f*Read+.46f*Side-.19f*Turn-.019f*Check;
    F.Pitch=-.27f*Read+.067f*Doubt-.081f*Check+.019f*Dip;
    F.Squint=.055f+.14f*Doubt+.105f*Press;
    F.Brow=.28f*Read-.54f*Doubt+.11f*Dip-.27f*Press;
    F.Tension=.22f+.44f*Doubt+.30f*Press;
    F.Downturn=.52f+.11f*Doubt+.14f*Press;
    return F;
}
inline bool Show(const Take& V,int I)
{
    if (V.Now==Phase::Watch) return I==Interior;
    if (V.Filming())
    {
        if (I==Flowers || I==Fob || I==Blade) return V.Now<=Phase::Call;
        return I==Kiosk || I==Mobile || I==Fryer || I==Basket;
    }
    const bool Done=V.Now==Phase::Read || V.Now==Phase::Review;
    if (I==Bill || I==Marked) return Done==(I==Marked);
    if (I==Refund || I==Mic) return V.Pick==(I==Refund ? 2:3);
    return I>=0 && I<=Mic;
}
inline PosadkaFirst::Shot Camera(const Take& V)
{
    if (V.Filming()) return ReelCamera(V);
    const double T=std::clamp(V.T/3.,0.,1.),D=T*T*(3.-2.*T);
    switch (V.Now)
    {
    case Phase::Arrival:
        if (V.T<1.15) return {{-452.+91.*D,-14.,176.},{0.,14.,134.},58.,111};
        return {{-118.+8.*D,-48.,156.},{-12.,-109.,158.},45.,112};
    case Phase::Debt:
        return {{-123.+8.*D,70.,153.},{-12.,129.,159.},49.,113};
    case Phase::Choose:
        return {{-344.+11.*D,6.,150.},{2.,14.,141.},62.,114};
    case Phase::Wait:
        if (V.Pick==1) return {{-50.+4.*D,-36.,134.},{-6.,-48.,109.},56.,115};
        if (V.Pick==2) return {{-28.,-25.+3.*D,136.},{-6.,-23.,103.},55.,116};
        return {{-28.+2.*D,-26.,119.},{-6.,-23.,104.1},51.,117};
    case Phase::Miss:
        return {{-56.,-25.,154.},{82.,-50.,160.},44.,118};
    case Phase::Reply:
        return {{-97.,73.-5.*D,159.},{-11.,130.,157.},52.,119};
    case Phase::Sketch:
        return {{-65.+3.*D,-13.+18.*D,119.},{3.,-3.,115.3},58.,120};
    case Phase::Read:
        if (V.T<1.45) return {{-29.,22.,134.},{-5.,21.,103.},55.,121};
        return {{-33.,-12.,153.},{82.,-50.,160.},44.,122};
    default:
        return {{-322.-95.*D,-28.,150.+26.*D},{4.,14.,134.},64.,123};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    if (V.Now==Phase::Watch && Friend) return Suspicion(V);
    if (V.Filming()) return Acting::Face(V,Friend);
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,12.));
    const bool Say=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Worry=V.Now==Phase::Miss || V.Now==Phase::Debt;
    const bool Look=V.Now==Phase::Wait || V.Now==Phase::Sketch;
    const float Shift=Beat(T,.06f,.19f,.84f,1.28f);
    PosadkaFace::Cue F;
    F.Glance=(Friend ? (V.Now==Phase::Read ? .34f:-.31f):-.15f)+.12f*Shift+
        .024f*std::sin(float(std::fmod(V.Clock,1100.))*3.f);
    F.Pitch=Look ? -.39f:V.Now==Phase::Read ? -.36f*Beat(T,0.f,.18f,.95f,1.48f):-.05f+.061f*Shift;
    F.Brow=(Worry ? -.62f:Look ? -.33f:Say ? .31f:.17f)*Shift;
    F.Squint=.09f+(Worry ? .37f:.11f)*Shift;
    F.Tension=Worry ? .77f:Look ? .48f:.17f;
    F.Smile=V.Now==Phase::Review || (V.Now==Phase::Reply && V.Pick==3) ?
        (Friend ? .39f:.31f)*Beat(T,.18f,.79f,1.35f,2.64f):0.f;
    if (Say) PosadkaFace::Say(F,V.Line(),T-.06f,2.55f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    if (V.Now==Phase::Watch && Friend)
    {
        const float Time=float(V.T);
        const auto Look=Suspicion(V);
        auto Driver=PosadkaDuoPose::State{}.Frame(Time,true,false);
        Gait.Sample(Time,0.f,0.f,0.f,0.f,0.f,0.f,Bones);
        PosadkaFace::DriverLook(Look,Bones);
        PosadkaFace::SeatEyes(Driver,Look,true,Time);
        // Фоновое моргание в 1,21 с заслоняло вопрос прямо перед удалением.
        Driver.Closed=PosadkaFace::Beat(Time,1.41f,1.48f,1.50f,1.59f);
        Driver.Gaze(Rig,Bones,0.f);
        return Driver.Closed;
    }
    if (V.Filming())
    {
        const float Blink=Acting::Pose(V,Friend,Gait,Rig,Bones);
        if (Friend && (V.Now==Phase::Call || V.Now==Phase::Squint))
        {
            const auto M=Where(true);
            const double Offset=V.Now==Phase::Squint ? Take::Duration(Phase::Call):0.;
            KeyMotion::Grip(Bones,float(Offset+V.T),M.Yaw,{M.X,M.Y,M.Z});
        }
        return Blink;
    }
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,1100.)),T=float(std::min(V.T,12.)),S=Friend ? 1.f:-1.f;
    const float Nod=PosadkaFace::Beat(T,.16f,.47f,.54f,.88f);
    const float Signal=PosadkaFace::Beat(T,.1f,.54f,1.14f,1.92f);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch-.084f*Nod;P.Turn=F.Glance*.88f;
    P.Lean+=S*.044f*Signal;P.Shoulders+=S*.1f*Signal;
    Layer.ShotEyes(F.Glance,F.Pitch);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.05f+.08f*std::max(0.f,-F.Pitch));
    using PosadkaReunion::Gesture::Reach;
    if (V.Now==Phase::Wait && (!Friend || V.Assist))
    {
        const float Tap=V.Assist ? Signal:PosadkaFace::Beat(T,.18f,.53f,.88f,1.19f)
            +(V.Pick==3 ? PosadkaFace::Beat(T,1.77f,2.16f,2.32f,2.56f):0.f);
        Reach(Bones,S,{.22f*S,1.23f,.46f},{.75f*S,.28f,.32f},{0,.82f,-.23f},Tap,.24f);
    }
    else if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        Reach(Bones,S,{.25f*S,1.28f,.36f},{.77f*S,.28f,.32f},{0,.82f,-.23f},Signal,.24f);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
