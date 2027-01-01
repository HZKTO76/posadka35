// Пешие герои. Положение и углы компонента в см и градусах UE.
// Время шага задаёт пройденная дуга, включая торможение о препятствия.
#pragma once
#include "PosadkaGait.h"

namespace PosadkaLocomotion
{
struct Root
{
    double X=0,Y=0,Z=0,Yaw=0;
};

inline float Smooth(float T)
{
    T=std::clamp(T,0.f,1.f);
    return T*T*(3.f-2.f*T);
}

enum class Mode { Rest, Start, Walk, Run, Brake, Pivot, Flight, Land };

struct State
{
    Root At;
    Mode Current=Mode::Rest;
    float Phase=0,Move=0,Run=0,Air=0,Speed=0,Turn=0,Lean=0,Pitch=0,Landing=0;
    float Amplitude=1,StepWeight=1;
    float Dt=0,Distance=0,YawStep=0,Still=0;
    bool Tracked=false,Cut=false;

    // Пересечение лодыжкой вертикали таза в двух разных клипах.
    // Без этой привязки переход на бег сам по себе отбрасывает ногу назад.
    static float Centre(float Sprint)
    {
        return (49.3f+5.7f*Sprint)/PosadkaGait::Library::StrideCm(Sprint);
    }

    void Act(PosadkaGait::UpperBody& Pose) const
    {
        Pose.Shoulders+=.095f*Turn;
        Pose.Bank=.10f*Lean;
        Pose.Load=.078f*Pitch+.060f*Landing;
    }

    void Advance(Root Next,float Seconds,bool Falling,float Vertical)
    {
        Dt=std::clamp(Seconds,0.f,.1f);
        const double DX=Next.X-At.X,DY=Next.Y-At.Y;
        const float D=float(std::hypot(DX,DY));
        const float Angle=float(std::remainder(Next.Yaw-At.Yaw,360.));
        Cut=!Tracked || Seconds>.25f || D>std::max(5.f,800.f*Seconds) ||
            std::abs(At.Z-Next.Z)>95. || std::abs(Angle)>70.f || (Dt==0 && (D>0 || Angle!=0));
        At=Next;
        Tracked=true;
        if (Cut)
        {
            *this=State{};
            At=Next;
            Tracked=Cut=true;
            Air=Falling ? 1.f:0.f;
            Current=Falling ? Mode::Flight:Mode::Rest;
            LastVertical=Vertical;
            return;
        }
        Distance=D;
        YawStep=Angle;
        if (Dt<=0) return;
        const float Before=Speed;
        Speed=D/Seconds;
        const bool Travel=Speed>1.f;
        const float Rate=Angle/Seconds;
        const float OldRun=Run;
        if (Falling) Current=Mode::Flight;
        else if (Current==Mode::Flight)
        {
            Current=Mode::Land;
            Impact=std::clamp(-LastVertical/410.f,0.f,1.f);
            LandTime=0;
        }
        else if (Current!=Mode::Land || LandTime>=.17f)
        {
            if (!Travel && std::abs(Rate)>12.f) Current=Mode::Pivot;
            else if (!Travel) Current=Move>.002f ? Mode::Brake:Mode::Rest;
            else if (Move<.75f && Still>.04f) Current=Mode::Start;
            else if (Speed<Before-300.f*Dt) Current=Mode::Brake;
            else if (Speed>(Current==Mode::Run ? 290.f:330.f)) Current=Mode::Run;
            else if (Current!=Mode::Start || Move>=.9f*std::sqrt(std::min(Speed/200.f,1.f))) Current=Mode::Walk;
        }
        LastVertical=Vertical;
        Still=Travel ? 0.f:std::min(1.f,Still+Dt);
        LandTime=std::min(.24f,LandTime+Dt);
        Landing=Falling ? 0.f:Impact*Smooth(LandTime/.08f)*Smooth((.24f-LandTime)/.16f);
        const auto Ease=[this](float From,float To,float RateHz)
        {
            const float V=To+(From-To)*std::exp(-RateHz*Dt);
            return std::abs(V-To)<.0001f ? To:V;
        };
        const float Goal=Travel ? std::sqrt(std::min(Speed/200.f,1.f)):0.f;
        // Плавно изменяем амплитуду и длину одного и того же шага.
        Move=Ease(Move,Goal,Current==Mode::Brake ? 14.f:22.f);
        Run=Ease(Run,Smooth((Speed-220.f)/180.f),15.f);
        Air=Ease(Air,Falling ? 1.f:0.f,32.f);
        Turn=Ease(Turn,std::clamp(Rate/350.f,-1.f,1.f),14.f);
        Lean=Ease(Lean,Turn*std::min(Speed/400.f,1.f),12.f);
        Pitch=Ease(Pitch,std::clamp((Speed-Before)/(Dt*1350.f),-1.f,1.f),11.f);
        // Пока корпус догоняет новое направление, часть пути проходит
        // вокруг опорной ноги. Не запускаем ещё один прямой шаг назад.
        // Вектор получаем от компонента, независимо от ввода ведущего.
        const double Heading=Next.Yaw*.017453292519943295;
        const float Along=Travel ? float((DX*std::cos(Heading)+DY*std::sin(Heading))/D):1.f;
        const float Pivoting=Smooth((.99f-Along)/.44f)*Smooth((std::abs(Rate)-120.f)/120.f);
        // На реверсе сначала даём опорной ноге пройти под корпусом.
        // При большом рассогласовании направлений медленнее сокращаем размах.
        const float Sharp=Smooth((Pivoting-.55f)/.45f);
        Amplitude=Ease(Amplitude,1.f-.53f*Smooth((std::abs(Rate)-195.f)/180.f),8.f-3.f*Sharp);
        StepWeight=Ease(StepWeight,1.f-.9f*Pivoting,27.f);
        // У короткого шага в повороте такая же короткая дистанция за цикл.
        const float Stride=PosadkaGait::Library::StrideCm(Run)*std::max(.12f,Move)*Amplitude;
        // Длительная смена направления. Накапливаем невыполненный доворот
        // в градусах, разгружаем на 120° за каждый полушаг. При сменах
        // вперёд-назад без паузы нельзя надолго оставлять одну стопу на полу.
        const float Late=Smooth((1.f-StepWeight)/.74f)*Smooth(Speed/100.f);
        const float Catchup=Smooth((Twist-55.f)/65.f);
        const float Replant=1.12f*Catchup*Late*Dt*Smooth((360.f-Speed)/125.f);
        const float Step=Travel ? std::min(std::max(D*StepWeight/Stride,Replant),2.3f*Seconds):0.f;
        Twist=std::clamp(Twist+std::abs(Angle)*Late-240.f*Step-180.f*Dt*(1.f-Late),0.f,180.f);
        Phase+=Step+Centre(Run)-Centre(OldRun);
        Phase-=std::floor(Phase);
    }
private:
    float LastVertical=0,Impact=0,LandTime=.24f,Twist=0;
};
}
