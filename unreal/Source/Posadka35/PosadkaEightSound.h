// №57 «Ровно восемь». Стекло, короткий ход кнопки, город за стенами.
// PCM16 LR 48 кГц. Звуки действий игрока отделены от подсказок телефона.
#pragma once
#include "PosadkaEightRun.h"
#include "PosadkaProofSound.h"
#include "PosadkaWardSound.h"

namespace PosadkaEight::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaProof::Foley::Detail::Shoes;
using PosadkaWard::Corridor::Fabric;

// Звук под стеклом двери, с задержкой от противоположной стены.
// Разгон сирены слышен между словами. Дальнюю машину приглушает
// ламинированное стекло, шорох шин достигает нас чуть раньше.
inline void Approach(Pcm& Out,int At,int Span,double Pan,double Gain)
{
    const auto Pass=[&](int Delay,double Side,double Level)
    {
        Place(Out,At+Delay,Span,Side,[=,Street=Air{},Angle=0.](int N) mutable
        {
            const double U=double(N)/(Span*Ms);
            const double Fade=Soft(N,Span*Ms/5)*Soft(Span*Ms-N,Span*Ms/4);
            const double Hz=697.+223.*std::sin(Tau*1.23*N/Rate)+58.*U;
            Angle+=Tau*Hz/Rate;
            const double Horn=std::sin(Angle)+.14*std::sin(3.*Angle);
            return Level*Fade*(2340.*Street.Band(Noise(N+At),.006,.121)+
                1640.*Horn*Soft(N,109*Ms)*(.55+U*.45));
        });
    };
    Pass(0,Pan,Gain);
    Pass(31,-Pan,.33*Gain);
}
// Под пальцем стекло отзывается коротким сухим импульсом.
// Резонанс рамки гаснет под ладонью. Место касания немного смещается.
inline void Glass(Pcm& Out,int At,int I,double Strength)
{
    const double Pan=-.17+.046*I,Gain=Strength*(1.+.053*Noise(871+I));
    Place(Out,At,65,Pan,[=,Contact=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double Skin=Contact.Band(Noise(139*I+N),.043,.63);
        const double Body=std::sin(Tau*344.*T)+.41*std::sin(Tau*812.*T);
        const double Rim=std::sin(Tau*1941.*T)+.32*std::sin(Tau*3673.*T);
        return Gain*(5340.*Body*std::exp(-T/.009)+2710.*Rim*std::exp(-T/.004)+
            6670.*Skin*std::exp(-T/.002));
    });
}
// Тонкая защёлка кнопки телефона подаёт четыре подсказки за три секунды.
// Интервалы задаёт сцена, а не частота кадров.
inline void Pulse(Pcm& Out,int At,int I)
{
    const auto& Contact=PosadkaWard::Corridor::Material().Latch;
    Place(Out,At,87,-.06,[&](int N)
    {
        const double Main=Impulses::At(Contact,N)+.46*Impulses::At(Contact,N-337);
        return (I%4 ? 6800.:8070.)*Main;
    });
    Glass(Out,At+19,I,.28);
}

// Ветер за стеклом и шум пролёта, без прежнего гула освещения.
inline Pcm Hall(int Span,int Seed)
{
    Pcm Out(2*Ms*Span);
    Air Stair,Outside;
    double Prev[2]{};
    for (int I=0;I<Span*Ms;I+=6)
    {
        const double Fade=Soft(I-8*Ms,54*Ms)*Soft((Span-9)*Ms-I,71*Ms);
        const double Road=1430.*Outside.Band(Noise(I+Seed),.006,.123);
        const double Airflow=981.*Stair.Band(Noise(I+Seed+371),.043,.31);
        for (int K:{0,1})
        {
            const double Next=Fade*(K ? Airflow+.59*Road:Road+.38*Airflow);
            for (int J=0;J<6;++J)
                Out[2*(I+J)+K]=int16_t(Prev[K]+J*(Next-Prev[K])/6.);
            Prev[K]=Next;
        }
    }
    return Out;
}
}

// 0..7. Чёткое касание при попадании. При промахе вибропривод
// дважды отзывается в корпусе. Индекс влияет на контакт, не на время.
inline std::vector<int16_t> Tap(int I,bool Hit)
{
    using namespace Detail;
    if (I<0 || I>=8) return {};
    Pcm Out(2*Ms*(Hit ? 159:166));
    // Ответ клавиши сразу, удар о стекло в момент касания кистью.
    Place(Out,5,51,-.12,[=,Rub=Air{}](int N) mutable
    {
        return 5360.*Rub.Band(Noise(N+I*982),.05,.49)*Soft(38*Ms-N,35*Ms);
    });
    if (Hit) Glass(Out,87,I,1.);
    if (!Hit)
    {
        for (int At:{20,86})
            Place(Out,At,70,-.09,[=](int N)
            {
                const double T=double(N)/Rate;
                const double Motor=std::sin(Tau*172.*T)+.35*std::sin(Tau*517.*T);
                return (At==20 ? 3880.:2970.)*Soft(N,6*Ms)*Soft(70*Ms-N,42*Ms)*Motor;
            });
    }
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    if (!V.Audible()) return {};
    auto Out=Hall(V.DurationMs(),(int(V.Now)+17*V.Bar)*24357);
    switch (V.Now)
    {
    case Phase::Entry:
        Shoes(Out,162,.33,.62);
        Shoes(Out,701,.15,.52);
        Fabric(Out,1095,720,-.21,3510.);
        Approach(Out,1580,826,-.74,.61);
        Glass(Out,3717,0,.5);
        break;
    case Phase::Lead:
        Fabric(Out,111,533,-.32,4670.);
        Glass(Out,1686,0,.47);
        break;
    case Phase::Count:
        // Сирена остаётся за стеклом. Её пик между подсказками,
        // чтобы даже через динамик ноутбука были слышны все четыре.
        Approach(Out,521,489,-.64,.51);
        Approach(Out,2027,450,.58,.44);
        for (int I=0;I<4;++I)
        {
            Take Cursor=V;Cursor.Hits=I;
            Pulse(Out,int(std::lround(Cursor.Centre()*1000.)),4*V.Bar+I);
        }
        break;
    case Phase::Slip:
        Fabric(Out,180,683,-.29,4550.);
        Shoes(Out,921,.21,.57);
        Approach(Out,1526,804,.72,.79);
        break;
    case Phase::Reply:
        Fabric(Out,92,419,.28,3910.);
        Approach(Out,1465,908,-.69,.93);
        Shoes(Out,3687,.4,.73);
        break;
    case Phase::Wait:
        Shoes(Out,289,.58,.63);
        Shoes(Out,819,.43,.49);
        Fabric(Out,1108,736,-.29,4610.);
        Approach(Out,3196,1190,-.49,V.Witness ? .61:1.03);
        break;
    case Phase::Leave:
        Fabric(Out,177,566,-.15,4420.);
        for (int I=0;I<6;++I) Shoes(Out,683+371*I,.24-.15*I,.82-.086*I);
        Approach(Out,3347,1056,.63,V.Witness ? .76:1.11);
        break;
    default:break;
    }
    return Out;
}
}
