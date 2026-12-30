// Данку нельзя произносить имена. Через динамик телефона слышно,
// как на четвёртой доле он убрал звук знакомого дубля из №29.
#pragma once
#include "PosadkaFamiliar.h"
#include "PosadkaFamiliarSound.h"
#include "PosadkaStepsSound.h"

namespace PosadkaFamiliar
{
inline auto Receiver(const Reading& B,const PosadkaSound::Master* Song)
{
    using namespace PosadkaCafe::WindowSound;
    using E=PosadkaSteps::Foley::Event;
    const auto Source=PosadkaSteps::Foley::Sound(B.Extra(29) ? E::Duet:B.CountIn() ? E::Voice:E::Clean,
        Song,B.StepsLate);
    Pcm Out(2*4*Rate);
    Air Phone;
    const int Gap=PosadkaSteps::FootMs(3,B.StepsLate)*Ms;
    for (int I=0;I<4*Rate;++I)
    {
        // Узкая полоса динамика. Лёгкий сдвиг вправо в салоне, без задержки подсказки.
        const double Feed=(Source[2*I]+Source[2*I+1])*.5;
        const double Gain=Soft(Gap-I-220*Ms,32*Ms)*Soft(I,20*Ms);
        const double V=Gain*(Phone.Band(Feed,.034,.36)*1.68+Noise(I+1923)*144.);
        Out[2*I]=Add(0,.74*V);
        Out[2*I+1]=Add(0,V);
    }
    // Без файла мастера или после чистового монтажа щелчки кнопки
    // на стороне Данка задают три доли точно по старому дублю.
    for (int I=0;I<3;++I)
        PosadkaStarlet::Foley::Detail::Click(Out,PosadkaSteps::FootMs(I,B.StepsLate),.32,
            6270.,PosadkaWard::Corridor::Material().Latch);
    return Out;
}

inline auto Signal(const Call& V,const Reading& B,const PosadkaSound::Master* Song=nullptr)
{
    using Foley::Event;
    switch (V.Now)
    {
    case Phase::Ring: return Foley::Sound(Event::Ring);
    case Phase::Listen: return Receiver(B,Song);
    case Phase::Pass:
    case Phase::Decide:
    {
        // В ответ на два удара Данка нужен отчётливый третий. Не проигрываем
        // его при пропуске, даже если игрок уже передал управление другу.
        auto Out=Foley::Sound(Event::Lift);
        if (V.Now==Phase::Pass || V.Relay)
            Foley::Detail::StrikeBody(Out,3,(V.First==1)==(V.Now==Phase::Pass) ? -.51:.46,
                V.Now==Phase::Pass ? 168.:239.,1.,false);
        return Out;
    }
    case Phase::Answer: return Foley::Sound(Event::Knock);
    case Phase::Miss: return Foley::Sound(Event::Static);
    case Phase::Reply:
        if (V.Pick==2 && B.HornCut()) return Foley::Sound(Event::Bus);
        switch (Way(V.Preview(B,V.Pick)))
        {
        case Exit::Laundry: return Foley::Sound(Event::Laundry);
        case Exit::Wheels: return Foley::Sound(Event::Wheels);
        case Exit::Ramp: return Foley::Sound(Event::Knock);
        default: return Foley::Sound(Event::Lift);
        }
    default: return Foley::Sound(Event::Hangup);
    }
}
}
