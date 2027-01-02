// №81. Источники внутри салона. Двигатель, гудки и маяки остаются в мире.
// Все дорожки PCM16 LE 48 кГц стерео. Сигнал телефона без мелодии.
#pragma once
#include "PosadkaLineCues.h"
#include "PosadkaBulletinSound.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaLine::Foley
{
inline constexpr int BeatMs=int(SlotSeconds*1000.);
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// Сквозняк в верхнем уплотнителе и шелест печки. У кафе через
// приоткрытое окно проходит фура, от левого зеркала к дальнему стеклу.
inline Pcm Cabin(int Span,Beat Part)
{
    Pcm Out(2*Ms*Span);
    for (int Ch:{0,1})
    {
        const int Seed=9173*int(Part)+3331*Ch;
        Air Vent,Tyre,Seal;
        double Prev=0.;
        for (int N=6*Ms;N<(Span-6)*Ms;N+=4)
        {
            const double Wind=Seal.Band(Noise(N+Seed),.088,.35);
            const double Rumble=Vent.Band(Noise(N-Seed),.003,.089);
            const double Road=Tyre.Band(Noise(N+97183),.018,.19);
            const double Gate=Soft(N-6*Ms,82*Ms)*Soft((Span-6)*Ms-N,121*Ms);
            const double Pass=Part==Beat::Call ? Soft(N-3560*Ms,1930*Ms)*Soft(8350*Ms-N,2530*Ms):0.;
            const double Pan=Soft(N-4290*Ms,2278*Ms);
            const double Next=Gate*(872.*Rumble+(Part==Beat::Call ? 72.:326.)*Wind+
                (Ch ? .24+.76*Pan:1.-.76*Pan)*Pass*3420.*Road);
            for (int I=0;I<4;++I) Out[2*(N+I)+Ch]=MixPcm(0,Prev+.25*I*(Next-Prev));
            Prev=Next;
        }
    }
    return Out;
}

// Короткое дребезжание корпуса о пластиковую нишу. Подъём и выбег моторчика.
inline void Vibrate(Pcm& Out)
{
    Place(Out,21,382,.31,[Phase=0.,Case=Air{}](int N) mutable
    {
        const double Spin=Soft(N,63*Ms)*Soft(382*Ms-N,109*Ms);
        Phase+=Tau*(87.+62.*Spin)/Rate;
        const double Osc=std::sin(Phase);
        const double Buzz=Case.Band(Noise(521+N),.13,.53);
        return Spin*(1790.*Osc+682.*std::sin(Phase*2.1)+10100.*Buzz*std::max(0.,Osc-.56));
    });
    Rustle(Out,338,327,.32,.35);
    Tap(Out,466,.3,.3,649.,true);
}
}

// Ворота. Отдельная очередь для реакции на нажатие. За листом стали
// слышен глухой ответ отца. Третий стук игрок наносит со стороны улицы.
inline std::vector<int16_t> Signal(int Kind)
{
    if (Kind<1 || Kind>4) return {};
    Detail::Pcm Out(96*(Kind==3 ? 810:Kind==2 ? 174:425));
    if (Kind==1)
    {
        for (int At:{8,64,115}) Detail::Tap(Out,At,.55,.37,830.+At*5.,true);
        Detail::Tap(Out,154,.52,.6,218.);
    }
    else if (Kind==2)
    {
        for (int Ch:{0,1}) PosadkaBulletin::Foley::Detail::Horn(Out,6,Ch,false);
    }
    else if (Kind==3)
    {
        for (int At:{50,520})
        {
            Detail::Tap(Out,At,.62,.73,At==50 ? 236.:229.,true);
            Detail::Tap(Out,At+12,.61,.23,117.);
        }
    }
    else
    {
        Detail::Tap(Out,8,-.58,.81,386.,true);
        Detail::Tap(Out,28,.48,.29,218.);
    }
    return Out;
}

inline std::vector<int16_t> Sound(Beat Part)
{
    const int Span=Parts(Part)*BeatMs;
    if (!Span) return {};
    auto Out=Detail::Cabin(Span,Part);
    switch (Part)
    {
    case Beat::Start:
        Detail::Place(Out,18,451,.08,[Radio=Detail::Air{}](int N) mutable
        {
            return 2310.*Radio.Band(Detail::Noise(N-3681),.087,.74)*Detail::Soft(451*Detail::Ms-N,71*Detail::Ms);
        });
        Detail::Tap(Out,430,.08,.27,379.,true);
        break;
    case Beat::Detour:
    case Beat::Highway:
        Detail::Tap(Out,191,.35,.25,461.);
        Detail::Rustle(Out,225,577,.41,.32);
        break;
    case Beat::Yard:
        Detail::Rustle(Out,78,667,-.44,.53);
        Detail::Tap(Out,498,-.62,.38,169.);
        break;
    case Beat::Garage:
        Detail::Rustle(Out,59,456,.29,.42);
        for (int At:{233,270,304}) Detail::Tap(Out,At,.34,.24,112.+At*2.,true);
        break;
    case Beat::Lost:
        Detail::Rustle(Out,1521,841,-.28,.24);
        break;
    case Beat::Call:
        Detail::Vibrate(Out);
        Detail::Tap(Out,8864,.31,.28,673.);
        Detail::Rustle(Out,9463,288,-.44,.41);
        break;
    default:break;
    }
    return Out;
}
}
