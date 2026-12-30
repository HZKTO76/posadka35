// №40 «Эксперт на час». Зал ожидания и три клиентские записи.
// Только шумы в стерео PCM16 LR 48 кГц. Текст показаний идёт в субтитрах.
#pragma once
#include "PosadkaProofRun.h"
#include "PosadkaAppraisalSound.h"

namespace PosadkaProof::Foley
{
inline constexpr int CueMs(Event Cue)
{
    switch (Cue)
    {
    case Event::First:return 800;
    case Event::Second:case Event::Ask:return 1400;
    case Event::Third:return 2000;
    case Event::Lock:return 1130;
    case Event::Compare:return 1620;
    case Event::Double:return 2150;
    default:return -1;
    }
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaAppraisal::Foley::Detail::Hinge;

// Под линолеумом скрипит половица. Два шага отвечают из коридора.
inline void Shoes(Pcm& Out,int At,double Side,double Gain)
{
    Tap(Out,At,Side,.74*Gain,111.);
    Place(Out,At+89,297,Side,[=,Sole=Air{}](int N) mutable
    {
        return 4270.*Gain*Sole.Band(Noise(N+At),.018,.31)*
            Soft(N,27*Ms)*Soft(297*Ms-N,225*Ms);
    });
    Tap(Out,At+67,-Side,.14*Gain,153.);
}

inline void Waiting(Pcm& Out,int Duration)
{
    PosadkaAppraisal::Foley::Detail::Interior(Out,11,Duration-39);
    Place(Out,59,Duration-85,-.82,[=,Window=Air{}](int N) mutable
    {
        // Тяжёлые шины на мостовой за двойным окном.
        const double Pass=Soft(N,811*Ms)*Soft((Duration-85)*Ms-N,1614*Ms);
        return Pass*(3370.*Window.Band(Noise(N+41),.003,.061)+293.*std::sin(.0097*N));
    });
}

// Сначала скрип петли из №39, ровно через 409 мс — удар крыла
// из №38. Освобождаем весь отрезок от фона с мягкими краями.
inline void Replay(Pcm& Out,int At)
{
    const int Begin=At-409;
    for (int N=(Begin-53)*Ms;N<(At+342)*Ms;++N)
    {
        const auto Bed=Soft(Begin*Ms-N,53*Ms)+Soft(N-(At+254)*Ms,88*Ms);
        for (int Ch:{0,1}) Out[2*N+Ch]=Add(0,Bed*Out[2*N+Ch]);
    }
    Hinge(Out,Begin,.63);
    PosadkaMarket::Foley::Detail::Wing(Out,At);
}

inline void Rim(Pcm& Out,int At,double Side)
{
    // Забоина на краю диска и отклик литых спиц.
    Place(Out,At,306,Side,[Impact=Air{}](int N) mutable
    {
        const double T=double(N)/Rate,A=Tau*T;
        return (5190.*std::sin(286.*A)+2610.*std::sin(771.*A))*std::exp(-T/.086)+
            2460.*std::sin(2194.*A)*std::exp(-T/.041)+
            5570.*Impact.Band(Noise(N),.009,.52)*std::exp(-T/.009);
    });
}

inline void Microphone(Pcm& Out,int At,double Side)
{
    // Перегрузка капсюля от короткой струи воздуха и трение ладони о сетку.
    Place(Out,At,437,Side,[=,Breath=Air{},Mesh=Air{}](int N) mutable
    {
        const double Wind=Breath.Band(Noise(N+At),.003,.029);
        const double Brush=Mesh.Band(Noise(N+At*79),.142,.71);
        const double Puff=Soft(N,24*Ms)*Soft(367*Ms-N,219*Ms);
        return 5670.*Puff*std::tanh(6.4*Wind)+
            3040.*Brush*Soft(N-119*Ms,57*Ms)*Soft(437*Ms-N,173*Ms);
    });
}

inline void Escapement(Pcm& Out,int At,double Side)
{
    static const Impulses Gear;
    Place(Out,At,136,Side,[](int N)
    {
        const int Age=N-43*Ms;
        return 4610.*Impulses::At(Gear.Steel,N)+3720.*Impulses::At(Gear.Latch,Age)+
            1920.*std::sin(Tau*1749.*N/Rate)*std::exp(-N/712.);
    });
}

inline Pcm Customer(Event Cue)
{
    Pcm Out(2*Ms*3200);
    const bool Wheel=Cue==Event::First;
    const bool Mic=Cue==Event::Second;
    // Три отдельных помещения. Часть с дверью не проходит повторную
    // обработку или панорамирование при смене владельца вещи.
    const double Pan=Wheel ? -.65:Mic ? .15:.66;
    const int Seed=Wheel ? 8361:Mic ? 19278:42171;
    Place(Out,13,3156,Pan,[=,Room=Air{}](int N) mutable
    {
        const double Airflow=Room.Band(Noise(N+Seed),.014,Wheel ? .18:.27);
        return 1620.*Airflow*Soft(N,47*Ms)*Soft(3156*Ms-N,133*Ms);
    });
    if (Wheel)
    {
        Rim(Out,49,Pan);
        Place(Out,1246,1238,-.33,[Tyre=Air{},Angle=0.](int N) mutable
        {
            const double Speed=Soft(N,176*Ms)*Soft(1238*Ms-N,856*Ms);
            Angle+=Tau*244.*Speed/Rate;
            return Speed*(4120.+1030.*std::sin(Angle))*Tyre.Band(Noise(N),.004,.136);
        });
        Rim(Out,2362,-.21);
        Tap(Out,2531,-.16,.51,269.,true);
    }
    else if (Mic)
    {
        Tap(Out,48,Pan,.65,132.);
        Microphone(Out,253,Pan);
        Microphone(Out,1768,.3);
        Tap(Out,2419,.56,.73,154.);
        Tap(Out,2483,.53,.45,513.,true);
    }
    else
    {
        // После склейки проходит оставшаяся часть такта механизма.
        for (int At:{58,558,1058,1558,2558,3058}) Escapement(Out,At,Pan);
        Rustle(Out,743,288,.34,.5);
        Tap(Out,2748,.41,.63,1023.,true);
    }
    Replay(Out,CueMs(Cue));
    return Out;
}

inline Pcm Hall(bool Leaving)
{
    const int Span=Leaving ? 3400:3200;
    Pcm Out(2*Ms*Span);
    Waiting(Out,Span);
    if (Leaving)
    {
        Tap(Out,32,.12,.59,229.);
        Shoes(Out,351,.23,1.02);
        Shoes(Out,872,.44,.87);
        Hinge(Out,1367,.62);
        Shoes(Out,1514,.62,.64);
        Shoes(Out,2113,.74,.46);
        Tap(Out,2759,.74,.92,119.);
        Tap(Out,2881,.73,.64,206.);
    }
    else
    {
        Shoes(Out,167,-.72,.72);
        Shoes(Out,647,-.44,.66);
        Rustle(Out,878,615,.59,.87);
        Tap(Out,1583,.52,.64,243.);
        Rustle(Out,1815,718,.24,.72);
        Tap(Out,2624,-.17,.78,179.);
    }
    return Out;
}

inline Pcm Control(Event Cue)
{
    const bool Mark=Cue==Event::Lock;
    const int Span=Mark ? 3000:2400;
    Pcm Out(2*Ms*Span);
    Waiting(Out,Span);
    Tap(Out,25,-.1,.66,318.);
    if (Mark)
    {
        Replay(Out,CueMs(Cue));
        Tap(Out,1623,.15,.69,391.);
        Tap(Out,1730,.09,.51,186.);
        Rustle(Out,1910,731,-.54,.61);
    }
    else if (Cue==Event::Retry)
    {
        // Быстрый возврат ползунка по гребёнке, палец гасит треск.
        for (int I=0;I<11;++I)
            Tap(Out,296+52*I+6*I*I,.68-.13*I,.29,437.+31.*I);
        Tap(Out,1704,-.71,.89,177.);
    }
    else
    {
        // Царёв сводит ползунки. Знакомый звон встаёт точно
        // на левую границу окна действия (1,4–2,2 секунды).
        for (int I=0;I<6;++I)
        {
            Tap(Out,172+123*I,.76-.12*I,.24,263.);
            Tap(Out,204+117*I,-.77+.12*I,.27,387.);
        }
        Replay(Out,CueMs(Cue));
    }
    return Out;
}

inline Pcm Evidence(Event Cue)
{
    Pcm Out(2*Ms*3200);
    Waiting(Out,3200);
    if (Cue==Event::Compare)
    {
        // Пара дорожек разведена по сторонам, совпавшая дверь остаётся
        // с исходной панорамой. Прежний ритм часов после неё не меняется.
        Rim(Out,67,-.77);
        Microphone(Out,346,.73);
        for (int At:{144,644,1144,2144,2644}) Escapement(Out,At,.81);
        Replay(Out,CueMs(Cue));
        Tap(Out,2820,-.32,.52,187.);
    }
    else
    {
        // Утюг переворачивает три акта и прижимает сверху оттиск.
        for (int I=0;I<3;++I)
        {
            Rustle(Out,89+389*I,312,.57-.45*I,1.);
            Tap(Out,347+389*I,.47-.46*I,.42,169.);
        }
        if (Cue==Event::Double) Replay(Out,CueMs(Cue));
        else Rustle(Out,1541,850,-.62,.88);
        Tap(Out,2618,-.29,1.01,185.);
        Tap(Out,2737,-.34,.36,631.,true);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue)
{
    switch (Cue)
    {
    case Event::Hall:case Event::Close:return Detail::Hall(Cue==Event::Close);
    case Event::First:case Event::Second:case Event::Third:return Detail::Customer(Cue);
    case Event::Ask:case Event::Retry:case Event::Lock:return Detail::Control(Cue);
    case Event::Compare:case Event::Archive:case Event::Double:return Detail::Evidence(Cue);
    default:return {};
    }
}
}
