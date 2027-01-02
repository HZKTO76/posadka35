// №79. Громкая связь в Читырке. Сохраняется только вызов в Order.
// Часы реакции не входят в журнал и не запускают сцену у будки.
#pragma once
#include "PosadkaExpression.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

namespace PosadkaHalt
{
struct SpeakerCall
{
    static constexpr int RingMs=120,AnswerMs=1040,EndMs=2250;
    double Age=-1.,Departure=-1.;
    bool Partner=false;
    bool Active() const {return Age>=0.;}
    bool Answered() const {return Age*1000.+.001>=AnswerMs;}
    void Start(bool Utug){Age=0.;Departure=-1.;Partner=Utug;}
    void Step(double Dt,bool Stopped)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        if (!Stopped && Departure<0.) Departure=Age;
        Age+=Dt;
        if (Age*1000.+.001>=EndMs) *this={};
    }

    // Глаза раньше головы уходят к центральной консоли. При трогании
    // возвращаем взгляд на дорогу, даже если тут же снова остановились.
    void React(PosadkaFace::Cue& Face) const
    {
        if (!Active()) return;
        using PosadkaFace::Beat;
        const float W=Departure<0. ? 1.f:1.f-PosadkaFace::Ramp(float(Age-Departure),0.f,.15f);
        if (W<=0.f) return;
        const float T=float(Age)-(Partner ? .046f:0.f);
        const float A=T-AnswerMs*.001f;
        const float Check=W*Beat(T,.04f,.19f,.51f,.73f);
        const float Turn=W*Beat(T,.14f,.38f,.59f,.90f);
        const float Wait=W*Beat(T,RingMs*.001f,.37f,.83f,1.16f);
        const float Hear=W*Beat(A,.035f,.19f,.28f,.57f);
        const float Nod=W*Beat(A,.16f,.38f,.44f,.72f);
        const float Exhale=W*Beat(A,.31f,.54f,.67f,1.09f);
        // У Утюга уголки приподняты в исходном слепке. Сдерживаем
        // их на гудке и медленно отпускаем к концу выдоха.
        if (Partner)
            Face.Downturn=std::max(Face.Downturn,.92f*W*Beat(T,.015f,.43f,1.56f,2.13f));
        Face.Glance+=.25f*Check+.07f*Hear;
        Face.Pitch-=.18f*Check+.04f*Nod;
        Face.DriverYaw+=(Partner ? 6.2f:7.8f)*Turn;
        Face.DriverPitch-=3.4f*Turn+(Partner ? 2.7f:2.f)*Nod;
        Face.Brow=std::clamp(Face.Brow-.37f*Wait+.38f*Hear,-1.f,1.f);
        Face.Squint=std::max(Face.Squint,.14f*Wait+.18f*Nod);
        Face.Tension=std::max(Face.Tension,.32f*Wait+.13f*Exhale);
        if (Face.Jaw==0.f && Face.Round==0.f) Face.Jaw=.069f*Exhale;
    }

    // Обрыв длинного гудка, щелчок соединения, шум линии. Стерео PCM16
    // 48 кГц. У ответа нет реплики и нет очереди озвучки.
    static std::vector<int16_t> Signal()
    {
        constexpr int Ms=48;
        constexpr double Rad=2.*std::numbers::pi/48000.;
        std::vector<int16_t> Out(2*Ms*EndMs);
        uint32_t Seed=79;
        double Air=0.;
        for (int I=RingMs*Ms;I<EndMs*Ms;++I)
        {
            const int N=I-RingMs*Ms,K=I-AnswerMs*Ms;
            double Level=0.;
            if (K<0)
            {
                const double Gain=std::min({1.,N/(12.*Ms),-K/(7.*Ms)});
                Level=Gain*(2180.*std::sin(425.*Rad*N)+136.*std::sin(850.*Rad*N));
            }
            else
            {
                Seed=1664525u*Seed+1013904223u;
                const double Noise=double(Seed>>16)/32768.-1.;
                Air+=.27*(Noise-Air);
                const double Gain=std::min({1.,K/(2.*Ms),(EndMs*Ms-I-1)/(151.*Ms)});
                Level=Gain*(202.*Air+(2800.*Noise+1730.*std::sin(814.*Rad*K))*std::exp(-K/(14.*Ms)));
            }
            Out[2*I]=int16_t(.79*Level);
            Out[2*I+1]=int16_t(Level);
        }
        return Out;
    }
};
}
