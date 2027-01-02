// №33 «Выезд до полудня». Коридор у стойки «Старлета», +Y к чёрному ходу.
// Площадка и камеры в см UE. Поза и опоры P35H в локальных метрах.
#pragma once
#include "PosadkaCheckoutRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaStepsPose.h"
#include "PosadkaCrouch.h"

namespace PosadkaCheckout
{
namespace Action
{
// Первым на шум оборачивается Царёв, на выход первым уходит Утюг.
// При развороте переносим центр вокруг опорной ноги, затем за два
// неполных шага уходим за правый край кадра. Фаза зависит от пути.
struct Move
{
    float Startle=0,Shield=0,Duck=0,Look=0,Point=0,Pivot=0,Walk=0,Run=0,Cm=0;
    float Eyes=0,Chest=0,Accent=0;
    Move(const Take& V,bool Friend)
    {
        using PosadkaFace::Beat;
        using PosadkaFace::Ramp;
        const float T=float(std::min(V.T,12.));
        const float R=T-(Friend ? .052f:0.f);
        switch (V.Now)
        {
        case Phase::Alarm:
            Startle=.84f*Beat(R,.84f,.91f,.96f,1.29f)+Beat(R,1.405f,1.471f,1.53f,1.90f);
            Duck=.72f*Ramp(R,.87f,1.23f)+.28f*Ramp(R,1.42f,1.67f)-.58f*Ramp(R,1.82f,2.50f);
            Shield=Beat(R,.94f,1.32f,1.69f,2.42f);
            Look=Beat(R,.15f,.33f,.47f,.81f);
            break;
        case Phase::Shutter:
            Duck=.42f-.22f*Ramp(T,.15f,.96f);
            break;
        case Phase::Impact:
            Startle=Beat(R,0,.069f,.15f,.53f);
            Shield=Beat(R,0,.28f,.44f,.92f);
            Duck=.20f+.52f*Beat(R,0,.24f,.44f,1.17f)+.22f*Ramp(R,.48f,1.25f);
            break;
        case Phase::Decide:
        {
            Duck=.2f-.16f*Ramp(R,0,.85f);
            // «Брат, а Данк?» Утюг ищет глаза Царёва. Тот отвечает
            // взглядом с задержкой. Шея опережает плечи, глаза — шею.
            const float D=T-(Friend ? 0.f:.105f);
            Eyes=Beat(D,.08f,.23f,1.84f,2.12f);
            Look=Beat(D,.16f,.61f,1.91f,2.36f);
            Chest=Beat(D,.23f,.69f,1.98f,2.43f);
            Accent=Friend ? Beat(T,.56f,.74f,.80f,1.07f):Beat(T,1.21f,1.42f,1.48f,1.78f);
            break;
        }
        case Phase::Signal:
            Point=Friend ? 0.f:Beat(T,.04f,.44f,.73f,float(V.Cue()-.22));
            Look=Beat(T,.02f,.31f,.68f,1.04f);
            break;
        case Phase::Miss: Look=Beat(R,.07f,.47f,.9f,1.53f);break;
        case Phase::Clear:
        {
            const float Go=T-(Friend ? 0.f:.21f);
            Pivot=Ramp(Go,.08f,.42f);
            Look=Beat(Go,-.05f,.10f,.17f,.48f);
            const float U=std::clamp((Go-.30f)/.72f,0.f,1.f);
            Walk=Ramp(U,0,.24f)*(1.f-Ramp(U,.79f,1.f));
            Run=.38f*Walk;
            Cm=84.f*U*U*(3.f-2.f*U);
            break;
        }
        default:break;
        }
    }
};
}

inline PosadkaFirst::Mark Where(const Take& V,bool Friend)
{
    const Action::Move M(V,Friend);
    const float Yaw=Friend ? 188.f:172.f;
    const float Angle=Yaw+(90.f-Yaw)*M.Pivot;
    constexpr float Rad=.01745329252f;
    return {(Friend ? -112.f:-94.f)+9.5f*(std::sin(Yaw*Rad)-std::sin(Angle*Rad)),
            (Friend ? 42.f:-42.f)+9.5f*(std::cos(Angle*Rad)-std::cos(Yaw*Rad))+M.Cm,0.f,Angle};
}

inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double T=V.T;
    switch (V.Now)
    {
    case Phase::Alarm:
    {
        // Машина снаружи на миг освещает обоих. С ударом стекла
        // оператор садится вместе с ними, затем видит вход с их стороны.
        const auto Kick=[&](double Start)
        {
            const double D=std::max(0.,T-Start);
            return std::sin(38.*D)*std::exp(-9.*D);
        };
        const double R=Smooth(T/1.93),D=Smooth((T-.93)/.43),K=Kick(.86)+1.3*Kick(1.42);
        if (T<2.) return {{-200.+6.*R,-5.+6.*R,152.-27.*D+K},{-107.,2.+K,153.-30.*D+1.5*K},80.,71};
        return {{-36.,-10.+4.*Smooth((T-2.)/.6),165.},{-218.,-6.,140.},74.,72};
    }
    case Phase::Shutter:
        return {{-36.,-6.,165.},{-218.,-6.,140.-59.*V.Closed()},74.,72};
    case Phase::Impact:
        return {{-181.,-7.,136.},{-102.,-38.,152.-21.*PosadkaFace::Beat(float(T),.06f,.32f,.52f,1.21f)},57.,73};
    case Phase::Decide:
        if (T<.55) return {{-72.,-7.,151.-8.*Smooth(T/.55)},{-5.,0.,121.},80.,74};
        return {{-185.,-38.+16.*Smooth((T-.55)/1.49),156.},{-108.,34.,157.},50.,75};
    case Phase::Signal:
        return {{-192.,-6.+11.*Smooth(T/1.39),148.},{-94.,-38.,153.},59.,76};
    case Phase::Miss:
        return {{-194.,-11.,147.},{-114.,39.,155.},53.,77};
    case Phase::Clear:
        if (T<1.02) return {{-193.,169.-24.*Smooth(T/1.02),152.},{-107.,19.+85.*Smooth((T-.26)/.76),153.},81.,78};
        return {{-155.,-94.,137.},{-202.,-120.,125.},48.,79};
    default:
        return {{-200.,-5.,152.},{-107.,2.,153.},80.,71};
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    const Action::Move M(V,Friend);
    const float Sign=Friend ? 1.f:-1.f;
    const float T=float(std::min(V.T,12.));
    const bool Speaking=V.FriendSpeaks()==Friend;
    const float Gate=V.Now==Phase::Shutter ? float(V.Closed()):0.f;
    PosadkaFace::Cue C;
    C.Tension=std::min(1.f,(Friend ? .79f:.41f)+
        (Friend && V.Now==Phase::Alarm ? .19f*(1.f-M.Duck):0.f)+.27f*M.Startle+.19f*M.Duck+.10f*M.Walk+
        (V.Now==Phase::Decide ? .13f*M.Look:0.f));
    C.Brow=(Friend ? -.56f:-.41f)-.32f*M.Duck+.45f*M.Startle+(Speaking ? .25f:-.12f)*M.Look;
    C.Squint=.13f+.62f*M.Startle+.16f*M.Shield+.059f*M.Duck;
    const float Scan=.035f*std::sin(float(std::fmod(V.Clock,2512.))*2.6f);
    C.Glance=Sign*(.08f+.30f*M.Look-.07f*M.Startle)+Scan;
    C.Pitch=-.045f-.16f*M.Startle-.13f*M.Duck+.04f*M.Look-.29f*Gate;
    if (V.Now==Phase::Decide)
    {
        C.Brow+=(Friend ? .26f:-.12f)*M.Accent;
        const float Fix=(Friend ? .358f:-.289f)+.014f*std::sin(5.f*T);
        C.Glance=(Sign*.08f+Scan)*(1.f-M.Eyes)+Fix*M.Eyes;
        C.Pitch+=((Friend ? .009f:.056f)+(Friend ? .046f:-.062f)*M.Accent)*M.Look;
    }
    if (Speaking && *V.Line())
    {
        const bool Long=V.Now==Phase::Alarm || V.Now==Phase::Decide || V.Now==Phase::Clear;
        PosadkaFace::Say(C,V.Line(),T-.035f,Long ? 1.92f:.96f);
    }
    return C;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const auto C=Face(V,Friend);
    const Action::Move M(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.)),Sign=Friend ? 1.f:-1.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const float Bend=.07f+.42f*M.Duck+.044f*M.Startle+.12f*M.Walk;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Pitch=C.Pitch+.34f*Bend;
    P.Turn=Sign*(.43f*M.Look-.11f*M.Startle);
    P.Lean+=Sign*(.067f*M.Shield+.020f*M.Look);
    P.Shoulders=Sign*(.18f*M.Look-.14f*M.Shield)+.18f*M.Point;
    Layer.EyeYaw=C.Glance;
    Layer.EyePitch=C.Pitch;
    if (V.Now==Phase::Decide)
    {
        // В плане 75 актёры стоят уступом. До линии глаз партнёра
        // Утюгу нужно развернуться на ~96°, Царёву — только на ~68°.
        P.Turn=(Friend ? .90f:-.60f)*M.Look;
        P.Shoulders=(Friend ? .42f:-.30f)*M.Chest;
    }
    const float Stride=M.Cm/PosadkaGait::Library::StrideCm(.38f);
    Gait.Sample(Clock,Stride,M.Walk,M.Run,0.f,0.f,2.f,Bones,&P);
    PosadkaCrouch::Lower(Bones,Friend,M.Duck,.227f,.134f);
    PosadkaFooting::Align(Rig,Bones,M.Run,0,0);
    PosadkaFirst::Bow(Bones,Bend);
    using PosadkaReunion::Gesture::Reach;
    if (M.Shield>0)
    {
        // Одно предплечье прикрывает висок. Второй рукой балансируем
        // перед грудью, не вытягивая локоть дальше длины предплечья.
        Reach(Bones,Sign,{.128f*Sign,1.596f,.235f},{-.84f*Sign,.31f,.19f},
            {0,.02f,.94f},M.Shield,.45f);
        Reach(Bones,-Sign,{-.196f*Sign,1.204f,.318f},{.49f*Sign,.21f,.68f},
            {0,.84f,-.21f},M.Shield,.37f);
    }
    if (M.Point>0)
        Reach(Bones,-1,{-.32f,1.33f,.43f},{-.90f,.17f,.39f},{0,.93f,-.20f},M.Point,.16f);
    if (V.Now==Phase::Decide && M.Look>0.f)
    {
        // Кивок не уводит глаза с лица собеседника на пол. Учитываем
        // фактический наклон головы после дыхания P35G и наклона от пояса.
        const auto Head=PosadkaFirst::Get(Bones,4);
        const auto Aim=Head.Rotate({-std::sin(C.Glance),0,std::cos(C.Glance)});
        Layer.EyePitch+=(-std::atan2(Aim.Y,Head.M[5])-C.Pitch)*M.Look;
    }
    // При встрече глаз приглушаем случайные саккады, при ожидании
    // выбора возвращаем их. Моргание живёт по прежним часам.
    if (M.Eyes>0.f && M.Eyes<1.f)
    {
        float Idle[27*12]{};
        Layer.Gaze(Rig,Idle,2.f);
        Layer.Clock=0.f;
        Layer.Gaze(Rig,Bones,2.f);
        PosadkaReunion::Gesture::BlendEyes(Rig,Idle,Bones,M.Eyes);
    }
    else
    {
        if (M.Eyes==1.f) Layer.Clock=0.f;
        Layer.Gaze(Rig,Bones,2.f);
    }
    return std::max(Layer.Closed,.71f*M.Startle);
}
}
