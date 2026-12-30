// №4 «Голос за стеклом». Лицо следует отмеченным строкам, пропуск оставляет паузу.
#pragma once
#include "PosadkaExpression.h"
#include "PosadkaFreight.h"

namespace PosadkaVerse
{
// Оба собеседника слышат признание, говорит сейчас только один.
// Глаза водителя остаются на дороге. Реакция на удар накладывается в Car::Tick.
inline PosadkaFace::Cue RoadSpeech(const PosadkaFreight::Trip& Trip)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue C;
    if (!Trip.Moving() || Trip.Crate.Loose) return C;
    const float T=float(Trip.Talk);
    if (Trip.Next==PosadkaFreight::Trip::Leg::Half)
    {
        C.Smile=.18f*Beat(T,4.8f,5.5f,6.6f,8.9f);
        C.Brow=.22f*Beat(T,4.1f,4.6f,5.f,5.7f);
    }
    else
    {
        C.Tension=.45f*Beat(T,4.46f,5.07f,10.34f,14.52f);
        C.Brow=.36f*Beat(T,4.36f,4.65f,4.98f,5.51f)-.31f*Beat(T,5.51f,6.31f,10.1f,12.9f);
        C.Squint=.33f*Beat(T,4.77f,4.84f,4.93f,5.12f);
    }
    const auto D=Trip.Dialogue();
    if (D.Duration>0.)
    {
        constexpr std::string_view Lead="Царёв    ";
        const std::string_view Text=D.Caption;
        if (Text.starts_with(Lead))
            PosadkaFace::Say(C,Text.substr(Lead.size()),float(Trip.Talk-D.At),float(D.Duration));
    }
    return C;
}

struct Recording
{
    enum class State { Idle,Choose,Live,Review };
    State Now=State::Idle;
    bool Truth=false,Roof=false,Clean=true;
    double T=0.;
    int Hits=0;
    bool Live() const {return Now==State::Live;}
    void Start(bool Honest,bool HasKnocks,bool Clear)
    {
        *this={};
        Truth=Honest; Roof=HasKnocks; Clean=Clear;
        Now=State::Live;
    }
    int Window() const
    {
        for (int I:{0,1})
        {
            const double At=I==0 ? 2.1:5.4;
            if (T+1.e-6>=At && T+1.e-6<At+.75 && !(Hits&(1<<I))) return 1<<I;
        }
        return 0;
    }
    bool Advance(double Dt,bool Tap)
    {
        if (!Live() || !(Dt>0.) || !std::isfinite(Dt)) return false;
        const int Was=Window();
        T=std::min(8.,T+std::min(.1,Dt));
        if (Tap) Hits|=Was ? Was:Window();
        return T+1.e-6>=8.;
    }
    int Result() const {return !Truth ? 2:Hits==3 && Clean ? 3:1;}
    const char* Line() const
    {
        if (T>=.3 && T<1.96) return "Брат, я на том же перроне.";
        if (T>=2.9 && T<5.14 && (Hits&1))
            return Truth ? "У Дюши вожу. Думал, там звук.":"Стою у станка. Да, взяли на завод.";
        if (T>=6.2 && T<7.87 && (Hits&2))
            return Truth ? "Ты выйдешь — с рейсов уйду.":"Шипит компрессор. Я на смену.";
        return "";
    }
};
inline PosadkaFace::Cue Expression(const Recording& R)
{
    using PosadkaFace::Beat;
    const float T=float(R.T);
    const float Hello=Beat(T,.02f,.37f,1.25f,1.98f);
    const float Hard=Beat(T,1.88f,2.68f,5.62f,6.64f);
    const float Bye=Beat(T,5.61f,6.41f,7.15f,7.99f);
    PosadkaFace::Cue C;
    C.Smile=.20f*Hello+(R.Truth ? .02f:.10f)*Bye;
    C.Tension=(R.Truth ? .55f:.76f)*Hard+.33f*Bye;
    C.Brow=.32f*Hello-.46f*Hard+(R.Truth ? .28f:-.18f)*Bye;
    C.Glance=-.42f*Beat(T,1.65f,1.9f,2.35f,3.16f)+.49f*Beat(T,4.82f,5.15f,5.82f,6.15f);
    C.Pitch=-.29f*Beat(T,1.83f,2.18f,2.5f,3.36f)-.15f*Bye;
    C.Squint=.12f*Hard+.56f*Beat(T,5.06f,5.12f,5.16f,5.27f);
    if (*R.Line())
    {
        const float At=T<2 ? .30f:T<5.4f ? 2.90f:6.20f;
        PosadkaFace::Say(C,R.Line(),T-At,T<2 ? 1.66f:T<5.4f ? 2.24f:1.67f);
    }
    return C;
}
}
