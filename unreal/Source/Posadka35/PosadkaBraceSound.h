// №56 «Держи дверь». Лестница «Рубежа». Только шумы, PCM16 LR 48 кГц.
#pragma once
#include "PosadkaBraceRun.h"
#include "PosadkaProofSound.h"
#include "PosadkaWardSound.h"

namespace PosadkaBrace::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaProof::Foley::Detail::Shoes;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaWard::Corridor::Fabric;

// Два направляющих профиля резонируют по-разному. Одна ламель
// проходит обе стороны, правый край немного запаздывает.
inline void Slat(Pcm& Out,int At,double Gain)
{
    static const Impulses Metal;
    for (int Side:{-1,1})
    {
        const int Begin=At+(Side>0 ? 3:0);
        const int End=std::min(84,int(Out.size()/96)-Begin-8);
        if (End<=0) continue;
        const double Level=(.88+.21*Noise(Begin*37))*Gain;
        Place(Out,Begin,End,.62*Side,[=](int N)
        {
            return Level*(2520.*Impulses::At(Metal.Sheet,N+N*Side/14)+
                1750.*Impulses::At(Metal.Steel,N-41));
        });
    }
}

// Упор в ладонь и в механизм дают разный отклик. Звук лестничного
// пролёта возвращается через 29 мс и ещё раз от верхней площадки.
inline void Stop(Pcm& Out,int At,double Pan,double Gain,bool Hard)
{
    Tap(Out,At,Pan,Gain,Hard ? 87.:141.,Hard);
    Tap(Out,At+29,-.76*Pan,.32*Gain,122.);
    Tap(Out,At+76,.53,.14*Gain,111.);
    Slat(Out,At+8,1.16*Gain);
    Slat(Out,At+55,.51*Gain);
    if (Hard) Slat(Out,At+152,.35*Gain);
}
inline constexpr double Pitch=6.;

// Скорость края двери из тех же поз, которые видит игрок.
// Шаг ламели задаёт частоту стука в направляющих, включая замедление.
template<class Height>
inline Pcm Landing(int Span,int Seed,Height Cm)
{
    Pcm Out(2*Ms*Span);
    Air Road,Hall,Track;
    double Left=0.,Right=0.,Last=Cm(0.);
    for (int At=0;At<Span;++At)
    {
        const double Next=Cm((At+1)*.001),Delta=std::abs(Next-Last);
        const double Speed=std::min(1.,Delta*2.4);
        const double Open=std::clamp(Next/194.,0.,1.);
        if (int(Next/Pitch)!=int(Last/Pitch) && At>8)
            Slat(Out,At,.33+.95*Speed);
        Last=Next;
        for (int J=0;J<Ms;J+=6)
        {
            const int I=At*Ms+J;
            const double Fade=Soft(I-8*Ms,47*Ms)*Soft((Span-10)*Ms-I,94*Ms);
            const double Airflow=(990.+1020.*Open)*Road.Band(Noise(I+Seed),.006,.119);
            const double Echo=1310.*Hall.Band(Noise(I+Seed+12717),.041,.37);
            const double Rub=4330.*Speed*Track.Band(Noise(I+Seed+581),.074,.59);
            const double L=Fade*(Airflow+.37*Echo+Rub);
            const double R=Fade*(.53*Airflow+Echo+.78*Rub);
            for (int K=0;K<6;++K)
            {
                auto& A=Out[2*(I+K)];
                auto& B=Out[2*(I+K)+1];
                A=Add(A,Left+K*(L-Left)/6.);
                B=Add(B,Right+K*(R-Right)/6.);
            }
            Left=L;Right=R;
        }
    }
    return Out;
}
}

// Четверти ручного подъёма. Собачка скользит по зубу и садится в паз.
// На последней четверти вес полотна переходит на фиксатор рамы.
inline std::vector<int16_t> Ratchet(int Quarter)
{
    using namespace Detail;
    if (Quarter<1 || Quarter>4) return {};
    const bool Lock=Quarter==4;
    Pcm Out(2*Ms*(Lock ? 278:172));
    const auto& Gear=PosadkaWard::Corridor::Material();
    const int Seat=Quarter==2 ? 24:Quarter==3 ? 28:35;
    Place(Out,6,Seat,.39,[=,Rub=Air{}](int N) mutable
    {
        const double Force=Soft(N,8*Ms);
        return Force*4030.*Rub.Band(Noise(N+Quarter*4417),.16,.91);
    });
    const auto Tooth=[&](int At,double Pan,double Gain)
    {
        Place(Out,At,86,Pan,[&](int N)
        {
            return Gain*(7780.*Impulses::At(Gear.Latch,N)+5310.*Impulses::At(Gear.Steel,N-70)+
                2140.*Impulses::At(Gear.Sheet,N-258));
        });
    };
    Tooth(8,.39,.42);
    Tooth(Seat,.39,1.);
    Tooth(Seat+13,.36,.33);
    Tooth(Seat+31,-.41,.24);
    if (Lock)
    {
        Place(Out,86,180,.23,[&](int N)
        {
            const double T=double(N)/Rate;
            return 9210.*Impulses::At(Gear.Sheet,N)+4120.*Impulses::At(Gear.Latch,N-404)+
                7400.*std::sin(Tau*127.*T)*std::exp(-T/.044);
        });
        Slat(Out,112,.87);
    }
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    if (!V.Audible()) return {};
    Take At=V;
    auto Out=Landing(V.DurationMs(),int(V.Now)*39841,[&](double T){At.T=T;return At.Height();});
    switch (V.Now)
    {
    case Phase::Entry:
        // Редуктор под нагрузкой. Свет в фойе уже погас.
        Place(Out,44,5610,.31,[Angle=0.,Motor=Air{}](int N) mutable
        {
            Angle+=Tau*(91.-8.*Soft(N-2200*Ms,1200*Ms))/Rate;
            const double Gear=344.*std::sin(Angle)+160.*std::sin(3.02*Angle);
            return Soft(N,89*Ms)*Soft(5610*Ms-N,211*Ms)*(Gear+900.*Motor.Band(Noise(N+3158),.008,.131));
        });
        Shoes(Out,330,.41,.78);
        Fabric(Out,656,644,.24,4030.);
        Shoes(Out,893,-.27,.66);
        Shoes(Out,1446,-.47,.54);
        Slat(Out,3379,.83);
        Slat(Out,3492,.51);
        Slat(Out,5401,1.35);
        break;
    case Phase::Fall:
        Slat(Out,32,1.23);
        Fabric(Out,177,781,.35,4180.);
        Shoes(Out,1308,.39,.72);
        if (V.Pick==1) Stop(Out,2400,.26,.83,false);
        else if (V.Assisted())
        {
            Shoes(Out,2486,.72,.96);
            Fabric(Out,2557,605,.56,5530.);
            Stop(Out,2830,.38,.99,false);
        }
        else if (V.Lost()) Stop(Out,3150,.08,1.38,true);
        break;
    case Phase::Result:
        Fabric(Out,52,530,.31,3940.);
        if (V.Lost()) Shoes(Out,719,-.36,.88);
        else Slat(Out,522,1.);
        break;
    case Phase::First:case Phase::Second:
    {
        const bool Slow=V.Senior();
        Fabric(Out,281,902,.16,3920.);
        for (int I=0;I<(Slow ? 4:6);++I)
        {
            const int Step=Slow ? 612:379;
            const int Arrival=612+Step*I+(I%2 ? 44:0);
            const bool Caught=!Slow && V.Now==Phase::First;
            if (Caught && I>=4) break;
            Shoes(Out,Arrival,.52-.23*I,(Slow ? .81:.68)-.06*I);
            if (Slow && !(I%2)) Tap(Out,Arrival-140,.38-.22*I,.31,261.);
        }
        if (!Slow && V.Now==Phase::First)
        {
            Tap(Out,1942,-.26,.62,561.,true);
            Fabric(Out,2238,947,-.24,4140.);
            Tap(Out,3282,-.32,.49,512.);
            Shoes(Out,3510,-.47,.63);
        }
        Slat(Out,3477,.81);
        break;
    }
    case Phase::Exit:
        Fabric(Out,77,761,.28,4030.);
        Tap(Out,681,-.19,.46,147.);
        Slat(Out,2266,.88);
        break;
    default:break;
    }
    return Out;
}
}
